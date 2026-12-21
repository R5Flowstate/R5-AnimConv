#include <pch.h>

#include <rrig/rrig.h>
#include <rseq/rseq.h>
#include <mdl/mdl.h>
#include <utils/rson_parser.h>
#include <utils/misc.h>
#include <core/cli.h>

std::string g_in_season = "28";
std::string g_out_season = "3";
std::string g_Outpath;
std::string g_DumpTracks;
std::string g_TargetRigDir;
std::string g_DumpRig;
bool g_SnapConstPos = false;
// -snapbones a,b,c: snap only these bones (implies -snapconstpos)
std::unordered_set<std::string> g_SnapBones;
// -noscale: write no scale tracks. S30 stores 0 scale on helper bones that S21 arms
// skin to; an additive layer then collapses those vertices.
bool g_NoScale = false;
// -label path|stem: write each sequence label as its input path relative to the
// input directory, or as the bare file stem. S30 resolves a short name to the
// sequence's asset name and then matches labels; the S3 dedi only matches labels.
std::string g_LabelMode;

static void RelabelSequences(temp::rig_t& rig, const std::string& in_dir) {
	for (auto& seq : rig.sequences) {
		const std::filesystem::path path(seq.path);
		seq.name = g_LabelMode == "stem" ? path.stem().string()
			: std::filesystem::relative(path, in_dir).generic_string();
	}
}

static void DropScaleTracks(temp::rig_t& rig) {
	const Vector3 one(1, 1, 1);
	int dropped = 0;
	for (auto& seq : rig.sequences) {
		const bool additive = seq.IsAdditive();
		for (auto& anim : seq.anims) {
			for (int b = 0; b < (int)anim.animdata.size() && b < (int)rig.bones.size(); b++) {
				const Vector3& rest = additive ? one : rig.bones[b].scl;
				auto& scl = anim.animdata[b].scl;
				bool changed = false;
				for (auto& v : scl) {
					if (!v.approx_equal(rest)) { v = rest; changed = true; }
				}
				if (changed) { anim.reencode = true; dropped++; }
			}
		}
	}
	if (dropped) print("[+] %s: %d scale tracks dropped\n", rig.name.c_str(), dropped);
}
// Clips played through an animated reference attachment carry their offset from the parent
// attachment in jx_c_start, not in framemovement; snapping it collapses them onto the attachment.
bool g_KeepStartPos = false;

// -inject: a sequence with a sibling "<rseq>.inj" takes its frames (and optionally its events)
// from that file. Layout, little-endian:
//   u32 'INJ1' | 'INJ2', [INJ1: u32 numframes, f32 fps], u32 numbones, i32 actweight (0 keeps the source),
//   u16 len+label (empty keeps the source),
//   INJ1: one clip for every blend slot
//   INJ2: u32 numclips (1 = every slot, else one per slot), each {u32 numframes, f32 fps, frames}
//   INJ3: INJ2, and each clip ends with u32 hasMovement [+ numframes*(x,y,z,yaw) f32 cumulative root motion]
//   frames = numframes*numbones*(pos xyz, RadianEuler xyz) f32 (local deltas for an additive anim),
//   u32 hasEvents, u32 numevents, numevents*{f32 cycle, i32 event, i32 type, u16 len+name, u16 len+options}
bool g_Inject = false;
std::string g_RigName;

static bool InjectSequence(temp::rig_t& rig, temp::Sequence& seq) {
	std::ifstream f(seq.path + ".inj", std::ios::binary);
	if (!f) return false;
	auto rd = [&f, &seq](void* p, size_t n) { f.read(reinterpret_cast<char*>(p), n); if (!f) Error("truncated .inj for '%s'\n", seq.path.c_str()); };
	uint32_t magic = 0, numbones = 0, numclips = 1, inj1frames = 0;
	float inj1fps = 0.f;
	int32_t actweight = 0;
	rd(&magic, 4);
	if (magic != 'INJ1' && magic != 'INJ2' && magic != 'INJ3') Error("bad .inj magic for '%s'\n", seq.path.c_str());
	if (magic == 'INJ1') { rd(&inj1frames, 4); rd(&inj1fps, 4); }
	rd(&numbones, 4); rd(&actweight, 4);
	uint16_t labelLen = 0;
	rd(&labelLen, 2);
	std::string label(labelLen, 0);
	if (labelLen) rd(label.data(), labelLen);
	if (numbones != rig.bones.size())
		Error("bad .inj for '%s' (bones %u vs rig %zu)\n", seq.path.c_str(), numbones, rig.bones.size());
	if (magic != 'INJ1') rd(&numclips, 4);
	if (numclips != 1 && numclips != seq.anims.size())
		Error("'%s': .inj has %u clips for %zu blend slots\n", seq.path.c_str(), numclips, seq.anims.size());

	std::vector<temp::animdesc_t> clips(numclips);
	for (auto& clip : clips) {
		uint32_t numframes = inj1frames;
		float fps = inj1fps;
		if (magic != 'INJ1') { rd(&numframes, 4); rd(&fps, 4); }
		if (!numframes) Error("'%s': empty clip in .inj\n", seq.path.c_str());
		clip.fps = fps;
		clip.numframes = (int32_t)numframes;
		clip.animdata.resize(numbones);
		for (auto& ad : clip.animdata) ad.resize(numframes);
		float fr[6];
		for (uint32_t i = 0; i < numframes; i++)
			for (uint32_t b = 0; b < numbones; b++) {
				rd(fr, 24);
				clip.animdata[b].pos[i] = Vector3(fr[0], fr[1], fr[2]);
				clip.animdata[b].rot[i] = Vector3(fr[3], fr[4], fr[5]);
				clip.animdata[b].scl[i] = rig.bones[b].scl;
			}
		uint32_t hasMovement = 0;
		if (magic == 'INJ3') rd(&hasMovement, 4);
		if (hasMovement) {
			clip.movement.movementdata.resize(numframes);
			for (uint32_t i = 0; i < numframes; i++) {
				rd(fr, 16);
				clip.movement.movementdata[i] = Vector4{ fr[0], fr[1], fr[2], fr[3] };
			}
			clip.movement.sectionframes = (int)numframes;
			for (int idx = 0; idx < 4; idx++) {
				float mx = 0.f;
				for (const auto& v : clip.movement.movementdata) mx = std::max(mx, std::fabs(v[idx]));
				clip.movement.scale[idx] = std::max(mx, 1e-3f) / 32767.f;
			}
		}
	}

	uint32_t hasEvents = 0, numevents = 0;
	rd(&hasEvents, 4); rd(&numevents, 4);
	if (hasEvents) {
		seq.events.clear();
		for (uint32_t i = 0; i < numevents; i++) {
			temp::seqevent_t ev{};
			uint16_t len = 0;
			rd(&ev.cycle, 4); rd(&ev.event, 4); rd(&ev.type, 4);
			rd(&len, 2); ev.name.resize(len); if (len) rd(ev.name.data(), len);
			rd(&len, 2); ev.options.resize(len); if (len) rd(ev.options.data(), len);
			seq.events.push_back(ev);
		}
	}

	for (size_t a = 0; a < seq.anims.size(); a++) {
		auto& anim = seq.anims[a];
		const auto& clip = clips[numclips == 1 ? 0 : a];
		anim.fps = clip.fps;
		anim.numframes = clip.numframes;
		anim.sectionframes = 0;
		anim.animdata = clip.animdata;
		// additive anims take the .inj frames as local deltas (rest scale 1)
		if (anim.IsAdditive())
			for (auto& ad : anim.animdata) std::fill(ad.scl.begin(), ad.scl.end(), Vector3(1, 1, 1));
		anim.ikrules.clear();
		anim.movement = clip.movement;
		if (clip.movement.sectionframes) anim.flags |= r5::ANIM_FRAMEMOVEMENT;
		else anim.flags &= ~r5::ANIM_FRAMEMOVEMENT;
		if (!(seq.flags & 0x1)) anim.flags &= ~0x1; // a looping seq (sprint) keeps looping anims
		anim.reencode = true;
	}
	seq.ikResetMask = 0;
	if (actweight) seq.actweight = actweight;
	if (!label.empty()) seq.name = label;
	if (seq.lastframe != 0.f) seq.lastframe = (float)(clips[0].numframes - 1);
	print("[+] %s: injected %u clip(s), %d frames @ %g fps%s\n", seq.name.c_str(), numclips, clips[0].numframes, clips[0].fps, hasEvents ? ", events replaced" : "");
	return true;
}

// -collapsepose <param>=<value>[@<sequence substring>]: a blend dimension driven
// by a pose parameter the target engine never sets is fixed at the authored
// key nearest <value>; later entries with a sequence filter take precedence.
struct CollapsePose_t {
	std::string param;
	float value = 0.f;
	std::string seqFilter;
};
std::vector<CollapsePose_t> g_CollapsePose;

// One JSON per rig: bone name, parent, base pos/rot/scale in rig order.
static void DumpRig(const temp::rig_t& rig, const std::string& outdir) {
	std::filesystem::create_directories(outdir);
	std::string name = rig.name;
	for (char& c : name) if (c == '/' || c == '\\' || c == ':') c = '_';
	std::ofstream f(outdir + "/" + name + ".json", std::ios::out | std::ios::binary);
	f << "{\"rig\":\"" << rig.name << "\",\"bones\":[";
	for (size_t i = 0; i < rig.bones.size(); i++) {
		const auto& b = rig.bones[i];
		if (i) f << ",";
		f << "{\"name\":\"" << b.name << "\",\"parent\":" << b.parent
		  << ",\"pos\":[" << b.pos.x << "," << b.pos.y << "," << b.pos.z << "]"
		  << ",\"rot\":[" << b.rot.x << "," << b.rot.y << "," << b.rot.z << "]"
		  << ",\"scl\":[" << b.scl.x << "," << b.scl.y << "," << b.scl.z << "]}";
	}
	f << "]}";
}

struct TargetRig_t {
	temp::rig_t rig;
	std::vector<int> map;   // source bone index -> target bone index, -1 when absent
	bool loaded = false;
	bool identity = true;
};

static bool LoadTargetRig(const temp::rig_t& rig, const std::string& in_dir, TargetRig_t& out) {
	const std::filesystem::path rel = std::filesystem::relative(rig.rrigpath, in_dir);
	const std::filesystem::path targetPath = std::filesystem::path(g_TargetRigDir) / rel;
	if (!std::filesystem::is_regular_file(targetPath)) {
		print("[!] Warning: no target rig for %s, keeping source bone order\n", rig.name.c_str());
		return false;
	}

	const std::string targetSeason = g_out_season == "3" ? "21" : g_out_season;
	auto targetParser = Parsers.find(targetSeason);
	if (targetParser == Parsers.end()) {
		print("[!] Error: no rig parser for target season %s\n", targetSeason.c_str());
		return false;
	}

	std::vector<char> buffer(std::filesystem::file_size(targetPath));
	std::ifstream stream(targetPath, std::ios::binary);
	stream.read(buffer.data(), buffer.size());
	stream.close();

	out.rig.rrigpath = targetPath.string();
	targetParser->second.rrig(buffer.data(), out.rig);

	std::unordered_map<std::string, int> targetIndex;
	for (int i = 0; i < (int)out.rig.bones.size(); i++) targetIndex[out.rig.bones[i].name] = i;

	const int srcCount = (int)rig.bones.size();
	out.map.assign(srcCount, -1);
	int dropped = 0;
	for (int i = 0; i < srcCount; i++) {
		auto it = targetIndex.find(rig.bones[i].name);
		if (it == targetIndex.end()) { dropped++; continue; }
		out.map[i] = it->second;
	}
	out.identity = srcCount == (int)out.rig.bones.size() && dropped == 0;
	for (int i = 0; out.identity && i < srcCount; i++) out.identity = out.map[i] == i;
	out.loaded = true;
	print("[+] %s: target rig %d bones (%d dropped, %d target-only, order %s)\n", rig.name.c_str(),
		(int)out.rig.bones.size(), dropped, (int)out.rig.bones.size() - (srcCount - dropped), out.identity ? "same" : "differs");
	return true;
}

// The engine finds an autolayer's target sequence by a case-insensitive binary search over the
// rig's sequence names, so a rig lists its sequences sorted by asset path. Sequence indices the
// rig and its clips store (node transitions, nextseq, autolayer iSequence) follow the new order.
static void SortRigSequences(temp::rig_t& rig, bool bRemapSequenceFields) {
	std::vector<int> kept;
	std::vector<int> writtenOf(rig.rseqpaths.size(), -1);
	for (int i = 0; i < (int)rig.rseqpaths.size(); i++) {
		if (rig.rseqpaths[i] == "df5") continue;
		writtenOf[i] = (int)kept.size();
		kept.push_back(i);
	}
	auto key = [](std::string s) {
		std::replace(s.begin(), s.end(), '\\', '/');
		for (char& c : s) c = (char)tolower((unsigned char)c);
		return s;
	};
	std::vector<int> order(kept.size());
	for (int i = 0; i < (int)order.size(); i++) order[i] = i;
	std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
		return key(rig.rseqpaths[kept[a]]) < key(rig.rseqpaths[kept[b]]);
	});
	std::vector<int> newOfWritten(kept.size());
	for (int n = 0; n < (int)order.size(); n++) newOfWritten[order[n]] = n;
	auto remap = [&](int raw) {
		return (raw >= 0 && raw < (int)writtenOf.size() && writtenOf[raw] >= 0) ? newOfWritten[writtenOf[raw]] : raw;
	};

	for (auto& node : rig.nodes)
		for (auto& nd : node.nodedatas)
			nd.seq = static_cast<uint16_t>(remap(nd.seq));
	if (bRemapSequenceFields) {
		for (auto& seq : rig.sequences) {
			if (seq.nextseq) seq.nextseq = remap(seq.nextseq);
			for (auto& al : seq.autolayers) al.iSequence = static_cast<int16_t>(remap(al.iSequence));
		}
	}
	std::vector<std::string> sorted;
	sorted.reserve(order.size());
	for (int n : order) sorted.push_back(rig.rseqpaths[kept[n]]);
	rig.rseqpaths = std::move(sorted);
}

// Re-index every bone-indexed table of the parsed rig onto the target rig's bone
// order. Later builds reorder the same skeleton, so a clip converted in source
// order would drive the wrong bones on the target rig. Decoded values are absolute
// (the RLE decoder accumulates onto the source base), so the writer must subtract
// the target base: the rig always takes the target bone table, even when the
// order already matches.
static void RemapRigToTarget(temp::rig_t& rig, const TargetRig_t& target) {
	// Source payloads encode against the source base pose, so every clip is
	// re-encoded against the target base even when the bone order already matches.
	// A channel the payload never encodes means "the rig base" on both engines, so
	// it takes the target base rather than the source one (S30 legend rigs store
	// the core-rig bones as 1/100 placeholders).
	const int srcBones = (int)rig.bones.size();
	int untracked = 0;
	for (auto& seq : rig.sequences) {
		for (auto& anim : seq.anims) {
			anim.reencode = true;
			if (seq.IsAdditive() || !anim.trackedValid || anim.asqdStub)
				continue;
			for (int i = 0; i < srcBones && i < (int)anim.animdata.size() && i < (int)anim.tracked.size(); i++) {
				const int t = target.identity ? i : target.map[i];
				if (t < 0)
					continue;
				const temp::bone_t& base = target.rig.bones[t];
				auto& ad = anim.animdata[i];
				if (!(anim.tracked[i] & r5::RLE::BONEPOS))   { std::fill(ad.pos.begin(), ad.pos.end(), base.pos); untracked++; }
				if (!(anim.tracked[i] & r5::RLE::BONEROT))   std::fill(ad.rot.begin(), ad.rot.end(), base.rot);
				if (!(anim.tracked[i] & r5::RLE::BONESCALE)) std::fill(ad.scl.begin(), ad.scl.end(), base.scl);
			}
		}
	}
	print("[+] %s: %d untracked position channels take the target rig base\n", rig.name.c_str(), untracked);

	if (target.identity) {
		rig.bones      = target.rig.bones;
		rig.bonebyname = target.rig.bonebyname;
		rig.hitboxsets = target.rig.hitboxsets;
		return;
	}
	const int srcCount = (int)rig.bones.size();
	const int dstCount = (int)target.rig.bones.size();
	const std::vector<int>& map = target.map;

	for (auto& seq : rig.sequences) {
		std::vector<float> weights(dstCount, 1.f);
		for (int i = 0; i < srcCount && i < (int)seq.weightlist.size(); i++)
			if (map[i] >= 0) weights[map[i]] = seq.weightlist[i];
		seq.weightlist = std::move(weights);
		seq.numbones = dstCount;

		for (auto& anim : seq.anims) {
			std::vector<temp::animdata_t> data(dstCount);
			const Vector3 zero(0, 0, 0), one(1, 1, 1);
			for (int i = 0; i < dstCount; i++) {
				auto& ad = data[i];
				ad.resize(anim.numframes);
				if (seq.IsAdditive()) {
					std::fill_n(ad.pos.begin(), anim.numframes, zero);
					std::fill_n(ad.rot.begin(), anim.numframes, zero);
					std::fill_n(ad.scl.begin(), anim.numframes, one);
				}
				else {
					std::fill_n(ad.pos.begin(), anim.numframes, target.rig.bones[i].pos);
					std::fill_n(ad.rot.begin(), anim.numframes, target.rig.bones[i].rot);
					std::fill_n(ad.scl.begin(), anim.numframes, target.rig.bones[i].scl);
				}
			}
			for (int i = 0; i < srcCount && i < (int)anim.animdata.size(); i++)
				if (map[i] >= 0) data[map[i]] = std::move(anim.animdata[i]);
			anim.animdata = std::move(data);

			for (auto& ik : anim.ikrules)
				if (ik.bone >= 0 && ik.bone < srcCount && map[ik.bone] >= 0) ik.bone = map[ik.bone];
			anim.reencode = true;
		}
	}

	for (auto& chain : rig.ikchains)
		for (auto& link : chain.iklinks)
			if (link.bone >= 0 && link.bone < srcCount && map[link.bone] >= 0) link.bone = map[link.bone];

	rig.bones      = target.rig.bones;
	rig.bonebyname = target.rig.bonebyname;
	rig.hitboxsets = target.rig.hitboxsets;
	print("[+] %s: sequences re-indexed onto the target rig order\n", rig.name.c_str());
}

// A clip authored on another class and re-exported under this rig carries that
// class's bone lengths as constant position tracks. Skeleton bones whose position
// never moves in the clip take the target rig's own proportions; attachment and
// camera helpers keep their authored offsets.
static bool IsProportionBone(const std::string& name) {
	return name.rfind("def_", 0) == 0 || name == "jx_c_pov" || name == "jx_c_start" || name.rfind("jx_c_neck", 0) == 0;
}

static void SnapConstantPositions(temp::rig_t& rig) {
	int snapped = 0;
	for (auto& seq : rig.sequences) {
		if (seq.IsAdditive()) continue;
		for (auto& anim : seq.anims) {
			for (int b = 0; b < (int)anim.animdata.size() && b < (int)rig.bones.size(); b++) {
				if (!IsProportionBone(rig.bones[b].name)) continue;
				if (!g_SnapBones.empty() && !g_SnapBones.count(rig.bones[b].name)) continue;
				auto& pos = anim.animdata[b].pos;
				if (pos.empty()) continue;
				// Root motion rides the framemovement block; a translating start bone would
				// move the whole skeleton a second time.
				const bool rootMotionBone = rig.bones[b].name == "jx_c_start";
				bool constant = true;
				for (size_t f = 1; f < pos.size() && constant; f++) constant = pos[f].approx_equal(pos[0]);
				if (!rootMotionBone && (!constant || pos[0].approx_equal(rig.bones[b].pos))) continue;
				if (rootMotionBone && constant && pos[0].approx_equal(rig.bones[b].pos)) continue;
				if (rootMotionBone && g_KeepStartPos) continue;
				std::fill(pos.begin(), pos.end(), rig.bones[b].pos);
				anim.reencode = true;
				snapped++;
			}
		}
	}
	if (snapped) print("[+] %s: %d constant skeleton position tracks snapped to the rig base\n", rig.name.c_str(), snapped);
}

static bool ParseCollapsePose(const std::string& spec) {
	const size_t eq = spec.find('=');
	if (eq == std::string::npos || eq == 0) return false;
	CollapsePose_t cp;
	cp.param = spec.substr(0, eq);
	std::string rest = spec.substr(eq + 1);
	const size_t at = rest.find('@');
	if (at != std::string::npos) {
		cp.seqFilter = rest.substr(at + 1);
		rest = rest.substr(0, at);
	}
	if (rest.empty()) return false;
	cp.value = static_cast<float>(atof(rest.c_str()));
	g_CollapsePose.push_back(cp);
	return true;
}

static const CollapsePose_t* FindCollapsePose(const std::string& param, const std::string& seqname) {
	const CollapsePose_t* found = nullptr;
	for (const auto& cp : g_CollapsePose) {
		if (cp.param != param) continue;
		if (!cp.seqFilter.empty()) {
			if (seqname.find(cp.seqFilter) == std::string::npos) continue;
			return &cp;
		}
		if (!found) found = &cp;
	}
	return found;
}

// Blend dimensions index the rig's pose-parameter table, and later builds insert parameters
// mid-table (velocity_forward / velocityForward), so a retargeted clip re-indexes each blend by
// name onto the target rig. A blend on a parameter the target rig lacks must be collapsed first.
static bool g_PoseParamError = false;

static void RemapPoseParamsToTarget(temp::rig_t& rig, const TargetRig_t& target) {
	std::unordered_map<std::string, int> targetIndex;
	for (int i = 0; i < (int)target.rig.poseparams.size(); i++)
		targetIndex[target.rig.poseparams[i].name] = i;

	int remapped = 0;
	for (auto& seq : rig.sequences) {
		for (int d = 0; d < 2; d++) {
			const int pi = seq.paramindex[d];
			if (pi < 0)
				continue;
			const std::string name = pi < (int)rig.poseparams.size() ? rig.poseparams[pi].name : std::string();
			auto it = targetIndex.find(name);
			if (it != targetIndex.end()) {
				if (it->second != pi) remapped++;
				seq.paramindex[d] = it->second;
				continue;
			}
			if (seq.groupsize[d] <= 1) {
				seq.paramindex[d] = -1;
				continue;
			}
			printf("[!] Error: %s blends on pose parameter '%s' that the target rig lacks -- pass -collapsepose %s=<value>\n",
				seq.name.c_str(), name.c_str(), name.c_str());
			g_PoseParamError = true;
		}
	}
	if (remapped)
		print("[+] %s: %d blend dimensions re-indexed onto the target rig's pose parameters\n", rig.name.c_str(), remapped);
	rig.poseparams = target.rig.poseparams;
}

static void CollapsePoseParams(temp::rig_t& rig) {
	if (g_CollapsePose.empty()) return;
	int collapsed = 0;
	for (auto& seq : rig.sequences) {
		for (int d = 0; d < 2; d++) {
			const int pi = seq.paramindex[d];
			if (pi < 0 || pi >= (int)rig.poseparams.size() || seq.groupsize[d] <= 1) continue;
			const CollapsePose_t* cp = FindCollapsePose(rig.poseparams[pi].name, seq.name);
			if (!cp) continue;

			const int gs0 = seq.groupsize[0], gs1 = seq.groupsize[1];
			const int n = seq.groupsize[d];
			std::vector<float> keys(n);
			for (int k = 0; k < n; k++) {
				if (!seq.posekeys.empty()) keys[k] = seq.posekeys[(d == 0 ? 0 : gs0) + k];
				else keys[k] = seq.paramstart[d] + (seq.paramend[d] - seq.paramstart[d]) * (n > 1 ? (float)k / (n - 1) : 0.f);
			}
			int pick = 0;
			for (int k = 1; k < n; k++)
				if (fabsf(keys[k] - cp->value) < fabsf(keys[pick] - cp->value)) pick = k;

			std::vector<uint32_t> blends;
			for (int y = 0; y < gs1; y++)
				for (int x = 0; x < gs0; x++)
					if ((d == 0 ? x : y) == pick) blends.push_back(seq.blends[y * gs0 + x]);

			// Pose keys stay groupsize[0] + groupsize[1] floats; the collapsed dimension keeps one.
			std::vector<float> posekeys;
			if (!seq.posekeys.empty()) {
				if (d == 0) posekeys.push_back(keys[pick]);
				else for (int k = 0; k < gs0; k++) posekeys.push_back(seq.posekeys[k]);
				if (d == 1) posekeys.push_back(keys[pick]);
				else for (int k = 0; k < gs1; k++) posekeys.push_back(seq.posekeys[gs0 + k]);
			}

			seq.blends = std::move(blends);
			seq.groupsize[d] = 1;
			seq.paramindex[d] = -1;
			seq.paramstart[d] = 0.f;
			seq.paramend[d] = 1.f;
			seq.posekeys = (seq.groupsize[0] > 1 || seq.groupsize[1] > 1) ? std::move(posekeys) : std::vector<float>{};

			// Drop unique anims no surviving blend slot references and renumber.
			std::vector<int> remap(seq.anims.size(), -1);
			std::vector<temp::animdesc_t> anims;
			for (auto& b : seq.blends) {
				if (remap[b] < 0) {
					remap[b] = (int)anims.size();
					anims.push_back(std::move(seq.anims[b]));
				}
				b = remap[b];
			}
			seq.anims = std::move(anims);
			seq.numuniqueblends = (int)seq.anims.size();

			print("[+] %s: %s fixed at %g (key %g), now %dx%d\n", seq.name.c_str(), cp->param.c_str(), cp->value, keys[pick], seq.groupsize[0], seq.groupsize[1]);
			collapsed++;
		}
	}
	if (collapsed) print("[+] %s: %d blend dimensions collapsed\n", rig.name.c_str(), collapsed);
}

static int RunRseqMode(const std::string& input_path) {
	auto parser = Parsers.find(g_in_season);
	auto writer = Writers.find(g_out_season);
	if (parser == Parsers.end() || writer == Writers.end()) {
		printf("[!] Error: Unsupported assets version.\n");
		return 1;
	}

	std::vector<temp::rig_t> rigs;
	std::string in_dir = std::filesystem::is_regular_file(input_path) ? std::filesystem::path(input_path).parent_path().string() : input_path;
	std::filesystem::directory_entry entry = std::filesystem::directory_entry(in_dir);

	/* GATHER PATHS */
	GatherRigPaths(in_dir, entry, rigs);
	for (auto& rig : rigs) {
		std::filesystem::path rigpath = rig.rrigpath;
		std::filesystem::path rsonpath = rigpath.parent_path().string() + "\\" + rigpath.stem().string() + ".rson";
		if (std::filesystem::is_regular_file(rsonpath)) {
			auto data = parse_rson(rsonpath.string());
			rig.rsonpath = rsonpath.string();
			rig.rseqpaths = data["seqs"];
			rig.rigpaths = data["rigs"];
			//rig.materialpaths = data["matl"];
		}
	}

	if (rigs.empty()) {
		printf("[!] Error: No rrig files found in the specified directory.\n");
		return 1;
	}

	for (auto& rig : rigs) {
		/* PARSE */ {
			/* PARSE RRIG */ {
				uint32_t rigFileSize = (uint32_t)std::filesystem::file_size(rig.rrigpath);
				std::ifstream rrig_stream(rig.rrigpath, std::ios::binary);
				rrig_stream.seekg(0, std::ios::beg);
				std::vector<char> buffer(rigFileSize);
				rrig_stream.read(buffer.data(), rigFileSize);
				rrig_stream.close();

				parser->second.rrig(buffer.data(), rig);
				std::replace(rig.name.begin(), rig.name.end(), '\\', '/');

				print("\Converting %s...\n", rig.name.c_str());
			}
			rig.sequences.reserve(rig.rseqpaths.size());

		TargetRig_t target;
		if (!g_TargetRigDir.empty()) LoadTargetRig(rig, in_dir, target);

		/* PARSE RSEQ */ {
			parser->second.rseq(in_dir, rig);
		}

		if (!g_LabelMode.empty()) RelabelSequences(rig, in_dir);
		if (target.loaded) RemapRigToTarget(rig, target);
		if (target.loaded && g_SnapConstPos) SnapConstantPositions(rig);
		if (g_Inject) for (auto& seq : rig.sequences) InjectSequence(rig, seq);
		if (!g_RigName.empty()) rig.name = g_RigName;
		CollapsePoseParams(rig);
		if (target.loaded) RemapPoseParamsToTarget(rig, target);
		if (g_NoScale) DropScaleTracks(rig);

		if (!g_DumpRig.empty()) DumpRig(rig, g_DumpRig);
		if (!g_DumpTracks.empty()) {
			DumpTracks(rig, g_DumpTracks);
			continue;
		}
	}

		/* WRITE */ {
			if (std::filesystem::path(rig.name).extension() != ".rmdl") SortRigSequences(rig, false);
			/* WRITE RRIG */ {
				if (std::filesystem::path(rig.name).extension() != ".rmdl") writer->second.rrig(g_Outpath.empty() ? in_dir + "/conv" : g_Outpath, rig);
				if (rig.rseqpaths.empty()) continue;
			}

			/* WRITE RSEQ */ {
				writer->second.rseq(rig);
			}
		}
		rig.sequences.clear();
	}
	print("\n");

	/* PRINT REPAK ENTRIES */
	if (!g_NoEntries) print("\n\nRePak Entries:\n");
	for (auto& rig : rigs)  PrintRepakEntries(rig);
	verbose("[+] Succeeded!\n");

#ifdef _DEBUG
	print("Animation Data Compressed Types:\n");
	for (int i = 0; i < 8; i++) {
		print("\t%d: %d\n", i, comptypes[i]);
	}
#endif // _DEBUG

	if (!g_NoPause) system("pause");
	return g_PoseParamError ? 2 : 0;
}

static int RunMdlMode(const std::string& input_mdl, const std::string& override_rrig_path, const std::string& override_rseq_path) {
	auto writer = Writers.find(g_out_season);
	if (writer == Writers.end()) {
		printf("[!] Error: Unsupported assets version.\n");
		return 1;
	}

	std::ifstream mdl_stream(input_mdl, std::ios::binary);
	std::filesystem::path file_path = std::filesystem::absolute(input_mdl);
	std::string output_dir = g_Outpath.empty() ? file_path.parent_path().string() : g_Outpath;
	verbose("Reading: %s...\n", input_mdl.c_str());

	if (!std::filesystem::exists(input_mdl)) {
		printf("[!] Error: Input file does not exist.\n");
		return 1;
	}

	int magic = 0;
	mdl_stream.read(reinterpret_cast<char*>(&magic), sizeof(int));
	if (magic != 'TSDI') {
		printf("[!] Error: Input file is not a MDL file.\n");
		return 1;
	}

	int mdl_version = 0;
	mdl_stream.read(reinterpret_cast<char*>(&mdl_version), sizeof(int));

	uint32_t mdlFileSize = (uint32_t)std::filesystem::file_size(input_mdl);
	std::vector<char> buffer(mdlFileSize, 0);
	mdl_stream.seekg(0, std::ios::beg);
	mdl_stream.read(buffer.data(), mdlFileSize);
	mdl_stream.close();

	/* PARSE MDL */
	print("Parsing %s\n", file_path.filename().string().c_str());
	temp::rig_t rig;
	switch (mdl_version) {
	case 49:
		ParseMDL_v49(buffer.data(), rig, output_dir, override_rrig_path, override_rseq_path);
		break;
	case 53:
		ParseMDL_v53(buffer.data(), rig, output_dir, override_rrig_path, override_rseq_path);
		break;
	default:
		printf("Failed: This MDL v%d does not support yet, Only v49 and v53 are supported.\n", mdl_version);
		return 1;
	}

	if (!g_DumpTracks.empty())
		DumpTracks(rig, g_DumpTracks);

	SortRigSequences(rig, true);

	/* WRITE RRIG/RSEQ */
	print("\n\nWriting %s\n", rig.name.c_str());
	writer->second.rrig(output_dir, rig);
	print("Writing sequences\n");
	writer->second.rseq(rig);

	/* PRINT REPAK ENTRIES */
	if (!g_NoEntries) print("\n\nRePak Entries:\n");
	PrintRepakEntries(rig);
	verbose("[+] Succeeded!\n");
	if (!g_NoPause) system("pause");
	return 0;
}

int main(int argc, char* argv[]) {
	std::string input_mdl;
	std::string override_rseq_path;
	std::string override_rrig_path;

	std::string usage = "Usage: \n" \
		"  Mdl  mode : R5-AnimConv.exe <model.mdl> [-o <out season>] [-outpath <path>] [-rp <override_rrig_path>] [-sp <override_rseq_path>] [-verbose <level>] [-ne] [-comperr <acceptable error>]\n" \
		"  Rseq mode : R5-AnimConv.exe <parent directory> [-i <in season>] [-o <out season>] [-outpath <path>] [-verbose <level>] [-ne] [-comperr <acceptable error>]\n";

	//**Options:**
	//	- `-i <season>` - Input assets season(RSEQ mode only, range: 7-28 and 30, default: 28)
	//  - `-o <season>` - Output assets season (range: 3 and 21, default: 3)
	//  - `-outpath <path>` - Output directory (default: .\conv\)
	//	- `-verbose <level>` - Verbose output (0: No verbose, 1: Minimal, 2: Full verbose, default: 1)
	//	- `-ne` - Suppress RePak entries output
	//	- `-skipevents` - Skip events that may cause crashes
	//	- `-nopause` - No pause at execution end
	//	- `-comperr <float>` - Compression error threshold(0.5-2.0 recommended, 0.0 lossless, default: 1.0)
	//	- `-rp <path>` - Override internal rrig path(MDL mode only)
	//	- `-sp <path>` - Override internal rseq path(MDL mode only)

	if (argc < 2) {
		printf("%s", usage.c_str());
		system("pause");
		return 1;
	}

	input_mdl = argv[1];
	for (int i = 2; i < argc; ++i) {
		std::string arg = argv[i];
		ARG_VAL("-i", g_in_season, "[!] Error: -i requires input assets season.\n");
		ARG_VAL("-o", g_out_season, "[!] Error: -o requires output assets season.\n");
		ARG_VAL("-outpath", g_Outpath, "[!] Error: -outpath requires a path.\n");
		ARG_INT("-verbose", g_VerboseLevel, "[!] Error: -verbose requires a number.\n");
		ARG_BOOL("-ne", g_NoEntries);
		ARG_BOOL("-skipevents", g_SkipEvents);
		ARG_BOOL("-nopause", g_NoPause);
		ARG_FLT("-comperr", g_AnimCompressError, "[!] Error: -comperr requires a number.\n");
		ARG_VAL("-rp", override_rrig_path, "[!] Error: -rp requires a path.\n");
		ARG_VAL("-sp", override_rseq_path, "[!] Error: -sp requires a path.\n");
		ARG_VAL("-dumptracks", g_DumpTracks, "[!] Error: -dumptracks requires a path.\n");
		ARG_VAL("-targetrigs", g_TargetRigDir, "[!] Error: -targetrigs requires a path.\n");
		ARG_VAL("-dumprig", g_DumpRig, "[!] Error: -dumprig requires a path.\n");
		ARG_BOOL("-snapconstpos", g_SnapConstPos);
		ARG_BOOL("-keepstartpos", g_KeepStartPos);
		ARG_BOOL("-noscale", g_NoScale);
		ARG_BOOL("-inject", g_Inject);
		ARG_VAL("-rigname", g_RigName, "[!] Error: -rigname requires a rig path.\n");
		ARG_VAL("-label", g_LabelMode, "[!] Error: -label requires path or stem.\n");
		if (arg == "-snapbones") {
			if (++i >= argc) {
				printf("[!] Error: -snapbones requires a comma-separated bone list.\n");
				return 1;
			}
			std::stringstream ss(argv[i]);
			for (std::string name; std::getline(ss, name, ',');)
				if (!name.empty()) g_SnapBones.insert(name);
			g_SnapConstPos = true;
			continue;
		}
		if (arg == "-collapsepose") {
			if (++i >= argc || !ParseCollapsePose(argv[i])) {
				printf("[!] Error: -collapsepose requires <param>=<value>[@<sequence substring>].\n");
				return 1;
			}
			continue;
		}

		printf("Unknown option: %s \n%s", arg.c_str(), usage.c_str());
		return 1;
	}

	if (!std::filesystem::exists(input_mdl)) {
		printf("[!] Error: Input path does not exist.\n");
		return 1;
	}

	// MDL mode: input is a .mdl file
	if (std::filesystem::is_regular_file(input_mdl) && (std::filesystem::path(input_mdl).extension() == ".mdl")) {
		return RunMdlMode(input_mdl, override_rrig_path, override_rseq_path);
	}

	// RSEQ mode: input is a directory that contains animrig/ and animseq/
	return RunRseqMode(input_mdl);
}
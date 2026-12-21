#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <core/math_types.h>
#include <core/write_utils.h>


namespace temp {
	template<typename TPtrType>
	class StringTable {
		struct Entry {
			char*      base;
			char*      addr;
			TPtrType*  ptr;
			std::string str;
			int        dupindex;
		};
		std::unordered_map<std::string, int> dedup;
	public:
		std::vector<Entry> entries;

		void Init() {
			entries.clear();
			dedup.clear();
		}

		template<typename T>
		void Add(T* base, TPtrType* ptr, std::string str) {
			if (str.empty()) str = "";
			auto it = dedup.find(str);
			int dupidx = (it != dedup.end()) ? it->second : -1;
			if (dupidx == -1) dedup.emplace(str, (int)entries.size());
			entries.emplace_back(Entry{ (char*)base, nullptr, ptr, std::move(str), dupidx });
		}

		template<typename T>
		void Add(T* base, TPtrType* ptr, const char* str) {
			Add(base, ptr, std::string(str ? str : ""));
		}

		char* Write(char* pData) {
			char* nullAddr = nullptr;

			auto getOrWriteNull = [&]() -> char* {
				if (!nullAddr) {
					if constexpr (std::is_same_v<TPtrType, uint16_t>) { ALIGN2(pData); }
					nullAddr = pData;
					*pData++ = '\0';
				}
				return nullAddr;
			};

			for (auto& it : entries) {
				if (it.dupindex == -1) {
					if (it.str.empty()) {
						it.addr = getOrWriteNull();
						if (it.ptr) {
							if constexpr (std::is_same_v<TPtrType, int> || std::is_same_v<TPtrType, int32_t>) {
								*it.ptr = static_cast<TPtrType>(it.addr - it.base);
							}
							else if constexpr (std::is_same_v<TPtrType, uint16_t>) {
								EncodeShortOffset(it.base, it.addr, *it.ptr);
							}
						}
						continue;
					}

					if (it.ptr) {
						if constexpr (std::is_same_v<TPtrType, int> || std::is_same_v<TPtrType, int32_t>) {
							*it.ptr = static_cast<TPtrType>(pData - it.base);
						}
						else if constexpr (std::is_same_v<TPtrType, uint16_t>) {
							pData = EmitShortOffset(pData, it.base, *it.ptr);
						}
					}
					else {
						if constexpr (std::is_same_v<TPtrType, uint16_t>) { ALIGN2(pData); }
					}
					it.addr = pData;
					if (it.ptr) {
						const size_t length = it.str.length();
						strcpy_s(pData, length + 1, it.str.c_str());
						pData += length;
					}
					*pData++ = '\0';
				}
				else {
					if (it.ptr) {
						if constexpr (std::is_same_v<TPtrType, int> || std::is_same_v<TPtrType, int32_t>) {
							*it.ptr = static_cast<TPtrType>(entries[it.dupindex].addr - it.base);
						}
						else if constexpr (std::is_same_v<TPtrType, uint16_t>) {
							EncodeShortOffset(it.base, entries[it.dupindex].addr, *it.ptr);
						}
					}
				}
			}
			return pData;
		}
	};

	struct file_t {
		std::string path;
		std::vector<char> buffer;
		size_t size = 0;
	};

	struct animdata_t {
		std::vector<Vector3> pos;
		std::vector<Vector3> rot;
		std::vector<Vector3> scl;
		void resize(size_t size) {
			pos.resize(size);
			rot.resize(size);
			scl.resize(size);
		}
	};

	struct ikrule_t {
		int index = 0;
		int type = 4;
		int chain = 0;
		int bone = 0;
		int slot = 0;
		float height = 50.f;
		float radius = 15.f;
		float floor = 0.f;
		Vector3 pos{};
		Quaternion q{};
		float scale[6] = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
		uint32_t sectionframes = 0;
		int iStart = 0;
		float start = 0.f;
		float peak = 0.f;
		float tail = 1.f;
		float end = 1.f;
		float contact = 0.f;
		float drop = 0.f;
		float top = 0.f;
		std::string attachmentname = "";
		float endHeight = -100.f;
		temp::animdata_t ikruledata{};
	};

	struct framemovement_t {
		Vector4 scale{};
		int sectionframes = 0;
		std::vector<Vector4> movementdata{};
	};

	struct rig_t;
	struct animdesc_t {
		std::string name = "";
		float fps = 0;
		int32_t flags = 0;
		int32_t numframes = 0;
		int32_t sectionstallframes = 16;
		int32_t sectionframes = 0;
		uint32_t numsections = 1; // This will be replaced a new value by Write function

		void* pAnimDesc = nullptr;
		int32_t* pAnimSections = nullptr;

		file_t asqd{};
		bool asqdBfa6 = false; // payload begins with a 6-bit-per-bone flag array (S30 v13)
		uint64_t asqdGuid = 0; // animDataAsset of the source clip (S30 v13)
		uint16_t srcNumIkRules = 0;
		uint16_t srcIkRuleIndex = 0;
		int32_t srcAnimDescOffset = 0;
		int32_t srcSectionFrames = 0;
		uint16_t srcSectionStall = 0;
		std::vector<int32_t> srcSectionOffsets;
		bool asqdStub = false; // payload failed the RLE fit check; only the decoded base pose is usable
		bool reencode = false; // decoded tracks were edited; the source payload no longer describes them

		std::vector <animdata_t> animdata;
		// Per bone, the RLE::BONEPOS/BONEROT/BONESCALE channels the payload encodes;
		// every other channel holds the rig base it was initialized with.
		std::vector<uint8_t> tracked;
		bool trackedValid = false;
		std::vector<temp::ikrule_t> ikrules{};
		framemovement_t movement{};
		void InitData(const temp::rig_t& rig, bool badditive);
		void SubtractBase(int32_t numbones, const temp::rig_t& rig, bool badditive);
		bool IsAdditive() const { return flags & 0x4; }
	};

	struct seqevent_t {
		std::string name;
		float cycle;
		int32_t event;
		int32_t type;
		std::string options;

	};

	struct autolayer_t {
		uint64_t guidSequence;
		int16_t iSequence;
		int16_t iPose;
		int flags;
		float start;
		float peak;
		float tail;
		float end;
	};

	struct actmod_t {
		std::string name;
		bool negate;
	};

	class Sequence {
	public:
		std::string path;
		std::string outpath;
		std::string name;
		int32_t numbones = 0;
		uint32_t flags = 0u;
		std::string activityname;
		int32_t activity = 0u;
		int32_t actweight = 0u;
		Vector3 bbmin{};
		Vector3 bbmax{};
		int32_t groupsize[2] = { 0, 0 };
		int32_t paramindex[2] = { 0, 0 };
		float paramstart[2] = { 0, 0 };
		float paramend[2] = { 0, 0 };
		int32_t paramparent = 0;
		float fadeintime = 0.f;
		float fadeouttime = 0.f;
		int32_t localentrynode = 0;
		int32_t localexitnode = 0;
		int32_t nodeflags = 0;
		float entryphase = 0.f;
		float exitphase = 0.f;
		float lastframe = 0.f;
		int32_t nextseq = 0;
		int32_t pose = 0;
		// iklocks
		// keyvalue
		int32_t ikResetMask = 0;
		int32_t unk1 = 0;
		// weightfixup

		file_t extn{};

		int32_t numuniqueblends = 0u;
		std::vector<float> posekeys;
		std::vector<temp::seqevent_t> events;
		std::vector<temp::autolayer_t> autolayers;
		std::vector<temp::actmod_t> actmods;
		std::vector<float> weightlist;
		std::vector<uint32_t> blends;
		std::vector<temp::animdesc_t> anims;

		Sequence(const std::string name, const int32_t numbones) : name(name), numbones(numbones) {
			weightlist.resize(numbones);
		}

		inline bool IsAdditive() const { return flags & 0x4; }
	};

	struct rigdesc_t {
		Vector3 eyeposition{};
		Vector3 illumposition{};
		Vector3 hull_min{};
		Vector3 hull_max{};
		Vector3 view_bbmin{};
		Vector3 view_bbmax{};
		int flags;
		int numbones;
		int activitylistversion;
		float mass;
		int contents;
		float defaultFadeDist;
		float gathersize;
		std::string surfaceprop;
		Vector3 mins{};
		Vector3 maxs{};
	};

	struct bone_t {
		std::string name;
		int32_t parent = -1;
		uint32_t flags = 0u;
		int32_t bonecontroller[6] = { -1, -1, -1, -1, -1, -1 };
		int32_t proctype = 0;
		int32_t procindex = 0;
		int32_t physicsbone = 0;
		std::string surfaceprop;
		int32_t contents = 0;
		int32_t surfacepropLookup = 0;

		Vector3 pos{};
		Quaternion q{};
		Vector3 rot{};
		Vector3 scl{};
		Matrix3x4_t poseToBone{};
		Quaternion qAlignment{};
	};

	struct bbox_t {
		std::string name{};
		int bone;
		int group;
		Vector3 bbmin{};
		Vector3 bbmax{};
		int critShotOverride;
		std::string hitdataGroupOffset;
	};

	struct hitboxsets_t {
		std::string name;
		std::vector<temp::bbox_t> hitboxes;
	};

	struct nodedata_t {
		uint16_t tonode = 0;
		uint16_t seq = 0;
	};

	struct node_t {
		std::string name;
		std::vector<temp::nodedata_t> nodedatas;
	};

	struct poseparam_t {
		std::string name;
		int flags;
		float start;
		float end;
		float loop;
	};

	struct iklink_t {
		int bone;
		Vector3	kneeDir;
	};

	struct ikchain_t {
		std::string name;
		int linktype;
		std::vector<temp::iklink_t> iklinks;
		float unk;
	};


	struct rig_t {
		std::string rrigpath;
		std::string rsonpath;
		std::vector<std::string> rseqpaths;
		std::vector<std::string> rigpaths;
		//std::vector<std::string> materialpaths;

		temp::rigdesc_t hdr{};
		std::string name = "CANNOT LOAD RRIG NAME";
		std::vector<temp::bone_t> bones;
		std::vector<temp::hitboxsets_t> hitboxsets;
		std::vector<uint8_t> bonebyname;
		uint16_t ignorenode = 0;
		std::vector<temp::node_t> nodes;
		std::vector<temp::poseparam_t> poseparams;
		std::vector<temp::ikchain_t> ikchains;
		std::vector<temp::Sequence> sequences;
	};

	struct animblock_t {
		uint8_t type;
		int32_t start;
		int32_t end;
		int16_t coeffs[6] = {};
		uint8_t ncoeffs = 0;
	};
}

inline void temp::animdesc_t::InitData(const temp::rig_t& rig, bool badditive) {
	const Vector3 zero(0, 0, 0);
	const Vector3 one(1, 1, 1);
	const uint16_t numbones = uint16_t(rig.bones.size());
	animdata.resize(numbones);
	tracked.assign(numbones, 0);
	trackedValid = false;

	for (int i = 0; i < numbones; ++i) {
		auto& ad = animdata[i];
		ad.resize(numframes);

		if (badditive) {
			std::fill_n(ad.pos.begin(), numframes, zero);
			std::fill_n(ad.rot.begin(), numframes, zero);
			std::fill_n(ad.scl.begin(), numframes, one);
		}
		else {
			std::fill_n(ad.pos.begin(), numframes, rig.bones[i].pos);
			std::fill_n(ad.rot.begin(), numframes, rig.bones[i].rot);
			std::fill_n(ad.scl.begin(), numframes, rig.bones[i].scl);
		}
	}
}

inline void temp::animdesc_t::SubtractBase(int32_t numbones, const temp::rig_t& rig, bool badditive) {
	for (int i = 0; i < numbones; ++i) {
		auto& ad = animdata[i];

		const Vector3& basePos = rig.bones[i].pos;
		const Vector3& baseRot = rig.bones[i].rot;
		const Vector3& baseScl = rig.bones[i].scl;
		if (!badditive)
			for (auto& v : ad.pos) v -= basePos;
		for (auto& v : ad.scl) v -= baseScl;
	}
}

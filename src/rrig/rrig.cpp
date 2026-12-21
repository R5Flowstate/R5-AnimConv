#include <pch.h>
#include <rrig/rrig.h>

static void ParseRRIG_v121_bones(char* buffer, temp::rig_t& rig, int boneindex, int bonetablebynameindex) {
	rig.bones.resize(rig.hdr.numbones);
	auto* pBones = reinterpret_cast<r5::v121::mstudiobone_t*>(buffer + boneindex);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bones[i].name = STRING_FROM_IDX(&pBones[i], pBones[i].sznameindex);
		rig.bones[i].parent = pBones[i].parent;
		for (int j = 0; j < 6; j++) rig.bones[i].bonecontroller[j] = pBones[i].bonecontroller[j];
		rig.bones[i].pos = pBones[i].pos;
		rig.bones[i].q = pBones[i].quat;
		rig.bones[i].rot = pBones[i].rot;
		rig.bones[i].scl = pBones[i].scale;
		rig.bones[i].poseToBone = pBones[i].poseToBone;
		rig.bones[i].qAlignment = pBones[i].qAlignment;
		rig.bones[i].flags = pBones[i].flags;
		rig.bones[i].proctype = pBones[i].proctype; //
		rig.bones[i].procindex = pBones[i].procindex; //
		rig.bones[i].physicsbone = pBones[i].physicsbone; //
		rig.bones[i].contents = pBones[i].contents;
		rig.bones[i].surfacepropLookup = pBones[i].surfacepropLookup;
	}

	//bone by name
	auto* bonebyname = reinterpret_cast<uint8_t*>(buffer + bonetablebynameindex);
	rig.bonebyname.resize(rig.hdr.numbones);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bonebyname[i] = bonebyname[i];
	}
}

static void ParseRRIG_v16_bones(char* buffer, temp::rig_t& rig, uint32_t boneHdrOffset, uint32_t boneDataOffset, uint32_t bonetablebynameindex) {
	rig.bones.resize(rig.hdr.numbones);
	auto* pBones = reinterpret_cast<r5::v16::mstudiobonehdr_t*>(buffer + boneHdrOffset);
	auto* pBoneDatas = reinterpret_cast<r5::v16::mstudiobonedata_t*>(buffer + boneDataOffset);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bones[i].name = STRING_FROM_IDX(&pBones[i], pBones[i].sznameindex);
		rig.bones[i].parent = pBoneDatas[i].parent;
		rig.bones[i].pos = pBoneDatas[i].pos;
		rig.bones[i].q = pBoneDatas[i].quat;
		rig.bones[i].rot = pBoneDatas[i].rot;
		rig.bones[i].scl = pBoneDatas[i].scale;
		rig.bones[i].poseToBone = pBoneDatas[i].poseToBone;
		rig.bones[i].qAlignment = pBoneDatas[i].qAlignment;
		rig.bones[i].flags = pBoneDatas[i].flags;
		rig.bones[i].proctype = pBoneDatas[i].proctype;
		rig.bones[i].procindex = pBoneDatas[i].procindex;
		rig.bones[i].physicsbone = pBones[i].physicsbone;
		rig.bones[i].contents = pBones[i].contents;
		rig.bones[i].surfacepropLookup = pBones[i].surfacepropLookup;
	}

	//bone by name
	auto* bonebyname = reinterpret_cast<uint8_t*>(buffer + bonetablebynameindex);
	rig.bonebyname.resize(rig.hdr.numbones);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bonebyname[i] = bonebyname[i];
	}
}

static void ParseRRIG_v19_bones(char* buffer, temp::rig_t& rig, uint32_t linearboneindex, uint32_t boneHdrOffset, uint32_t boneDataOffset, uint32_t bonetablebynameindex) {
	rig.bones.resize(rig.hdr.numbones);
	auto* pLinearBoneIndexes = reinterpret_cast<r5::v19::mstudiolinearbone_t*>(buffer + linearboneindex);
	auto* pBones = reinterpret_cast<r5::v16::mstudiobonehdr_t*>(buffer + boneHdrOffset);
	auto* pBoneDatas = reinterpret_cast<r5::v19::mstudiobonedata_t*>(buffer + boneDataOffset);
	auto* pLinParent = reinterpret_cast<int16_t*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->parentindex);
	auto* pLinFlags = reinterpret_cast<uint16_t*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->flagsindex);
	auto* pLinPos = reinterpret_cast<Vector3*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->posindex);
	auto* pLinRot = reinterpret_cast<Vector3*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->rotindex);
	auto* pLinScl = reinterpret_cast<Vector3*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->scaleindex);
	auto* pLinQ = reinterpret_cast<Quaternion*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->quatindex);
	auto* pLinQalign = reinterpret_cast<Quaternion*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->qalignmentindex);
	auto* pLinMatrix = reinterpret_cast<Matrix3x4_t*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->posetoboneindex);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bones[i].name = STRING_FROM_IDX(&pBones[i], pBones[i].sznameindex);
		rig.bones[i].parent = pLinParent[i];
		rig.bones[i].pos = pLinPos[i];
		rig.bones[i].q = pLinQ[i];
		rig.bones[i].rot = pLinRot[i];
		rig.bones[i].scl = pLinScl[i];
		rig.bones[i].poseToBone = pLinMatrix[i];
		rig.bones[i].qAlignment = pLinQalign[i];
		rig.bones[i].flags = pLinFlags[i];
		rig.bones[i].proctype = pBoneDatas[i].proctype;
		rig.bones[i].procindex = pBoneDatas[i].procindex;
		rig.bones[i].physicsbone = pBones[i].physicsbone;
		rig.bones[i].contents = pBones[i].contents;
		rig.bones[i].surfacepropLookup = pBones[i].surfacepropLookup;
	}

	//bone by name
	auto* bonebyname = reinterpret_cast<uint8_t*>(buffer + bonetablebynameindex);
	rig.bonebyname.resize(rig.hdr.numbones);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bonebyname[i] = bonebyname[i];
	}
}

static void ParseRRIG_v8_nodes(char* buffer, temp::rig_t& rig, int numlocalnodes, int localnodenameindex, int nodedataindexindex) {
	//node name
	int* pNodenames = reinterpret_cast<int*>((buffer + localnodenameindex));
	for (int i = 0; i < numlocalnodes; i++) {
		temp::node_t node{};
		node.name = STRING_FROM_IDX(reinterpret_cast<char*>(buffer), pNodenames[i]);
		if (node.name == "NODE_IGNORE") rig.ignorenode = i + 1;
		rig.nodes.push_back(node);
	}

	//node data
	int* pNodeDataIndexes = reinterpret_cast<int*>(buffer + nodedataindexindex);
	for (int i = 0; i < numlocalnodes; i++) {
		int transitionCount = *reinterpret_cast<int*>(buffer + pNodeDataIndexes[i]);

		for (int j = 0; j < transitionCount; j++) {
			auto* pNodeDataV8 = reinterpret_cast<r5::v8::nodedata_t*>(buffer + pNodeDataIndexes[i] + sizeof(int));
			temp::nodedata_t nodedata{};
			nodedata.tonode = pNodeDataV8[j].tonode;
			nodedata.seq = pNodeDataV8[j].seq;
			rig.nodes[i].nodedatas.push_back(nodedata);
		}
	}
}

static void ParseRRIG_v14_nodes(char* buffer, temp::rig_t& rig, int numlocalnodes, int localnodenameindex, int nodedataindexindex) {
	//node name
	int* pNodenames = reinterpret_cast<int*>((buffer + localnodenameindex));
	for (int i = 0; i < numlocalnodes; i++) {
		temp::node_t node{};
		node.name = STRING_FROM_IDX(pNodenames, pNodenames[i]);
		rig.nodes.push_back(node);
	}

	//node data
	int* pNodeDataIndexes = reinterpret_cast<int*>(buffer + nodedataindexindex);
	for (int i = 0; i < numlocalnodes; i++) {
		int transitionCount = *reinterpret_cast<int*>(buffer + pNodeDataIndexes[i]);

		for (int j = 0; j < transitionCount; j++) {
			auto* pNodeDataV14 = reinterpret_cast<r5::v8::nodedata_t*>(buffer + pNodeDataIndexes[i] + sizeof(int));
			temp::nodedata_t nodedata{};
			nodedata.tonode = pNodeDataV14[j].tonode;
			nodedata.seq = pNodeDataV14[j].seq;
			rig.nodes[i].nodedatas.push_back(nodedata);
		}
	}
}

static void ParseRRIG_v16_nodes(char* buffer, temp::rig_t& rig, int numlocalnodes, int localnodenameindex, int localNodeDataOffset) {
	//node name
	auto* pNodenames = reinterpret_cast<uint16_t*>((buffer + localnodenameindex));
	for (int i = 0; i < numlocalnodes; i++) {
		temp::node_t node{};
		node.name = STRING_FROM_IDX(pNodenames, pNodenames[i]);
		rig.nodes.push_back(node);
	}

	//node data
	auto* pNodeDataIndexes = reinterpret_cast<uint16_t*>(buffer + localNodeDataOffset);
	for (int i = 0; i < numlocalnodes; i++) {
		uint16_t transitionCount = *reinterpret_cast<uint16_t*>((char*)pNodeDataIndexes + pNodeDataIndexes[i]);

		for (int j = 0; j < transitionCount; j++) {
			auto* pNodeDataV14 = reinterpret_cast<r5::v8::nodedata_t*>((char*)pNodeDataIndexes + pNodeDataIndexes[i] + sizeof(uint16_t));
			temp::nodedata_t nodedata{};
			nodedata.tonode = pNodeDataV14[j].tonode;
			nodedata.seq = pNodeDataV14[j].seq;
			rig.nodes[i].nodedatas.push_back(nodedata);
		}
	}
}

static void ParseRRIG_v8_hitboxes(char* buffer, temp::rig_t& rig, int numhitboxsets, int hitboxsetindex) {
	//hboxset
	auto* pHitboxsets = PTR_FROM_IDX(r5::v8::mstudiohitboxset_t, buffer, hitboxsetindex);
	rig.hitboxsets.resize(numhitboxsets);
	for (int i = 0; i < numhitboxsets; i++) {
		rig.hitboxsets[i].name = STRING_FROM_IDX(&pHitboxsets[i], pHitboxsets[i].sznameindex);
		verbose("");
		for (int j = 0; j < pHitboxsets[i].numhitboxes; j++) {
			auto* pHitbox = PTR_FROM_IDX(r5::v8::mstudiobbox_t, &pHitboxsets[i], pHitboxsets[i].hitboxindex);
			temp::bbox_t hitbox{};
			hitbox.name = STRING_FROM_IDX(&pHitbox[j], pHitbox[j].szhitboxnameindex);
			hitbox.hitdataGroupOffset = STRING_FROM_IDX(&pHitbox[j], pHitbox[j].hitdataGroupOffset);
			hitbox.bone = pHitbox[j].bone;
			hitbox.group = pHitbox[j].group;
			hitbox.bbmin = pHitbox[j].bbmin;
			hitbox.bbmax = pHitbox[j].bbmax;
			hitbox.critShotOverride = pHitbox[j].critShotOverride;
			rig.hitboxsets[i].hitboxes.push_back(hitbox);
		}
	}
}

static void ParseRRIG_v16_hitboxes(char* buffer, temp::rig_t& rig, int numhitboxsets, int hitboxsetindex) {
	//hboxset
	auto* pHitboxsets = PTR_FROM_IDX(r5::v16::mstudiohitboxset_t, buffer, hitboxsetindex);
	rig.hitboxsets.resize(numhitboxsets);
	for (int i = 0; i < numhitboxsets; i++) {
		rig.hitboxsets[i].name = STRING_FROM_IDX(&pHitboxsets[i], pHitboxsets[i].sznameindex);
		for (int j = 0; j < pHitboxsets[i].numhitboxes; j++) {
			auto* pHitbox = PTR_FROM_IDX(r5::v16::mstudiobbox_t, &pHitboxsets[i], pHitboxsets[i].hitboxindex);
			temp::bbox_t hitbox{};
			hitbox.name = STRING_FROM_IDX(&pHitbox[j], pHitbox[j].szhitboxnameindex);
			hitbox.hitdataGroupOffset = STRING_FROM_IDX(&pHitbox[j], pHitbox[j].hitdataGroupOffset);
			hitbox.bone = pHitbox[j].bone;
			hitbox.group = pHitbox[j].group;
			hitbox.bbmin = pHitbox[j].bbmin;
			hitbox.bbmax = pHitbox[j].bbmax;
			hitbox.critShotOverride = 0;
			rig.hitboxsets[i].hitboxes.push_back(hitbox);
		}
	}
}

static void ParseRRIG_v8_poseparams(char* buffer, temp::rig_t& rig, int numlocalposeparameters, int localposeparamindex) {
	//pose param
	auto* pPoseparams = PTR_FROM_IDX(r5::v8::mstudioposeparamdesc_t, buffer, localposeparamindex);
	for (int i = 0; i < numlocalposeparameters; i++) {
		temp::poseparam_t poseparam{};
		poseparam.name = STRING_FROM_IDX(&pPoseparams[i], pPoseparams[i].sznameindex);
		poseparam.start = pPoseparams[i].start;
		poseparam.end = pPoseparams[i].end;
		poseparam.flags = pPoseparams[i].flags;
		poseparam.loop = pPoseparams[i].loop;
		rig.poseparams.push_back(poseparam);
	}
}

static void ParseRRIG_v16_poseparams(char* buffer, temp::rig_t& rig, int numlocalposeparameters, int localposeparamindex) {
	//pose param
	auto* pPoseparams = PTR_FROM_IDX(r5::v16::mstudioposeparamdesc_t, buffer, localposeparamindex);
	for (int i = 0; i < numlocalposeparameters; i++) {
		temp::poseparam_t poseparam{};
		poseparam.name = STRING_FROM_IDX(&pPoseparams[i], pPoseparams[i].sznameindex);
		poseparam.start = pPoseparams[i].start;
		poseparam.end = pPoseparams[i].end;
		poseparam.flags = pPoseparams[i].flags;
		poseparam.loop = pPoseparams[i].loop;
		rig.poseparams.push_back(poseparam);
	}
}

static void ParseRRIG_v8_ikchains(char* buffer, temp::rig_t& rig, int numikchains, int ikchainindex) {
	//ik chains
	auto* pIkchains = PTR_FROM_IDX(r5::v8::mstudioikchain_t, buffer, ikchainindex);
	for (int i = 0; i < numikchains; i++) {
		temp::ikchain_t ikchain{};
		ikchain.name = STRING_FROM_IDX(&pIkchains[i], pIkchains[i].sznameindex);
		ikchain.linktype = pIkchains[i].linktype;
		ikchain.unk = pIkchains[i].unk;

		auto* pIklinks = PTR_FROM_IDX(r5::v8::mstudioiklink_t, &pIkchains[i], pIkchains[i].linkindex);
		for (int j = 0; j < pIkchains[i].numlinks; j++) {
			temp::iklink_t iklink{};
			iklink.bone = pIklinks[j].bone;
			iklink.kneeDir = pIklinks[j].kneeDir;
			ikchain.iklinks.push_back(iklink);
		}
		rig.ikchains.push_back(ikchain);
	}
}

static void ParseRRIG_v16_ikchains(char* buffer, temp::rig_t& rig, int numikchains, int ikchainindex) {
	//ik chains
	auto* pIkchains = PTR_FROM_IDX(r5::v16::mstudioikchain_t, buffer, ikchainindex);
	for (int i = 0; i < numikchains; i++) {
		temp::ikchain_t ikchain{};
		ikchain.name = STRING_FROM_IDX(&pIkchains[i], pIkchains[i].sznameindex);
		ikchain.linktype = pIkchains[i].linktype;
		ikchain.unk = pIkchains[i].unk;

		auto* pIklinks = PTR_FROM_IDX(r5::v8::mstudioiklink_t, &pIkchains[i], pIkchains[i].linkindex);
		for (int j = 0; j < pIkchains[i].numlinks; j++) {
			temp::iklink_t iklink{};
			iklink.bone = pIklinks[j].bone;
			iklink.kneeDir = pIklinks[j].kneeDir;
			ikchain.iklinks.push_back(iklink);
		}
		rig.ikchains.push_back(ikchain);
	}
}

void ParseRRIG_v121(char* buffer, temp::rig_t& rig) {
	// Header
	auto* pRigHdr = reinterpret_cast<r5::v121::studiohdr_t*>(buffer);
	rig.name = STRING_FROM_IDX(pRigHdr, pRigHdr->sznameindex);
	rig.hdr.eyeposition = pRigHdr->eyeposition;
	rig.hdr.illumposition = pRigHdr->illumposition;
	rig.hdr.hull_min = pRigHdr->hull_min;
	rig.hdr.hull_max = pRigHdr->hull_max;
	rig.hdr.view_bbmin = pRigHdr->view_bbmin;
	rig.hdr.view_bbmax = pRigHdr->view_bbmax;
	rig.hdr.flags = pRigHdr->flags;
	rig.hdr.numbones = pRigHdr->numbones;
	rig.hdr.activitylistversion = pRigHdr->activitylistversion;
	rig.hdr.mass = pRigHdr->mass;
	rig.hdr.contents = pRigHdr->contents;
	rig.hdr.defaultFadeDist = pRigHdr->fadeDistance;
	rig.hdr.gathersize = pRigHdr->gathersize;
	rig.hdr.mins = pRigHdr->mins;
	rig.hdr.maxs = pRigHdr->maxs;
	rig.hdr.surfaceprop = STRING_FROM_IDX(pRigHdr, pRigHdr->surfacepropindex);

	ParseRRIG_v121_bones(buffer, rig, pRigHdr->boneindex, pRigHdr->bonetablebynameindex);
	ParseRRIG_v8_hitboxes(buffer, rig, pRigHdr->numhitboxsets, pRigHdr->hitboxsetindex);
	ParseRRIG_v8_nodes(buffer, rig, pRigHdr->numlocalnodes, pRigHdr->localnodenameindex, pRigHdr->nodedataindexindex);
	ParseRRIG_v8_poseparams(buffer, rig, pRigHdr->numlocalposeparameters, pRigHdr->localposeparamindex);
	ParseRRIG_v8_ikchains(buffer, rig, pRigHdr->numikchains, pRigHdr->ikchainindex);
}

void ParseRRIG_v13(char* buffer, temp::rig_t& rig) {
	// Header
	auto* pRigHdr = reinterpret_cast<r5::v13::studiohdr_t*>(buffer);
	rig.name = STRING_FROM_IDX(pRigHdr, pRigHdr->sznameindex);
	rig.hdr.eyeposition = pRigHdr->eyeposition;
	rig.hdr.illumposition = pRigHdr->illumposition;
	rig.hdr.hull_min = pRigHdr->hull_min;
	rig.hdr.hull_max = pRigHdr->hull_max;
	rig.hdr.view_bbmin = pRigHdr->view_bbmin;
	rig.hdr.view_bbmax = pRigHdr->view_bbmax;
	rig.hdr.flags = pRigHdr->flags;
	rig.hdr.numbones = pRigHdr->numbones;
	rig.hdr.activitylistversion = pRigHdr->activitylistversion;
	rig.hdr.mass = pRigHdr->mass;
	rig.hdr.contents = pRigHdr->contents;
	rig.hdr.defaultFadeDist = pRigHdr->fadeDistance;
	rig.hdr.gathersize = pRigHdr->gathersize;
	rig.hdr.mins = pRigHdr->mins;
	rig.hdr.maxs = pRigHdr->maxs;
	rig.hdr.surfaceprop = STRING_FROM_IDX(pRigHdr, pRigHdr->surfacepropindex);

	ParseRRIG_v121_bones(buffer, rig, pRigHdr->boneindex, pRigHdr->bonetablebynameindex);
	ParseRRIG_v8_hitboxes(buffer, rig, pRigHdr->numhitboxsets, pRigHdr->hitboxsetindex);
	ParseRRIG_v8_nodes(buffer, rig, pRigHdr->numlocalnodes, pRigHdr->localnodenameindex, pRigHdr->nodedataindexindex);
	ParseRRIG_v8_poseparams(buffer, rig, pRigHdr->numlocalposeparameters, pRigHdr->localposeparamindex);
	ParseRRIG_v8_ikchains(buffer, rig, pRigHdr->numikchains, pRigHdr->ikchainindex);
}

void ParseRRIG_v14(char* buffer, temp::rig_t& rig) {
	// Header
	auto* pRigHdr = reinterpret_cast<r5::v14::studiohdr_t*>(buffer);
	rig.name = STRING_FROM_IDX(pRigHdr, pRigHdr->sznameindex);
	rig.hdr.eyeposition = pRigHdr->eyeposition;
	rig.hdr.illumposition = pRigHdr->illumposition;
	rig.hdr.hull_min = pRigHdr->hull_min;
	rig.hdr.hull_max = pRigHdr->hull_max;
	rig.hdr.view_bbmin = pRigHdr->view_bbmin;
	rig.hdr.view_bbmax = pRigHdr->view_bbmax;
	rig.hdr.flags = pRigHdr->flags;
	rig.hdr.numbones = pRigHdr->numbones;
	rig.hdr.activitylistversion = pRigHdr->activitylistversion;
	rig.hdr.mass = pRigHdr->mass;
	rig.hdr.contents = pRigHdr->contents;
	rig.hdr.defaultFadeDist = pRigHdr->fadeDistance;
	rig.hdr.gathersize = pRigHdr->gathersize;
	rig.hdr.mins = pRigHdr->bvhMin;
	rig.hdr.maxs = pRigHdr->bvhMax;
	rig.hdr.surfaceprop = STRING_FROM_IDX(pRigHdr, pRigHdr->surfacepropindex);

	ParseRRIG_v121_bones(buffer, rig, pRigHdr->boneindex, pRigHdr->bonetablebynameindex);
	ParseRRIG_v8_hitboxes(buffer, rig, pRigHdr->numhitboxsets, pRigHdr->hitboxsetindex);
	ParseRRIG_v16_nodes(buffer, rig, pRigHdr->numlocalnodes, pRigHdr->localnodenameindex, pRigHdr->localNodeDataOffset);
	ParseRRIG_v8_poseparams(buffer, rig, pRigHdr->numlocalposeparameters, pRigHdr->localposeparamindex);
	ParseRRIG_v8_ikchains(buffer, rig, pRigHdr->numikchains, pRigHdr->ikchainindex);
}

void ParseRRIG_v16(char* buffer, temp::rig_t& rig) {
	// Header
	auto* pRigHdr = reinterpret_cast<r5::v16::studiohdr_t*>(buffer);
	rig.name = STRING_FROM_IDX(pRigHdr, pRigHdr->sznameindex);
	rig.hdr.illumposition = pRigHdr->illumposition;
	rig.hdr.hull_min = pRigHdr->hull_min;
	rig.hdr.hull_max = pRigHdr->hull_max;
	rig.hdr.view_bbmin = pRigHdr->view_bbmin;
	rig.hdr.view_bbmax = pRigHdr->view_bbmax;
	rig.hdr.flags = pRigHdr->flags;
	rig.hdr.numbones = pRigHdr->numbones;
	rig.hdr.activitylistversion = pRigHdr->activitylistversion;
	rig.hdr.mass = pRigHdr->mass;
	rig.hdr.defaultFadeDist = pRigHdr->fadeDistance;
	rig.hdr.gathersize = pRigHdr->gathersize;
	rig.hdr.surfaceprop = STRING_FROM_IDX(pRigHdr, pRigHdr->surfacepropindex);

	ParseRRIG_v16_bones(buffer, rig, pRigHdr->boneindex, pRigHdr->boneDataOffset, pRigHdr->bonetablebynameindex);
	ParseRRIG_v16_hitboxes(buffer, rig, pRigHdr->numhitboxsets, pRigHdr->hitboxsetindex);
	ParseRRIG_v16_nodes(buffer, rig, pRigHdr->numlocalnodes, pRigHdr->localnodenameindex, pRigHdr->nodedataindexindex);
	ParseRRIG_v16_poseparams(buffer, rig, pRigHdr->numlocalposeparameters, pRigHdr->localposeparamindex);
	ParseRRIG_v16_ikchains(buffer, rig, pRigHdr->numikchains, pRigHdr->ikchainindex);
}

void ParseRRIG_v17(char* buffer, temp::rig_t& rig) {
	// Header
	auto* pRigHdr = reinterpret_cast<r5::v17::studiohdr_t*>(buffer);
	rig.name = STRING_FROM_IDX(pRigHdr, pRigHdr->sznameindex);
	rig.hdr.illumposition = pRigHdr->illumposition;
	rig.hdr.hull_min = pRigHdr->hull_min;
	rig.hdr.hull_max = pRigHdr->hull_max;
	rig.hdr.view_bbmin = pRigHdr->view_bbmin;
	rig.hdr.view_bbmax = pRigHdr->view_bbmax;
	rig.hdr.flags = pRigHdr->flags;
	rig.hdr.numbones = pRigHdr->boneCount;
	rig.hdr.activitylistversion = pRigHdr->activitylistversion;
	rig.hdr.mass = pRigHdr->mass;
	rig.hdr.defaultFadeDist = pRigHdr->fadeDistance;
	rig.hdr.gathersize = pRigHdr->gathersize;
	rig.hdr.surfaceprop = STRING_FROM_IDX(pRigHdr, pRigHdr->surfacepropindex);

	ParseRRIG_v16_bones(buffer, rig, pRigHdr->boneHdrOffset, pRigHdr->boneDataOffset, pRigHdr->bonetablebynameindex);
	ParseRRIG_v16_hitboxes(buffer, rig, pRigHdr->numhitboxsets, pRigHdr->hitboxsetindex);
	ParseRRIG_v16_nodes(buffer, rig, pRigHdr->numlocalnodes, pRigHdr->localnodenameindex, pRigHdr->localNodeDataOffset);
	ParseRRIG_v16_poseparams(buffer, rig, pRigHdr->numlocalposeparameters, pRigHdr->localposeparamindex);
	ParseRRIG_v16_ikchains(buffer, rig, pRigHdr->numikchains, pRigHdr->ikchainindex);
}

void ParseRRIG_v19(char* buffer, temp::rig_t& rig) {
	// Header
	auto* pRigHdr = reinterpret_cast<r5::v19::studiohdr_t*>(buffer);
	rig.name = STRING_FROM_IDX(pRigHdr, pRigHdr->sznameindex);
	rig.hdr.illumposition = pRigHdr->illumposition;
	rig.hdr.hull_min = pRigHdr->hull_min;
	rig.hdr.hull_max = pRigHdr->hull_max;
	rig.hdr.view_bbmin = pRigHdr->view_bbmin;
	rig.hdr.view_bbmax = pRigHdr->view_bbmax;
	rig.hdr.flags = pRigHdr->flags;
	rig.hdr.numbones = pRigHdr->boneCount;
	rig.hdr.activitylistversion = pRigHdr->activitylistversion;
	rig.hdr.mass = pRigHdr->mass;
	rig.hdr.contents = pRigHdr->contents;
	rig.hdr.defaultFadeDist = pRigHdr->fadeDistance;
	rig.hdr.gathersize = pRigHdr->gathersize;
	rig.hdr.surfaceprop = STRING_FROM_IDX(pRigHdr, pRigHdr->surfacepropindex);

	ParseRRIG_v19_bones(buffer, rig, pRigHdr->linearboneindex, pRigHdr->boneHdrOffset, pRigHdr->boneDataOffset, pRigHdr->bonetablebynameindex);
	ParseRRIG_v16_hitboxes(buffer, rig, pRigHdr->numhitboxsets, pRigHdr->hitboxsetindex);
	ParseRRIG_v16_nodes(buffer, rig, pRigHdr->numlocalnodes, pRigHdr->localnodenameindex, pRigHdr->localNodeDataOffset);
	ParseRRIG_v16_poseparams(buffer, rig, pRigHdr->numlocalposeparameters, pRigHdr->localposeparamindex);
	ParseRRIG_v16_ikchains(buffer, rig, pRigHdr->numikchains, pRigHdr->ikchainindex);
}

// S30 (arig v7): v30 studio header; the linear bone flags array is u32/bone
// (chain: flags, parent, pos, quat, qalign, scale, rot, posetobone).
static void ParseRRIG_v30_bones(char* buffer, temp::rig_t& rig, uint32_t linearBase, uint32_t boneHdrOffset, uint32_t boneDataOffset, uint32_t bonetablebynameindex) {
	rig.bones.resize(rig.hdr.numbones);
	auto* pLinearBoneIndexes = reinterpret_cast<r5::v19::mstudiolinearbone_t*>(buffer + linearBase);
	auto* pBones = reinterpret_cast<r5::v16::mstudiobonehdr_t*>(buffer + boneHdrOffset);
	auto* pBoneDatas = reinterpret_cast<r5::v19::mstudiobonedata_t*>(buffer + boneDataOffset);
	auto* pLinParent = reinterpret_cast<int16_t*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->parentindex);
	auto* pLinFlags = reinterpret_cast<uint32_t*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->flagsindex);
	auto* pLinPos = reinterpret_cast<Vector3*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->posindex);
	auto* pLinRot = reinterpret_cast<Vector3*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->rotindex);
	auto* pLinScl = reinterpret_cast<Vector3*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->scaleindex);
	auto* pLinQ = reinterpret_cast<Quaternion*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->quatindex);
	auto* pLinQalign = reinterpret_cast<Quaternion*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->qalignmentindex);
	auto* pLinMatrix = reinterpret_cast<Matrix3x4_t*>((char*)pLinearBoneIndexes + pLinearBoneIndexes->posetoboneindex);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bones[i].name = STRING_FROM_IDX(&pBones[i], pBones[i].sznameindex);
		rig.bones[i].parent = pLinParent[i];
		rig.bones[i].pos = pLinPos[i];
		rig.bones[i].q = pLinQ[i];
		rig.bones[i].rot = pLinRot[i];
		rig.bones[i].scl = pLinScl[i];
		rig.bones[i].poseToBone = pLinMatrix[i];
		rig.bones[i].qAlignment = pLinQalign[i];
		rig.bones[i].flags = pLinFlags[i];
		rig.bones[i].proctype = pBoneDatas[i].proctype;
		rig.bones[i].procindex = pBoneDatas[i].procindex;
		rig.bones[i].physicsbone = pBones[i].physicsbone;
		rig.bones[i].contents = pBones[i].contents;
		rig.bones[i].surfacepropLookup = pBones[i].surfacepropLookup;
	}

	//bone by name (u16 per bone in S30)
	auto* bonebyname = reinterpret_cast<uint16_t*>(buffer + bonetablebynameindex);
	rig.bonebyname.resize(rig.hdr.numbones);
	for (int i = 0; i < rig.hdr.numbones; i++) {
		rig.bonebyname[i] = static_cast<uint8_t>(bonebyname[i]);
	}
}

void ParseRRIG_v30(char* buffer, temp::rig_t& rig) {
	// Header
	auto* pRigHdr = reinterpret_cast<r5::v30::studiohdr_t*>(buffer);
	rig.name = STRING_FROM_IDX(pRigHdr, pRigHdr->sznameindex);
	rig.hdr.illumposition = pRigHdr->illumposition;
	rig.hdr.hull_min = pRigHdr->hull_min;
	rig.hdr.hull_max = pRigHdr->hull_max;
	rig.hdr.view_bbmin = pRigHdr->view_bbmin;
	rig.hdr.view_bbmax = pRigHdr->view_bbmax;
	rig.hdr.flags = pRigHdr->flags;
	rig.hdr.numbones = pRigHdr->boneCount;
	rig.hdr.activitylistversion = pRigHdr->activitylistversion;
	rig.hdr.mass = pRigHdr->mass;
	rig.hdr.contents = pRigHdr->contents;
	rig.hdr.defaultFadeDist = pRigHdr->fadeDistance;
	rig.hdr.gathersize = pRigHdr->gathersize;
	rig.hdr.surfaceprop = STRING_FROM_IDX(pRigHdr, pRigHdr->surfacepropindex);

	ParseRRIG_v30_bones(buffer, rig, OFFSET(pRigHdr->linearboneindex), pRigHdr->boneHdrOffset, pRigHdr->boneDataOffset, pRigHdr->bonetablebynameindex);
	ParseRRIG_v16_hitboxes(buffer, rig, pRigHdr->numhitboxsets, pRigHdr->hitboxsetindex);
	ParseRRIG_v16_nodes(buffer, rig, pRigHdr->numlocalnodes, pRigHdr->localnodenameindex, pRigHdr->localNodeDataOffset);
	ParseRRIG_v16_poseparams(buffer, rig, pRigHdr->numlocalposeparameters, pRigHdr->localposeparamindex);
	ParseRRIG_v16_ikchains(buffer, rig, pRigHdr->numikchains, pRigHdr->ikchainindex);
}

void WriteRRIG_v8(std::string output_dir, const temp::rig_t& rig) {
	std::vector<char> buffer(8 * 1024 * 1024, 0);
	char* pBase = buffer.data();
	char* pData = pBase;
	temp::StringTable<int32_t> stringTables{};
	stringTables.Init();

	// Header
	auto* pRigHdr = reinterpret_cast<r5::v8::studiohdr_t*>(pData);

	pRigHdr->id = 'TSDI';
	pRigHdr->version = 54;
	pRigHdr->checksum = 0x454E494E;
	strncpy_s(pRigHdr->name, 64, rig.name.c_str() + std::max<int>(0, rig.name.size() - 63), _TRUNCATE);
	pRigHdr->eyeposition = rig.hdr.eyeposition;
	pRigHdr->flags = rig.hdr.flags;
	pRigHdr->numbones = rig.hdr.numbones;
	pRigHdr->activitylistversion = rig.hdr.activitylistversion;
	pRigHdr->defaultFadeDist = rig.hdr.defaultFadeDist;
	pRigHdr->mass = rig.hdr.mass;
	pRigHdr->contents = rig.hdr.contents;
	pRigHdr->mins = rig.hdr.mins;
	pRigHdr->maxs = rig.hdr.maxs;
	pData += sizeof(r5::v8::studiohdr_t);

	stringTables.Add((char*)pRigHdr, &pRigHdr->sznameindex, rig.name);
	stringTables.Add((char*)pRigHdr, &pRigHdr->surfacepropindex, rig.hdr.surfaceprop);

	// Bones
	pRigHdr->boneindex = static_cast<int32_t>(pData - pBase);
	auto* pBones = reinterpret_cast<r5::v8::mstudiobone_t*>(pData);
	for (int i = 0; i < pRigHdr->numbones; i++) {
		auto& bone = rig.bones[i];
		stringTables.Add((char*)&pBones[i], &pBones[i].sznameindex, bone.name);
		pBones[i].parent = bone.parent;
		pBones[i].bonecontroller[0] = bone.bonecontroller[0];
		pBones[i].bonecontroller[1] = bone.bonecontroller[1];
		pBones[i].bonecontroller[2] = bone.bonecontroller[2];
		pBones[i].bonecontroller[3] = bone.bonecontroller[3];
		pBones[i].bonecontroller[4] = bone.bonecontroller[4];
		pBones[i].bonecontroller[5] = bone.bonecontroller[5];
		pBones[i].pos = bone.pos;
		pBones[i].quat = bone.q;
		pBones[i].rot = bone.rot;
		pBones[i].scale = bone.scl;
		pBones[i].poseToBone = bone.poseToBone;
		pBones[i].qAlignment = bone.qAlignment;
		pBones[i].flags = bone.flags;
		pBones[i].proctype = bone.proctype; //
		pBones[i].procindex = bone.procindex; //
		pBones[i].physicsbone = bone.physicsbone; //
		stringTables.Add((char*)&pBones[i], &pBones[i].surfacepropidx, bone.surfaceprop);
		pBones[i].contents = bone.contents;
		pBones[i].surfacepropLookup = bone.surfacepropLookup;
	}
	pData += pRigHdr->numbones * sizeof(r5::v8::mstudiobone_t);

	// bonecontroller?
	pRigHdr->numbonecontrollers = 0;
	pRigHdr->bonecontrollerindex = static_cast<uint32_t>(pData - pBase);

	//hboxset
	pRigHdr->numhitboxsets = static_cast<uint32_t>(rig.hitboxsets.size());
	pRigHdr->hitboxsetindex = static_cast<uint32_t>(pData - pBase);
	auto* pHitboxsets = reinterpret_cast<r5::v8::mstudiohitboxset_t*>(pData);
	for (int i = 0; i < pRigHdr->numhitboxsets; i++) {
		stringTables.Add((char*)&pHitboxsets[i], &pHitboxsets[i].sznameindex, rig.hitboxsets[i].name);
		pHitboxsets[i].numhitboxes = static_cast<uint32_t>(rig.hitboxsets[i].hitboxes.size());
		pData += sizeof(r5::v8::mstudiohitboxset_t);
	}

	for (int i = 0; i < pRigHdr->numhitboxsets; i++) {
		auto* pHitboxes = reinterpret_cast<r5::v8::mstudiobbox_t*>(pData);
		pHitboxsets[i].hitboxindex = static_cast<uint32_t>(pData - (char*)&pHitboxsets[i]);
		for (int j = 0; j < pHitboxsets[i].numhitboxes; j++) {
			auto& hitbox = rig.hitboxsets[i].hitboxes[j];
			stringTables.Add((char*)&pHitboxes[j], &pHitboxes[j].szhitboxnameindex, hitbox.name);
			stringTables.Add((char*)&pHitboxes[j], &pHitboxes[j].hitdataGroupOffset, hitbox.hitdataGroupOffset);
			pHitboxes[j].bone = hitbox.bone;
			pHitboxes[j].group = hitbox.group;
			pHitboxes[j].bbmin = hitbox.bbmin;
			pHitboxes[j].bbmax = hitbox.bbmax;
			pHitboxes[j].critShotOverride = hitbox.critShotOverride;
			pData += sizeof(r5::v8::mstudiobbox_t);
		}
	}

	//bone by name
	pRigHdr->bonetablebynameindex = static_cast<uint32_t>(pData - pBase);
	char* pBonebynames = reinterpret_cast<char*>(pData);
	memcpy_s(pBonebynames, 256, rig.bonebyname.data(), pRigHdr->numbones);
	pData += sizeof(char) * pRigHdr->numbones;
	ALIGN4(pData);


	pRigHdr->localattachmentindex = static_cast<uint32_t>(pData - pBase);

	//node name
	pRigHdr->numlocalnodes = static_cast<uint32_t>(rig.nodes.size());
	pRigHdr->localnodenameindex = static_cast<uint32_t>(pData - pBase);
	for (int i = 0; i < pRigHdr->numlocalnodes; i++) {
		int* pNodenames = reinterpret_cast<int*>(pData);
		stringTables.Add((char*)pRigHdr, &pNodenames[i], rig.nodes[i].name);
	}
	pData += sizeof(int) * pRigHdr->numlocalnodes;

	//node data index (allocate)
	pRigHdr->nodeDataOffsetsOffset = static_cast<uint32_t>(pData - pBase);
	int* pNodeDataIndex = reinterpret_cast<int*>(pData);
	pData += sizeof(int) * pRigHdr->numlocalnodes;

	//node data
	for (int i = 0; i < pRigHdr->numlocalnodes; i++) {
		pNodeDataIndex[i] = static_cast<uint32_t>(pData - pBase);
		int transitionsCount = static_cast<uint32_t>(rig.nodes[i].nodedatas.size());
		int* pNodes = reinterpret_cast<int*>(pData);
		*pNodes = transitionsCount;
		pData += sizeof(int);

		for (int j = 0; j < transitionsCount; j++) {
			auto& nodedata = rig.nodes[i].nodedatas[j];
			auto* pNodeData = reinterpret_cast<r5::v8::nodedata_t*>(pData);

			int df5 = 0;
			for (int k = 0; k < nodedata.seq; k++)
				if (k < rig.rseqpaths.size() && rig.rseqpaths[k] == "df5")
					df5++;

			pNodeData[j].tonode = nodedata.tonode;
			pNodeData[j].seq = (nodedata.seq - df5);
		}
		pData += sizeof(r5::v8::nodedata_t) * transitionsCount;
	}

	//pose param
	pRigHdr->numlocalposeparameters = static_cast<uint32_t>(rig.poseparams.size());
	pRigHdr->localposeparamindex = static_cast<uint32_t>(pData - pBase);
	auto* pPoseparams = reinterpret_cast<r5::v8::mstudioposeparamdesc_t*>(pData);
	for (int i = 0; i < pRigHdr->numlocalposeparameters; i++) {
		stringTables.Add((char*)&pPoseparams[i], &pPoseparams[i].sznameindex, rig.poseparams[i].name);
		pPoseparams[i].start = rig.poseparams[i].start;
		pPoseparams[i].end = rig.poseparams[i].end;
		pPoseparams[i].flags = rig.poseparams[i].flags;
		pPoseparams[i].loop = rig.poseparams[i].loop;
	}
	pData += sizeof(r5::v8::mstudioposeparamdesc_t) * pRigHdr->numlocalposeparameters;

	//ik chains
	pRigHdr->numikchains = static_cast<uint32_t>(rig.ikchains.size());
	pRigHdr->ikchainindex = static_cast<uint32_t>(pData - pBase);
	auto* pIkchains = reinterpret_cast<r5::v8::mstudioikchain_t*>(pData);
	for (int i = 0; i < pRigHdr->numikchains; i++) {
		stringTables.Add((char*)&pIkchains[i], &pIkchains[i].sznameindex, rig.ikchains[i].name);
		pIkchains[i].linktype = rig.ikchains[i].linktype;
		pIkchains[i].unk = rig.ikchains[i].unk;
		pIkchains[i].numlinks = static_cast<uint32_t>(rig.ikchains[i].iklinks.size());
	}
	pData += sizeof(r5::v8::mstudioikchain_t) * pRigHdr->numikchains;

	//ik links
	for (int i = 0; i < pRigHdr->numikchains; i++) {
		pIkchains[i].linkindex = static_cast<uint32_t>(pData - (char*)&pIkchains[i]);
		auto* pIklinks = reinterpret_cast<r5::v8::mstudioiklink_t*>(pData);
		for (int j = 0; j < rig.ikchains[i].iklinks.size(); j++) {
			auto& iklink = rig.ikchains[i].iklinks[j];
			pIklinks[j].bone = iklink.bone;
			pIklinks[j].kneeDir = iklink.kneeDir;
		}
		pData += sizeof(r5::v8::mstudioiklink_t) * pIkchains->numlinks;
	}

	//write all data
	pData = stringTables.Write(pData);
	ALIGN4(pData);
	pRigHdr->length = static_cast<uint32_t>(pData - pBase);

	std::filesystem::path temp_model_dir = rig.name;
	std::filesystem::create_directories(output_dir + "\\" + temp_model_dir.parent_path().string());
	std::ofstream outRrig(output_dir + "\\" + rig.name, std::ios::out | std::ios::binary);
	outRrig.write(pBase, pData - pBase);
	std::vector<char>().swap(buffer);
	stringTables.Init();
}


void WriteRRIG_v17(std::string output_dir, const temp::rig_t& rig) {
	std::vector<char> buffer(8 * 1024 * 1024, 0);
	char* pBase = buffer.data();
	char* pData = pBase;
	temp::StringTable<uint16_t> stringTables{};
	stringTables.Init();

	auto* pRigHdr = reinterpret_cast<r5::v17::studiohdr_t*>(pData);

	pRigHdr->flags = rig.hdr.flags;
	pRigHdr->checksum = 0;
	strncpy_s(pRigHdr->name, 33, rig.name.c_str() + std::max<int>(0, (int)rig.name.size() - 37), _TRUNCATE);
	pRigHdr->mass = rig.hdr.mass;
	pRigHdr->contents = rig.hdr.contents;
	pRigHdr->illumposition = rig.hdr.illumposition;
	pRigHdr->hull_min = rig.hdr.hull_min;
	pRigHdr->hull_max = rig.hdr.hull_max;
	pRigHdr->view_bbmin = rig.hdr.view_bbmin;
	pRigHdr->view_bbmax = rig.hdr.view_bbmax;
	pRigHdr->boneCount = static_cast<uint16_t>(rig.hdr.numbones);
	pRigHdr->activitylistversion = static_cast<char>(rig.hdr.activitylistversion);
	pRigHdr->fadeDistance = rig.hdr.defaultFadeDist;
	pRigHdr->gathersize = rig.hdr.gathersize;
	pRigHdr->surfacepropLookup = 0;
	pRigHdr->illumpositionattachmentindex = 0;
	pRigHdr->numlocalseq = 0;
	pRigHdr->localseqindex = 0;
	pRigHdr->numlocalattachments = 0;
	pRigHdr->numtextures = 0;
	pRigHdr->numskinref = 0;
	pRigHdr->numskinfamilies = 0;
	pRigHdr->numbodyparts = 0;
	pRigHdr->uiPanelCount = 0;
	pRigHdr->numsrcbonetransform = 0;
	pRigHdr->procBoneCount = 0;
	pRigHdr->unk_E0 = 0;
	pData += sizeof(r5::v17::studiohdr_t);

	stringTables.Add(pRigHdr, &pRigHdr->sznameindex, rig.name);
	stringTables.Add(pRigHdr, &pRigHdr->surfacepropindex, rig.hdr.surfaceprop);

	// BoneHdrs
	pData = EmitShortOffset(pData, pBase, pRigHdr->boneHdrOffset);
	auto* pBoneHdrs = reinterpret_cast<r5::v16::mstudiobonehdr_t*>(pData);
	for (int i = 0; i < pRigHdr->boneCount; i++) {
		auto& bone = rig.bones[i];
		stringTables.Add(&pBoneHdrs[i], &pBoneHdrs[i].sznameindex, bone.name);
		pBoneHdrs[i].contents = bone.contents;
		pBoneHdrs[i].surfacepropLookup = static_cast<uint8_t>(bone.surfacepropLookup);
		pBoneHdrs[i].physicsbone = static_cast<uint16_t>(bone.physicsbone);
		pBoneHdrs[i].unk_4 = 0;
		pBoneHdrs[i].surfacepropidx = 0;
		stringTables.Add(&pBoneHdrs[i], &pBoneHdrs[i].surfacepropidx, bone.surfaceprop);
	}
	pData += pRigHdr->boneCount * sizeof(r5::v16::mstudiobonehdr_t);

	// Hitboxsets
	pRigHdr->numhitboxsets = static_cast<uint8_t>(rig.hitboxsets.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->hitboxsetindex);
	auto* pHitboxsets = reinterpret_cast<r5::v16::mstudiohitboxset_t*>(pData);
	for (int i = 0; i < pRigHdr->numhitboxsets; i++) {
		stringTables.Add(&pHitboxsets[i], &pHitboxsets[i].sznameindex, rig.hitboxsets[i].name);
		pHitboxsets[i].numhitboxes = static_cast<uint16_t>(rig.hitboxsets[i].hitboxes.size());
		pData += sizeof(r5::v16::mstudiohitboxset_t);
	}

	for (int i = 0; i < pRigHdr->numhitboxsets; i++) {
		pData = EmitShortOffset(pData, &pHitboxsets[i], pHitboxsets[i].hitboxindex);
		auto* pHitboxes = reinterpret_cast<r5::v16::mstudiobbox_t*>(pData);
		for (int j = 0; j < pHitboxsets[i].numhitboxes; j++) {
			auto& hitbox = rig.hitboxsets[i].hitboxes[j];
			stringTables.Add(&pHitboxes[j], &pHitboxes[j].szhitboxnameindex, hitbox.name);
			stringTables.Add(&pHitboxes[j], &pHitboxes[j].hitdataGroupOffset, hitbox.hitdataGroupOffset);
			pHitboxes[j].bone = static_cast<int16_t>(hitbox.bone);
			pHitboxes[j].group = static_cast<int16_t>(hitbox.group);
			pHitboxes[j].bbmin = hitbox.bbmin;
			pHitboxes[j].bbmax = hitbox.bbmax;
			pData += sizeof(r5::v16::mstudiobbox_t);
		}
	}

	// Bonebynames
	pData = EmitShortOffset(pData, pBase, pRigHdr->bonetablebynameindex);
	char* pBonebynames = reinterpret_cast<char*>(pData);
	memcpy_s(pBonebynames, 256, rig.bonebyname.data(), pRigHdr->boneCount);
	pData += sizeof(char) * pRigHdr->boneCount;
	ALIGN4(pData);

	// Attachments
	pData = EmitShortOffset(pData, pBase, pRigHdr->localattachmentindex);

	// Nodenames
	pRigHdr->numlocalnodes = static_cast<uint16_t>(rig.nodes.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->localnodenameindex);
	auto* pNodenames = reinterpret_cast<uint16_t*>(pData);
	for (int i = 0; i < pRigHdr->numlocalnodes; i++) {
		stringTables.Add(pNodenames, &pNodenames[i], rig.nodes[i].name);
	}
	pData += sizeof(uint16_t) * pRigHdr->numlocalnodes;

	// Nodes
	pData = EmitShortOffset(pData, pBase, pRigHdr->localNodeDataOffset);
	auto* pNodeDataIndex = reinterpret_cast<uint16_t*>(pData);
	pData += sizeof(uint16_t) * pRigHdr->numlocalnodes;

	for (int i = 0; i < pRigHdr->numlocalnodes; i++) {
		pData = EmitShortOffset(pData, pNodeDataIndex, pNodeDataIndex[i]);
		uint16_t transitionsCount = static_cast<uint16_t>(rig.nodes[i].nodedatas.size());
		auto* pNodeCount = reinterpret_cast<uint16_t*>(pData);
		*pNodeCount = transitionsCount;
		pData += sizeof(uint16_t);

		for (int j = 0; j < transitionsCount; j++) {
			auto& nodedata = rig.nodes[i].nodedatas[j];
			auto* pNodeData = reinterpret_cast<r5::v8::nodedata_t*>(pData);

			int df5 = 0;
			for (int k = 0; k < nodedata.seq; k++)
				if (k < rig.rseqpaths.size() && rig.rseqpaths[k] == "df5")
					df5++;

			pNodeData[j].tonode = nodedata.tonode;
			pNodeData[j].seq = (nodedata.seq - df5);
		}
		pData += sizeof(r5::v8::nodedata_t) * transitionsCount;
	}

	// Pose parameters
	pRigHdr->numlocalposeparameters = static_cast<uint16_t>(rig.poseparams.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->localposeparamindex);
	auto* pPoseparams = reinterpret_cast<r5::v16::mstudioposeparamdesc_t*>(pData);
	for (int i = 0; i < pRigHdr->numlocalposeparameters; i++) {
		stringTables.Add(&pPoseparams[i], &pPoseparams[i].sznameindex, rig.poseparams[i].name);
		pPoseparams[i].start = rig.poseparams[i].start;
		pPoseparams[i].end = rig.poseparams[i].end;
		pPoseparams[i].flags = static_cast<uint16_t>(rig.poseparams[i].flags);
		pPoseparams[i].loop = rig.poseparams[i].loop;
	}
	pData += sizeof(r5::v16::mstudioposeparamdesc_t) * pRigHdr->numlocalposeparameters;

	// IK chains
	pRigHdr->numikchains = static_cast<uint16_t>(rig.ikchains.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->ikchainindex);
	auto* pIkchains = reinterpret_cast<r5::v16::mstudioikchain_t*>(pData);
	for (int i = 0; i < pRigHdr->numikchains; i++) {
		stringTables.Add(&pIkchains[i], &pIkchains[i].sznameindex, rig.ikchains[i].name);
		pIkchains[i].linktype = static_cast<uint16_t>(rig.ikchains[i].linktype);
		pIkchains[i].unk = rig.ikchains[i].unk;
		pIkchains[i].numlinks = static_cast<uint16_t>(rig.ikchains[i].iklinks.size());
	}
	pData += sizeof(r5::v16::mstudioikchain_t) * pRigHdr->numikchains;

	// IK links
	for (int i = 0; i < pRigHdr->numikchains; i++) {
		pData = EmitShortOffset(pData, &pIkchains[i], pIkchains[i].linkindex);
		auto* pIklinks = reinterpret_cast<r5::v8::mstudioiklink_t*>(pData);
		for (int j = 0; j < pIkchains[i].numlinks; j++) {
			auto& iklink = rig.ikchains[i].iklinks[j];
			pIklinks[j].bone = iklink.bone;
			pIklinks[j].kneeDir = iklink.kneeDir;
		}
		pData += sizeof(r5::v8::mstudioiklink_t) * pIkchains[i].numlinks;
	}

	pData = stringTables.Write(pData);

	ALIGN64(pData);
	pData = EmitShortOffset(pData, pBase, pRigHdr->boneDataOffset);
	auto* pBoneDatas = reinterpret_cast<r5::v16::mstudiobonedata_t*>(pData);
	for (int i = 0; i < pRigHdr->boneCount; i++) {
		auto& bone = rig.bones[i];
		pBoneDatas[i].poseToBone = bone.poseToBone;
		pBoneDatas[i].qAlignment = bone.qAlignment;
		pBoneDatas[i].pos = bone.pos;
		pBoneDatas[i].quat = bone.q;
		pBoneDatas[i].rot = bone.rot;
		pBoneDatas[i].scale = bone.scl;
		pBoneDatas[i].parent = static_cast<int16_t>(bone.parent);
		pBoneDatas[i].unk_76 = 0;
		pBoneDatas[i].flags = bone.flags;
		pBoneDatas[i].collisionIndex = 0;
		pBoneDatas[i].proctype = static_cast<uint8_t>(bone.proctype);
		pBoneDatas[i].procindex = static_cast<uint16_t>(bone.procindex);
	}
	pData += pRigHdr->boneCount * sizeof(r5::v16::mstudiobonedata_t);

	// S21 takes the default pose of every bone a sequence does not animate from these arrays;
	// without them the fallback leaves those bones at the parent's origin.
	ALIGN16(pData);
	pData = EmitShortOffset(pData, pBase, pRigHdr->linearboneindex);
	auto* pLinear = reinterpret_cast<r5::v19::mstudiolinearbone_t*>(pData);
	pLinear->numbones = pRigHdr->boneCount;
	pData += sizeof(r5::v19::mstudiolinearbone_t);
	const int nLinear = pRigHdr->boneCount;

	ALIGN16(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->flagsindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<uint32_t*>(pData)[i] = static_cast<uint32_t>(rig.bones[i].flags);
	pData += sizeof(uint32_t) * nLinear;

	pData = EmitShortOffset(pData, pLinear, pLinear->parentindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<int16_t*>(pData)[i] = static_cast<int16_t>(rig.bones[i].parent);
	pData += sizeof(int16_t) * nLinear;

	ALIGN16(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->posindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Vector3*>(pData)[i] = rig.bones[i].pos;
	pData += sizeof(Vector3) * nLinear;

	ALIGN16(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->quatindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Quaternion*>(pData)[i] = rig.bones[i].q;
	pData += sizeof(Quaternion) * nLinear;

	pData = EmitShortOffset(pData, pLinear, pLinear->rotindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Vector3*>(pData)[i] = rig.bones[i].rot;
	pData += sizeof(Vector3) * nLinear;

	ALIGN16(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->posetoboneindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Matrix3x4_t*>(pData)[i] = rig.bones[i].poseToBone;
	pData += sizeof(Matrix3x4_t) * nLinear;

	ALIGN16(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->qalignmentindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Quaternion*>(pData)[i] = rig.bones[i].qAlignment;
	pData += sizeof(Quaternion) * nLinear;

	pData = EmitShortOffset(pData, pLinear, pLinear->scaleindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Vector3*>(pData)[i] = rig.bones[i].scl;
	pData += sizeof(Vector3) * nLinear;

	ALIGN4(pData);

	std::filesystem::path temp_model_dir = rig.name;
	std::filesystem::create_directories(output_dir + "\\" + temp_model_dir.parent_path().string());
	std::ofstream outRrig(output_dir + "\\" + rig.name, std::ios::out | std::ios::binary);
	outRrig.write(pBase, pData - pBase);
	std::vector<char>().swap(buffer);
	stringTables.Init();
}

void WriteRRIG_v30(std::string output_dir, const temp::rig_t& rig) {
	std::vector<char> buffer(8 * 1024 * 1024, 0);
	char* pBase = buffer.data();
	char* pData = pBase;
	temp::StringTable<uint16_t> stringTables{};
	stringTables.Init();

	auto* pRigHdr = reinterpret_cast<r5::v30::studiohdr_t*>(pData);

	pRigHdr->flags = rig.hdr.flags;
	pRigHdr->checksum = 0;
	strncpy_s(pRigHdr->name, 33, rig.name.c_str() + std::max<int>(0, (int)rig.name.size() - 37), _TRUNCATE);
	pRigHdr->mass = rig.hdr.mass;
	pRigHdr->contents = rig.hdr.contents;
	pRigHdr->illumposition = rig.hdr.illumposition;
	pRigHdr->hull_min = rig.hdr.hull_min;
	pRigHdr->hull_max = rig.hdr.hull_max;
	pRigHdr->view_bbmin = rig.hdr.view_bbmin;
	pRigHdr->view_bbmax = rig.hdr.view_bbmax;
	pRigHdr->boneCount = static_cast<uint16_t>(rig.hdr.numbones);
	pRigHdr->activitylistversion = static_cast<char>(rig.hdr.activitylistversion);
	pRigHdr->fadeDistance = rig.hdr.defaultFadeDist;
	pRigHdr->gathersize = rig.hdr.gathersize;
	pRigHdr->surfacepropLookup = 0;
	pRigHdr->illumpositionattachmentindex = 0;
	pRigHdr->numlocalseq = 0;
	pRigHdr->localseqindex = 0;
	pRigHdr->numlocalattachments = 0;
	pRigHdr->numtextures = 0;
	pRigHdr->numskinref = 0;
	pRigHdr->numskinfamilies = 0;
	pRigHdr->numbodyparts = 0;
	pRigHdr->uiPanelCount = 0;
	pRigHdr->numsrcbonetransform = 0;
	pRigHdr->unk_E0 = 0;
	pData += sizeof(r5::v30::studiohdr_t);

	stringTables.Add(pRigHdr, &pRigHdr->sznameindex, rig.name);
	stringTables.Add(pRigHdr, &pRigHdr->surfacepropindex, rig.hdr.surfaceprop);

	// BoneHdrs
	pData = EmitShortOffset(pData, pBase, pRigHdr->boneHdrOffset);
	auto* pBoneHdrs = reinterpret_cast<r5::v16::mstudiobonehdr_t*>(pData);
	for (int i = 0; i < pRigHdr->boneCount; i++) {
		auto& bone = rig.bones[i];
		stringTables.Add(&pBoneHdrs[i], &pBoneHdrs[i].sznameindex, bone.name);
		pBoneHdrs[i].contents = bone.contents;
		pBoneHdrs[i].surfacepropLookup = static_cast<uint8_t>(bone.surfacepropLookup);
		pBoneHdrs[i].physicsbone = static_cast<uint16_t>(bone.physicsbone);
		pBoneHdrs[i].unk_4 = 0;
		pBoneHdrs[i].surfacepropidx = 0;
		stringTables.Add(&pBoneHdrs[i], &pBoneHdrs[i].surfacepropidx, bone.surfaceprop);
	}
	pData += pRigHdr->boneCount * sizeof(r5::v16::mstudiobonehdr_t);

	// Hitboxsets
	pRigHdr->numhitboxsets = static_cast<uint8_t>(rig.hitboxsets.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->hitboxsetindex);
	auto* pHitboxsets = reinterpret_cast<r5::v16::mstudiohitboxset_t*>(pData);
	for (int i = 0; i < pRigHdr->numhitboxsets; i++) {
		stringTables.Add(&pHitboxsets[i], &pHitboxsets[i].sznameindex, rig.hitboxsets[i].name);
		pHitboxsets[i].numhitboxes = static_cast<uint16_t>(rig.hitboxsets[i].hitboxes.size());
		pData += sizeof(r5::v16::mstudiohitboxset_t);
	}

	for (int i = 0; i < pRigHdr->numhitboxsets; i++) {
		pData = EmitShortOffset(pData, &pHitboxsets[i], pHitboxsets[i].hitboxindex);
		auto* pHitboxes = reinterpret_cast<r5::v16::mstudiobbox_t*>(pData);
		for (int j = 0; j < pHitboxsets[i].numhitboxes; j++) {
			auto& hitbox = rig.hitboxsets[i].hitboxes[j];
			stringTables.Add(&pHitboxes[j], &pHitboxes[j].szhitboxnameindex, hitbox.name);
			stringTables.Add(&pHitboxes[j], &pHitboxes[j].hitdataGroupOffset, hitbox.hitdataGroupOffset);
			pHitboxes[j].bone = static_cast<int16_t>(hitbox.bone);
			pHitboxes[j].group = static_cast<int16_t>(hitbox.group);
			pHitboxes[j].bbmin = hitbox.bbmin;
			pHitboxes[j].bbmax = hitbox.bbmax;
			pData += sizeof(r5::v16::mstudiobbox_t);
		}
	}

	// Bonebynames: S30 stores the sorted bone lookup as u16 per bone (v19 used u8).
	pData = EmitShortOffset(pData, pBase, pRigHdr->bonetablebynameindex);
	auto* pBonebynames = reinterpret_cast<uint16_t*>(pData);
	for (int i = 0; i < pRigHdr->boneCount; i++)
		pBonebynames[i] = rig.bonebyname[i];
	pData += sizeof(uint16_t) * pRigHdr->boneCount;
	ALIGN4(pData);

	// Attachments
	pData = EmitShortOffset(pData, pBase, pRigHdr->localattachmentindex);

	// Nodenames
	pRigHdr->numlocalnodes = static_cast<uint16_t>(rig.nodes.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->localnodenameindex);
	auto* pNodenames = reinterpret_cast<uint16_t*>(pData);
	for (int i = 0; i < pRigHdr->numlocalnodes; i++) {
		stringTables.Add(pNodenames, &pNodenames[i], rig.nodes[i].name);
	}
	pData += sizeof(uint16_t) * pRigHdr->numlocalnodes;

	// Nodes
	pData = EmitShortOffset(pData, pBase, pRigHdr->localNodeDataOffset);
	auto* pNodeDataIndex = reinterpret_cast<uint16_t*>(pData);
	pData += sizeof(uint16_t) * pRigHdr->numlocalnodes;

	for (int i = 0; i < pRigHdr->numlocalnodes; i++) {
		pData = EmitShortOffset(pData, pNodeDataIndex, pNodeDataIndex[i]);
		uint16_t transitionsCount = static_cast<uint16_t>(rig.nodes[i].nodedatas.size());
		auto* pNodeCount = reinterpret_cast<uint16_t*>(pData);
		*pNodeCount = transitionsCount;
		pData += sizeof(uint16_t);

		for (int j = 0; j < transitionsCount; j++) {
			auto& nodedata = rig.nodes[i].nodedatas[j];
			auto* pNodeData = reinterpret_cast<r5::v8::nodedata_t*>(pData);

			int df5 = 0;
			for (int k = 0; k < nodedata.seq; k++)
				if (k < rig.rseqpaths.size() && rig.rseqpaths[k] == "df5")
					df5++;

			pNodeData[j].tonode = nodedata.tonode;
			pNodeData[j].seq = (nodedata.seq - df5);
		}
		pData += sizeof(r5::v8::nodedata_t) * transitionsCount;
	}

	// Pose parameters
	pRigHdr->numlocalposeparameters = static_cast<uint16_t>(rig.poseparams.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->localposeparamindex);
	auto* pPoseparams = reinterpret_cast<r5::v16::mstudioposeparamdesc_t*>(pData);
	for (int i = 0; i < pRigHdr->numlocalposeparameters; i++) {
		stringTables.Add(&pPoseparams[i], &pPoseparams[i].sznameindex, rig.poseparams[i].name);
		pPoseparams[i].start = rig.poseparams[i].start;
		pPoseparams[i].end = rig.poseparams[i].end;
		pPoseparams[i].flags = static_cast<uint16_t>(rig.poseparams[i].flags);
		pPoseparams[i].loop = rig.poseparams[i].loop;
	}
	pData += sizeof(r5::v16::mstudioposeparamdesc_t) * pRigHdr->numlocalposeparameters;

	// IK chains
	pRigHdr->numikchains = static_cast<uint16_t>(rig.ikchains.size());
	pData = EmitShortOffset(pData, pBase, pRigHdr->ikchainindex);
	auto* pIkchains = reinterpret_cast<r5::v16::mstudioikchain_t*>(pData);
	for (int i = 0; i < pRigHdr->numikchains; i++) {
		stringTables.Add(&pIkchains[i], &pIkchains[i].sznameindex, rig.ikchains[i].name);
		pIkchains[i].linktype = static_cast<uint16_t>(rig.ikchains[i].linktype);
		pIkchains[i].unk = rig.ikchains[i].unk;
		pIkchains[i].numlinks = static_cast<uint16_t>(rig.ikchains[i].iklinks.size());
	}
	pData += sizeof(r5::v16::mstudioikchain_t) * pRigHdr->numikchains;

	// IK links
	for (int i = 0; i < pRigHdr->numikchains; i++) {
		pData = EmitShortOffset(pData, &pIkchains[i], pIkchains[i].linkindex);
		auto* pIklinks = reinterpret_cast<r5::v8::mstudioiklink_t*>(pData);
		for (int j = 0; j < pIkchains[i].numlinks; j++) {
			auto& iklink = rig.ikchains[i].iklinks[j];
			pIklinks[j].bone = iklink.bone;
			pIklinks[j].kneeDir = iklink.kneeDir;
		}
		pData += sizeof(r5::v8::mstudioiklink_t) * pIkchains[i].numlinks;
	}

	pData = stringTables.Write(pData);

	ALIGN64(pData);
	pData = EmitShortOffset(pData, pBase, pRigHdr->boneDataOffset);
	auto* pBoneDatas = reinterpret_cast<r5::v19::mstudiobonedata_t*>(pData);
	for (int i = 0; i < pRigHdr->boneCount; i++) {
		auto& bone = rig.bones[i];
		pBoneDatas[i].parent = static_cast<int16_t>(bone.parent);
		pBoneDatas[i].unk_76 = 0;
		pBoneDatas[i].flags = bone.flags;
		pBoneDatas[i].collisionIndex = 0;
		pBoneDatas[i].proctype = static_cast<uint8_t>(bone.proctype);
		pBoneDatas[i].procindex = static_cast<uint16_t>(bone.procindex);
	}
	pData += pRigHdr->boneCount * sizeof(r5::v19::mstudiobonedata_t);

	// S21 takes the default pose of every bone a sequence does not animate from these arrays;
	// without them the fallback leaves those bones at the parent's origin.
	ALIGN16(pData);
	pData = EmitShortOffset(pData, pBase, pRigHdr->linearboneindex);
	auto* pLinear = reinterpret_cast<r5::v19::mstudiolinearbone_t*>(pData);
	pLinear->numbones = pRigHdr->boneCount;
	pData += sizeof(r5::v19::mstudiolinearbone_t);
	pData = reinterpret_cast<char*>(pLinear) + 20;
	const int nLinear = pRigHdr->boneCount;

	pData = EmitShortOffset(pData, pLinear, pLinear->flagsindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<uint32_t*>(pData)[i] = static_cast<uint32_t>(rig.bones[i].flags);
	pData += sizeof(uint32_t) * nLinear;

	ALIGN4(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->parentindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<int16_t*>(pData)[i] = static_cast<int16_t>(rig.bones[i].parent);
	pData += sizeof(int16_t) * nLinear;

	ALIGN4(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->posindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Vector3*>(pData)[i] = rig.bones[i].pos;
	pData += sizeof(Vector3) * nLinear;

	ALIGN4(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->quatindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Quaternion*>(pData)[i] = rig.bones[i].q;
	pData += sizeof(Quaternion) * nLinear;

	ALIGN4(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->qalignmentindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Quaternion*>(pData)[i] = rig.bones[i].qAlignment;
	pData += sizeof(Quaternion) * nLinear;

	ALIGN4(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->scaleindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Vector3*>(pData)[i] = rig.bones[i].scl;
	pData += sizeof(Vector3) * nLinear;

	ALIGN4(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->rotindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Vector3*>(pData)[i] = rig.bones[i].rot;
	pData += sizeof(Vector3) * nLinear;

	ALIGN4(pData);
	pData = EmitShortOffset(pData, pLinear, pLinear->posetoboneindex);
	for (int i = 0; i < nLinear; i++) reinterpret_cast<Matrix3x4_t*>(pData)[i] = rig.bones[i].poseToBone;
	pData += sizeof(Matrix3x4_t) * nLinear;

	ALIGN4(pData);

	std::filesystem::path temp_model_dir = rig.name;
	std::filesystem::create_directories(output_dir + "\\" + temp_model_dir.parent_path().string());
	std::ofstream outRrig(output_dir + "\\" + rig.name, std::ios::out | std::ios::binary);
	outRrig.write(pBase, pData - pBase);
	std::vector<char>().swap(buffer);
	stringTables.Init();
}

void SetFlagForDescendants(temp::rig_t& rig, int parentIdx, int flag) {
	for (int i = 0; i < rig.hdr.numbones; ++i) {
		if (rig.bones[i].parent == parentIdx) {
			rig.bones[i].flags |= flag;
			SetFlagForDescendants(rig, i, flag);
		}
	}
}
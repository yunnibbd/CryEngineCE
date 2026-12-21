// Native character construction for importers and runtime authoring tools.
#include "stdafx.h"
#include <CryAnimation/IRuntimeCharacter.h>
#include <CryAnimation/IVertexAnimation.h>
#include <CryMath/QTangent.h>
#include "CharacterManager.h"
#include "CharacterInstance.h"
#include "AttachmentSkin.h"
#include "ModelSkin.h"
#include "ModelAnimationSet.h"

namespace CryAnimation
{
namespace
{
bool ValidTransform(const QuatT& value)
{
	return value.t.IsValid() && value.q.IsValid() && value.q.IsUnit(0.002f);
}

// Breadth-first ordering gives the native skeleton its contiguous child ranges.
bool JointOrder(const SRuntimeJoint* joints, uint32 count, std::vector<uint32>& order)
{
	if (!joints || !count || count >= MAX_JOINT_AMOUNT - 1)
		return false;
	std::vector<std::vector<uint32>> children(count);
	std::set<uint32> names;
	for (uint32 i = 0; i < count; ++i)
	{
		const auto& j = joints[i];
		if (!j.name || !*j.name || !ValidTransform(j.bindAbsolute) ||
		    !NumberValid(j.ikWeight) || j.ikWeight<0.f || j.ikWeight>1.f ||
		    j.parent < -1 || j.parent >= int32(count) || j.parent == int32(i) ||
		    !names.insert(CCrc32::ComputeLowercase(j.name)).second)
			return false;
		if (j.parent < 0)
			order.push_back(i);
		else
			children[j.parent].push_back(i);
	}
	for (size_t i = 0; i < order.size(); ++i)
	{
		const auto& next = children[order[i]];
		order.insert(order.end(), next.begin(), next.end());
	}
	return order.size() == count;
}

bool MakeMesh(const SRuntimeSkin& source, const std::vector<uint32>& remap,
              CMesh& mesh, CSkinningInfo& info)
{
	if (!source.name || !*source.name || !source.vertices || !source.indices ||
	    !source.vertexCount || source.vertexCount > 65535 || !source.indexCount ||
	    source.indexCount % 3 || source.indexCount > 6u * 65535 ||
	    source.morphCount > 4096 || (source.morphCount && !source.morphs))
		return false;

	const uint32 count = source.vertexCount;
	mesh.SetVertexCount(count);
	mesh.SetTexCoordsAndTangentsCount(count);
	mesh.SetIndexCount(source.indexCount);
	mesh.ReallocStream(CMesh::BONEMAPPING, count);
	mesh.ReallocStream(CMesh::EXTRABONEMAPPING, count);
	mesh.ReallocStream(CMesh::QTANGENTS, count);
	std::vector<Vec3> tangent(count, Vec3(ZERO)), bitangent(count, Vec3(ZERO));
	for (uint32 i = 0; i < count; ++i)
	{
		const auto& v = source.vertices[i];
		if (!v.position.IsValid() || !v.normal.IsValid() || !v.uv.IsValid())
			return false;
		mesh.m_pPositions[i] = v.position;
		mesh.m_pNorms[i] = SMeshNormal(v.normal.GetNormalizedSafe(Vec3(0, 0, 1)));
		mesh.m_pTexCoord[i] = SMeshTexCoord(v.uv.x, v.uv.y);
		mesh.m_bbox.Add(v.position);

		float total = 0.f;
		for (uint32 k = 0; k < 8; ++k)
		{
			if (!NumberValid(v.weights[k]) || v.weights[k] < 0.f || v.joints[k] >= remap.size())
				return false;
			total += v.weights[k];
		}
		if (!(total > 1.e-8f) || !NumberValid(total))
			return false;
		// Quantize all eight influences together. Preserve the exact unit sum.
		int remaining = 255;
		float fractional[8];
		uint8 packed[8];
		for (uint32 k = 0; k < 8; ++k)
		{
			const float value = 255.f * v.weights[k] / total;
			packed[k] = uint8(floorf(value));
			fractional[k] = value - packed[k];
			remaining -= packed[k];
		}
		while (remaining-- > 0)
		{
			const auto k = std::max_element(fractional, fractional + 8) - fractional;
			++packed[k];
			fractional[k] = -1.f;
		}
		for (uint32 k = 0; k < 8; ++k)
		{
			auto& map = k < 4 ? mesh.m_pBoneMapping[i] : mesh.m_pExtraBoneMapping[i];
			map.boneIds[k % 4] = uint16(remap[v.joints[k]]);
			map.weights[k % 4] = packed[k];
		}
	}
	for (uint32 i = 0; i < source.indexCount; i += 3)
	{
		const uint32 a = source.indices[i], b = source.indices[i + 1], c = source.indices[i + 2];
		if (a >= count || b >= count || c >= count)
			return false;
		mesh.m_pIndices[i] = vtx_idx(a);
		mesh.m_pIndices[i + 1] = vtx_idx(b);
		mesh.m_pIndices[i + 2] = vtx_idx(c);
		const Vec3 e1 = source.vertices[b].position - source.vertices[a].position;
		const Vec3 e2 = source.vertices[c].position - source.vertices[a].position;
		const Vec2 uv1 = source.vertices[b].uv - source.vertices[a].uv;
		const Vec2 uv2 = source.vertices[c].uv - source.vertices[a].uv;
		const float determinant = uv1.x * uv2.y - uv1.y * uv2.x;
		if (fabsf(determinant) > 1.e-12f)
		{
			const Vec3 t = (e1 * uv2.y - e2 * uv1.y) / determinant;
			const Vec3 v = (e2 * uv1.x - e1 * uv2.x) / determinant;
			for (uint32 j : { a, b, c })
			{
				tangent[j] += t;
				bitangent[j] += v;
			}
		}
	}
	for (uint32 i = 0; i < count; ++i)
	{
		const Vec3 n = mesh.m_pNorms[i].GetN();
		const Vec3 t = (tangent[i] - n * n.Dot(tangent[i])).GetNormalizedSafe(n.GetOrthogonal().GetNormalized());
		const Vec3 b = n.Cross(t) * (n.Cross(t).Dot(bitangent[i]) < 0.f ? -1.f : 1.f);
		mesh.m_pTangents[i] = SMeshTangents(t, b, n);
	}
	MeshTangentsFrameToQTangents(mesh.m_pTangents, sizeof(SMeshTangents), count,
	                            mesh.m_pQTangents, sizeof(SMeshQTangents));
	mesh.m_subsets.resize(1);
	auto& subset = mesh.m_subsets[0];
	subset.nFirstIndexId = subset.nFirstVertId = subset.nMatID = 0;
	subset.nNumIndices = source.indexCount;
	subset.nNumVerts = count;
	subset.vCenter = mesh.m_bbox.GetCenter();
	subset.fRadius = mesh.m_bbox.GetRadius();

	std::set<uint32> morphNames;
	for (uint32 i = 0; i < source.morphCount; ++i)
	{
		const auto& from = source.morphs[i];
		if (!from.name || !*from.name || !morphNames.insert(CCrc32::ComputeLowercase(from.name)).second ||
		    from.count > count || (from.count && !from.deltas))
			return false;
		if (!from.count)
			continue;
		auto target = std::make_unique<MorphTargets>();
		target->MeshID = 0;
		target->m_strName = from.name;
		std::vector<bool> seen(count);
		for (uint32 j = 0; j < from.count; ++j)
		{
			const auto& delta = from.deltas[j];
			if (delta.vertex >= count || seen[delta.vertex] || !delta.displacement.IsValid())
				return false;
			seen[delta.vertex] = true;
			SMeshMorphTargetVertex vertex;
			vertex.nVertexId = delta.vertex;
			vertex.ptVertex = delta.displacement;
			target->m_arrExtMorph.push_back(vertex);
		}
		info.m_arrMorphTargets.push_back(target.release());
	}
	return true;
}
} // namespace

class CRuntimeCharacter final : public IRuntimeCharacter
{
public:
	ICharacterInstance* Create(const SRuntimeCharacterDesc& desc, uint32* jointRemap) override
	{
		std::vector<uint32> order;
		if (!g_pCharacterManager || !gEnv->pRenderer || !desc.name || !*desc.name ||
		    !desc.skins || !desc.skinCount || desc.skinCount > 512 ||
		    !JointOrder(desc.joints, desc.jointCount, order))
			return nullptr;
		std::set<uint32> partNames;
		for (uint32 i = 0; i < desc.skinCount; ++i)
			if (!desc.skins[i].name || !*desc.skins[i].name ||
			    !partNames.insert(CCrc32::ComputeLowercase(desc.skins[i].name)).second)
				return nullptr;

		// An identity root also handles imported skeletons with multiple roots.
		std::vector<uint32> remap(desc.jointCount);
		const uint32 jointCount = desc.jointCount + 1;
		for (uint32 i = 0; i < order.size(); ++i)
			remap[order[i]] = i + 1;
		string path;
		path.Format("runtime/%u/%s.chr", ++m_serial, desc.name);
		auto* skeleton = new CDefaultSkeleton(path, CHR);
		skeleton->m_pAnimationSet = new CAnimationSet(path);
		skeleton->m_arrModelJoints.resize(jointCount);
		if (!skeleton->m_poseDefaultData.Initialize(jointCount))
		{
			delete skeleton;
			return nullptr;
		}
		string rootName = "__runtime_root";
		for (uint32 suffix = 1;; ++suffix)
		{
			const uint32 crc = CCrc32::ComputeLowercase(rootName);
			if (std::none_of(order.begin(), order.end(), [&](uint32 j) { return CCrc32::ComputeLowercase(desc.joints[j].name) == crc; }))
				break;
			rootName.Format("__runtime_root_%u", suffix);
		}
		auto& root = skeleton->m_arrModelJoints[0];
		root.m_strJointName = rootName;
		root.m_nJointCRC32 = CCrc32::Compute(rootName);
		root.m_nJointCRC32Lower = CCrc32::ComputeLowercase(rootName);
		skeleton->m_poseDefaultData.SetJointRelative(0, QuatT(IDENTITY));
		skeleton->m_poseDefaultData.SetJointAbsolute(0, QuatT(IDENTITY));
		skeleton->m_ModelAABB.Reset();
		for (uint32 i = 0; i < order.size(); ++i)
		{
			const auto& source = desc.joints[order[i]];
			const uint32 index = i + 1;
			const uint32 parent = source.parent < 0 ? 0 : remap[source.parent];
			auto& j = skeleton->m_arrModelJoints[index];
			auto& p = skeleton->m_arrModelJoints[parent];
			j.m_strJointName = source.name;
			j.m_nJointCRC32 = CCrc32::Compute(source.name);
			j.m_nJointCRC32Lower = CCrc32::ComputeLowercase(source.name);
			j.m_idxParent = int16(parent);
			j.m_numLevels = p.m_numLevels + 1;
			if (!p.m_numChildren)
				p.m_nOffsetChildren = index - parent;
			++p.m_numChildren;
			skeleton->m_poseDefaultData.SetJointAbsolute(index, source.bindAbsolute);
			skeleton->m_poseDefaultData.SetJointRelative(index, skeleton->m_poseDefaultData.GetJointAbsolute(parent).GetInverted() * source.bindAbsolute);
			skeleton->m_ModelAABB.Add(source.bindAbsolute.t);
		}
		memset(skeleton->m_poseDefaultData.GetJointsStatus(), eJS_Orientation | eJS_Position, jointCount * sizeof(JointState));
		skeleton->InitializeHardcodedJointsProperty();
		skeleton->RebuildJointLookupCaches();
		skeleton->VerifyHierarchy();
		g_pCharacterManager->RegisterModelSKEL(skeleton, 0);
		_smart_ptr<CCharInstance> character = new CCharInstance(path, skeleton);
		for (uint32 i = 0; i < desc.skinCount; ++i)
		{
			const auto& part = desc.skins[i];
			CMesh mesh;
			CSkinningInfo info;
			if (!MakeMesh(part, remap, mesh, info))
				return nullptr;
			string skinPath;
			skinPath.Format("%s_%u.skin", path.c_str(), i);
			_smart_ptr<CSkin> skin = new CSkin(skinPath, 0);
			skin->m_arrModelJoints.resize(jointCount);
			for (uint32 j = 0; j < jointCount; ++j)
			{
				const auto& from = skeleton->m_arrModelJoints[j];
				auto& to = skin->m_arrModelJoints[j];
				to.m_NameModelSkin = from.m_strJointName;
				to.m_idxParent = from.m_idxParent;
				to.m_nJointCRC32Lower = from.m_nJointCRC32Lower;
				to.m_nExtraJointID = 0;
				to.m_DefaultAbsolute = skeleton->m_poseDefaultData.GetJointAbsolute(j);
			}
			skin->m_arrModelMeshes.resize(1);
			if (!skin->m_arrModelMeshes[0].InitMesh(&mesh, nullptr, part.material, &info, skinPath, 0, true))
				return nullptr;
			if (desc.computeSkinning)
				skin->SetNeedsComputeSkinningBuffers();
			skeleton->m_ModelAABB.Add(mesh.m_bbox);
			g_pCharacterManager->RegisterModelSKIN(skin, 0);
			auto* attachment = static_cast<CAttachmentSKIN*>(character->GetIAttachmentManager()->CreateAttachment(part.name, CA_SKIN));
			if (!attachment || !attachment->Immediate_AddBinding(new CSKINAttachment(), skin, 0))
				return nullptr;
			if (desc.computeSkinning)
				attachment->SetFlags(attachment->GetFlags() | FLAGS_ATTACH_COMPUTE_SKINNING | FLAGS_ATTACH_COMPUTE_SKINNING_PREMORPHS | FLAGS_ATTACH_COMPUTE_SKINNING_TANGENTS);
		}
		character->m_SkeletonPose.UpdateBBox(1);
		if (jointRemap)
			std::copy(remap.begin(), remap.end(), jointRemap);
		character->AddRef();
		return character;
	}

	bool SetPose(ICharacterInstance& instance, const QuatT* absolute, uint32 count) override
	{
		if (!absolute && !count)
		{
			static_cast<CCharInstance&>(instance).SetRuntimePose(nullptr, 0);
			return true;
		}
		const auto& skeleton = instance.GetIDefaultSkeleton();
		if (!absolute || count != skeleton.GetJointCount())
			return false;
		for (uint32 i = 0; i < count; ++i)
			if (!ValidTransform(absolute[i]))
				return false;
		static_cast<CCharInstance&>(instance).SetRuntimePose(absolute, count);
		return true;
	}

	bool SetMorph(ICharacterInstance& character, const char* name, float weight) override
	{
		if (!name || !*name || !NumberValid(weight))
			return false;
		bool found = false;
		auto& attachments = *character.GetIAttachmentManager();
		for (int i = 0; i < attachments.GetAttachmentCount(); ++i)
		{
			auto* skin = attachments.GetInterfaceByIndex(i)->GetIAttachmentSkin();
			if (!skin || !skin->GetISkin())
				continue;
			const auto* frames = skin->GetISkin()->GetVertexFrames();
			if (frames && frames->GetIndexByName(name) != uint32(-1))
			{
				skin->GetIVertexAnimation()->OverrideFrameWeightByName(skin->GetISkin(), name, weight);
				found = true;
			}
		}
		return found;
	}

	bool Retarget(const SRuntimeJoint* source, uint32 sourceCount, const QuatT* sourceAbsolute,
	              const SRuntimeJoint* target, uint32 targetCount, QuatT* targetAbsolute,
	              const SRuntimeRetargetJoint* mapping, uint32 mappingCount, float rootMotionScale, float weight) override;
	bool SolveIK(const SRuntimeJoint* joints, uint32 count, QuatT* absolute,
	             const SRuntimeIKEffector* effectors, uint32 effectorCount, uint32 iterations, float* maxPositionError) override;

private:
	uint32 m_serial = 0;
};

static QuatT Local(const QuatT* absolute, int32 parent, uint32 joint)
{
	return parent < 0 ? absolute[joint] : absolute[parent].GetInverted() * absolute[joint];
}

static QuatT LocalBind(const SRuntimeJoint* joints, uint32 i)
{
	return joints[i].parent < 0 ? joints[i].bindAbsolute : joints[joints[i].parent].bindAbsolute.GetInverted() * joints[i].bindAbsolute;
}

static void Forward(const SRuntimeJoint* joints, const std::vector<uint32>& order, const std::vector<QuatT>& local, QuatT* absolute)
{
	for (uint32 i : order)
		absolute[i] = joints[i].parent < 0 ? local[i] : absolute[joints[i].parent] * local[i];
}

bool CRuntimeCharacter::Retarget(const SRuntimeJoint* source, uint32 sourceCount, const QuatT* sourceAbsolute,
	const SRuntimeJoint* target, uint32 targetCount, QuatT* targetAbsolute, const SRuntimeRetargetJoint* mapping,
	uint32 mappingCount, float rootMotionScale, float weight)
{
	std::vector<uint32> sourceOrder, targetOrder;
	if (!sourceAbsolute || !targetAbsolute || (!mapping && mappingCount) || !NumberValid(rootMotionScale) ||
	    rootMotionScale < 0.f || !NumberValid(weight) || weight < 0.f || weight > 1.f ||
	    !JointOrder(source, sourceCount, sourceOrder) || !JointOrder(target, targetCount, targetOrder))
		return false;
	for (uint32 i : sourceOrder)
		if (!ValidTransform(sourceAbsolute[i])) return false;
	std::vector<QuatT> local(targetCount);
	for (uint32 i : targetOrder)
	{
		if (!ValidTransform(targetAbsolute[i])) return false;
		local[i] = Local(targetAbsolute, target[i].parent, i);
	}
	std::vector<bool> used(targetCount);
	for (uint32 m = 0; m < mappingCount; ++m)
	{
		const uint32 s = mapping[m].source, t = mapping[m].target;
		if (s >= sourceCount || t >= targetCount || used[t]) return false;
		used[t] = true;
		const QuatT from = Local(sourceAbsolute, source[s].parent, s), bindS = LocalBind(source, s), bindT = LocalBind(target, t);
		const Quat parentS = source[s].parent < 0 ? Quat(IDENTITY) : source[source[s].parent].bindAbsolute.q;
		const Quat parentT = target[t].parent < 0 ? Quat(IDENTITY) : target[target[t].parent].bindAbsolute.q;
		const Quat basis = parentT.GetInverted() * parentS;
		const Quat delta = from.q * bindS.q.GetInverted();
		const Quat orientation = basis * delta * basis.GetInverted() * bindT.q;
		local[t].q = Quat::CreateNlerp(local[t].q, orientation, weight).GetNormalized();
		if ((source[s].parent < 0 && target[t].parent < 0) || mapping[m].transferTranslation)
			local[t].t = local[t].t * (1.f - weight) + (bindT.t + basis * (from.t - bindS.t) * rootMotionScale) * weight;
	}
	Forward(target, targetOrder, local, targetAbsolute);
	return true;
}

bool CRuntimeCharacter::SolveIK(const SRuntimeJoint* joints, uint32 count, QuatT* absolute,
	const SRuntimeIKEffector* effectors, uint32 effectorCount, uint32 iterations, float* maxPositionError)
{
	std::vector<uint32> order;
	if (!absolute || (effectorCount && !effectors) || effectorCount > count || !iterations || iterations > 128 ||
	    !JointOrder(joints, count, order))
		return false;
	std::vector<QuatT> local(count);
	for (uint32 i : order)
	{
		if (!ValidTransform(absolute[i])) return false;
		local[i] = Local(absolute, joints[i].parent, i);
	}
	for (uint32 m = 0; m < effectorCount; ++m)
	{
		const auto& e = effectors[m];
		if (e.joint >= count || e.chainRoot >= count || !e.position.IsValid() || !e.orientation.IsUnit(0.002f) ||
		    !NumberValid(e.positionWeight) || !NumberValid(e.orientationWeight) ||
		    e.positionWeight < 0.f || e.positionWeight > 1.f || e.orientationWeight < 0.f || e.orientationWeight > 1.f)
			return false;
		int32 parent = e.joint;
		while (parent >= 0 && parent != int32(e.chainRoot)) parent = joints[parent].parent;
		if (parent < 0) return false;
	}
	// Repeated coupled sweeps keep all target chains active, including shared
	// hip/spine joints. Rotations never alter a local bone's translation.
	for (uint32 pass = 0; pass < iterations; ++pass)
	{
		for (uint32 m = 0; m < effectorCount; ++m)
		{
			const auto& e = effectors[(pass & 1) ? effectorCount - m - 1 : m];
			int32 j = joints[e.joint].parent;
			if (e.joint == e.chainRoot) j = -1;
			while (j >= 0 && e.positionWeight > 0.f)
			{
				const Vec3 a = absolute[e.joint].t - absolute[j].t, b = e.position - absolute[j].t;
				if (joints[j].ikWeight>0.f && a.GetLengthSquared() > 1.e-12f && b.GetLengthSquared() > 1.e-12f)
				{
					const Quat correction = Quat::CreateRotationV0V1(a.GetNormalized(), b.GetNormalized());
					const Quat world = Quat::CreateNlerp(Quat(IDENTITY), correction, 0.75f * e.positionWeight * joints[j].ikWeight) * absolute[j].q;
					const int32 parent = joints[j].parent;
					local[j].q = (parent < 0 ? world : absolute[parent].q.GetInverted() * world).GetNormalized();
					Forward(joints, order, local, absolute);
				}
				if (j == int32(e.chainRoot)) break;
				j = joints[j].parent;
			}
			if (e.orientationWeight > 0.f && joints[e.joint].ikWeight>0.f)
			{
				const int32 parent = joints[e.joint].parent;
				const Quat desired = parent < 0 ? e.orientation : absolute[parent].q.GetInverted() * e.orientation;
				local[e.joint].q = Quat::CreateNlerp(local[e.joint].q, desired, e.orientationWeight*joints[e.joint].ikWeight).GetNormalized();
				Forward(joints, order, local, absolute);
			}
		}
	}
	if (maxPositionError)
	{
		*maxPositionError = 0.f;
		for (uint32 i = 0; i < effectorCount; ++i)
			if (effectors[i].positionWeight > 0.f)
				*maxPositionError = max(*maxPositionError, (absolute[effectors[i].joint].t - effectors[i].position).GetLength());
	}
	return true;
}
extern "C" DLL_EXPORT IRuntimeCharacter* CryGetRuntimeCharacterInterface(uint32 version)
{
	static CRuntimeCharacter runtime;
	return version == IRuntimeCharacter::InterfaceVersion ? &runtime : nullptr;
}
} // namespace CryAnimation

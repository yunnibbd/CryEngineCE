// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include "CabinPreview.h"
#include <CryAnimation/ICryAnimation.h>
#include <CryAnimation/IAttachment.h>
#include <CryRenderer/IRenderMesh.h>
#include <CryEntitySystem/IEntity.h>

namespace SandboxModel
{
using namespace SandboxCabin;

inline bool ValidId(const QString& name)
{
	return QRegularExpression("\\Amodel_[a-z][a-z0-9_]{0,39}\\z").match(name).hasMatch();
}

inline QJsonObject Failure(const QString& reason)
{
	return { { "error", reason } };
}

inline QJsonObject Asset(const QDir& root, const QString& name, bool character, CAsset* asset)
{
	const auto stem = Stem(name);
	const auto geometry = stem + (character ? ".cdf" : ".cgf");
	const QDir folder(root.filePath(Directory(name)));
	QJsonArray files;
	bool skin = false, animation = false;
	if (Contained(root, folder.path()))
	{
		for (const auto& file : folder.entryInfoList(QDir::Files | QDir::NoSymLinks))
		{
			if (file.size() <= 0)
				continue;
			files.append(file.fileName());
			skin |= file.suffix().compare("skin", Qt::CaseInsensitive) == 0;
			animation |= file.suffix().compare("caf", Qt::CaseInsensitive) == 0;
		}
	}
	const bool complete = asset && files.contains(QFileInfo(geometry).fileName())
		&& (!character || (skin && animation && files.contains(name + ".chrparams") && files.contains(name + ".chr")));
	return { { "asset_id", name }, { "exists", asset != nullptr }, { "complete", complete }, { "files", files },
	         { "asset_guid", asset ? Guid(asset->GetGUID()) : QString() }, { "geometry", geometry },
	         { "kind", character ? "character" : "mesh" } };
}

inline ICharacterInstance* FindCharacter(CBaseObject& object, const QString& name)
{
	auto* entity = object.GetIEntity();
	for (int i = 0; entity && i < entity->GetSlotCount(); ++i)
	{
		auto* instance = entity->GetCharacter(i);
		if (instance && !QString::fromUtf8(instance->GetIDefaultSkeleton().GetModelFilePath()).compare(Stem(name) + ".chr", Qt::CaseInsensitive))
			return instance;
	}
	return nullptr;
}

inline QJsonObject SkinInfo(IAttachment& attachment, ISkin& skin)
{
	auto* mesh = skin.GetIRenderMesh(0);
	return { { "attachment", QString::fromUtf8(attachment.GetName()) },
	         { "file", QString::fromUtf8(skin.GetModelFilePath()) },
	         { "resident", mesh != nullptr }, { "vertices", mesh ? mesh->GetVerticesCount() : 0 },
	         { "triangles", mesh ? mesh->GetIndicesCount() / 3 : 0 } };
}

inline QJsonObject RefreshSkin(const QDir& root, const QString& name, ICharacterInstance& instance, const QJsonObject& args)
{
	auto* manager = instance.GetIAttachmentManager();
	const auto slot = args["attachment"].toString();
	auto* attachment = manager && !slot.isEmpty() ? manager->GetInterfaceByName(slot.toUtf8().constData()) : nullptr;
	auto* binding = attachment && attachment->GetType() == CA_SKIN ? attachment->GetIAttachmentSkin() : nullptr;
	auto* old = binding ? binding->GetISkin() : nullptr;
	if (!old || !attachment->GetIAttachmentObject() || !gEnv->pCharacterManager)
		return Failure("Choose an existing skin attachment from animation_info.");
	const auto file = QDir::fromNativeSeparators(QString::fromUtf8(old->GetModelFilePath()));
	const auto path = root.filePath(file);
	if (file.compare(args["skin"].toString(), Qt::CaseInsensitive)
	    || QFileInfo(file).path().compare(Directory(name), Qt::CaseInsensitive)
	    || !file.endsWith(".skin", Qt::CaseInsensitive) || !Contained(root, path) || !QFileInfo(path).size())
		return Failure("Expected the same local .skin in this generated character.");
	instance.FinishAnimationComputations();
	auto before = SkinInfo(*attachment, *old);
	// Use Character Tool's independent edit cache. No global model flush or CDF edits.
	auto* fresh = gEnv->pCharacterManager->LoadModelSKIN(file.toUtf8().constData(), CA_CharEditModel | CA_PreviewMode);
	if (!fresh)
		return Failure("Unable to load the compiled skin. Existing binding preserved.");
	if (fresh == old)
		return Failure("The edit cache still owns this skin. Reload the saved model layer, then refresh again.");
	auto* replacement = new CSKINAttachment();
	for (int lod = 0; lod < g_nMaxGeomLodLevels; ++lod)
		replacement->SetReplacementMaterial(attachment->GetIAttachmentObject()->GetReplacementMaterial(lod), lod);
	attachment->AddBinding(replacement, fresh, CA_CharEditModel);
	if (binding->GetISkin() != fresh || attachment->GetIAttachmentObject() != replacement)
		return Failure("Skin binding failed. Verify the source skeleton.");
	return { { "before", before }, { "after", SkinInfo(*attachment, *fresh) } };
}

inline QJsonObject Animation(ICharacterInstance& instance, const QJsonObject& args, bool control)
{
	auto* clips = instance.GetIAnimationSet();
	auto* anim = instance.GetISkeletonAnim();
	if (!clips || !anim)
		return Failure("No animation set attached.");
	const QString action = args["action"].toString();
	if (control)
	{
		instance.FinishAnimationComputations();
		const float speed = float(args["speed"].toDouble(1.0));
		const float time = float(args["normalized_time"].toDouble(-1.0));
		if (!(speed > 0.f && speed <= 4.f))
			return Failure("Playback speed must be in (0, 4].");
		if (action == "play")
		{
			const auto clip = args["clip"].toString().toUtf8();
			const int id = clips->GetAnimIDByName(clip.constData());
			if (clip.isEmpty() || id < 0 || !stricmp(clips->GetNameByAnimID(id), "InternalPara1D"))
				return Failure("Choose a clip reported by animation_info.");
			CryCharAnimationParams params;
			params.m_fTransTime = 0.f;
			params.m_nFlags = (args["loop"].toBool(true) ? CA_LOOP_ANIMATION : CA_REPEAT_LAST_KEY) | CA_FORCE_SKELETON_UPDATE;
			anim->StopAnimationInLayer(0, 0.f);
			if (!anim->StartAnimationById(id, params))
				return Failure("CryAnimation could not start the selected clip.");
			instance.SetPlaybackScale(speed);
		}
		else if (action == "stop")
		{
			anim->StopAnimationInLayer(0, 0.f);
			instance.SetPlaybackScale(1.f);
			instance.GetISkeletonPose()->SetDefaultPose();
		}
		else if (anim->GetNumAnimsInFIFO(0) != 1)
			return Failure("Start one clip before pausing, resuming or seeking.");
		else if (action == "pause" || action == "resume")
			instance.SetPlaybackScale(action == "pause" ? 0.f : speed);
		else if (action == "seek" && time >= 0.f && time <= 1.f)
		{
			instance.SetPlaybackScale(0.f);
			anim->SetAnimationNormalizedTime(&anim->GetAnimFromFIFO(0, 0), time);
		}
		else
			return Failure("Expected play, pause, resume, stop or seek with normalized_time in [0, 1].");
		instance.GetISkeletonPose()->SetForceSkeletonUpdate(3);
	}

	QJsonArray available;
	for (uint32 i = 0; i < clips->GetAnimationCount(); ++i)
	{
		if (!stricmp(clips->GetNameByAnimID(i), "InternalPara1D"))
			continue;
		available.append(QJsonObject{ { "name", QString::fromUtf8(clips->GetNameByAnimID(i)) },
		                              { "duration_s", clips->GetDuration_sec(i) } });
	}
	auto& skeleton = instance.GetIDefaultSkeleton();
	QJsonObject info{ { "clips", available }, { "joints", int(skeleton.GetJointCount()) },
	                  { "speed", instance.GetPlaybackScale() }, { "active", anim->GetNumAnimsInFIFO(0) != 0 } };
	if (anim->GetNumAnimsInFIFO(0) > 0)
	{
		auto& clip = anim->GetAnimFromFIFO(0, anim->GetNumAnimsInFIFO(0) - 1);
		info["clip"] = QString::fromUtf8(clips->GetNameByAnimID(clip.GetAnimationId()));
		info["normalized_time"] = anim->GetAnimationNormalizedTime(&clip);
	}
	if (!control)
	{
		instance.FinishAnimationComputations();
		QJsonObject pose;
		for (uint32 i = 0; i < skeleton.GetJointCount(); ++i)
		{
			const QuatT& joint = instance.GetISkeletonPose()->GetAbsJointByID(i);
			pose[QString::fromUtf8(skeleton.GetJointNameByID(i))] = QJsonObject{
				{ "position", Point(joint.t) }, { "rotation_wxyz", QJsonArray{ joint.q.w, joint.q.v.x, joint.q.v.y, joint.q.v.z } } };
		}
		info["model_space_pose"] = pose;
		QJsonArray skins;
		if (auto* manager = instance.GetIAttachmentManager())
			for (int32 i = 0; i < manager->GetAttachmentCount(); ++i)
			{
				auto* a = manager->GetInterfaceByIndex(i);
				auto* binding = a && a->GetType() == CA_SKIN ? a->GetIAttachmentSkin() : nullptr;
				if (binding && binding->GetISkin())
					skins.append(SkinInfo(*a, *binding->GetISkin()));
			}
		info["skins"] = skins;
	}
	return info;
}

inline QJsonObject Request(const QDir& root, const QString& name, bool character, const QString& method, const QJsonObject& args)
{
	auto* objects = GetIEditor()->GetObjectManager();
	const auto layer = "MCP_" + name;
	const auto geometry = Stem(name) + (character ? ".cdf" : ".cgf");
	auto* object = objects->FindObject(name.toUtf8().constData());
	if (method == "place_model")
	{
		Vec3 position, angles;
		if (!ReadPoint(args["position"], position) || !ReadPoint(args["angles"], angles))
			return Failure("Specify the world position in metres and XYZ rotation in degrees.");
		const auto layerPath = QFileInfo(QString::fromUtf8(EditorMfcFree::GetLevelDocumentPath().c_str())).dir().filePath("layers/" + layer + ".lyr");
		if (object || QFileInfo::exists(layerPath))
			return Failure("This name or layer is already in use.");
		if (!Contained(root, root.filePath(geometry)))
			return Failure("Missing or invalid model path.");
		Matrix34 tm;
		tm.SetRotationXYZ(Ang3(angles.x, angles.y, angles.z) * DEG2RAD(1.f), position);
		CUndo undo("Place imported model on new layer");
		object = EditorMfcFree::CreateModelOnNewLayer(layer.toUtf8().constData(), name.toUtf8().constData(), geometry.toUtf8().constData(), tm);
		if (!object || (character ? !FindCharacter(*object, name) : (!object->GetIStatObj() || object->GetIStatObj()->IsDefaultObject())))
		{
			undo.Cancel();
			return Failure("Editor could not create a working mesh on a new layer. Inspect the asset and Editor.log.");
		}
		auto result = Describe(*object);
		result["geometry"] = geometry;
		return result;
	}
	if (!object || !object->GetLayer() || QString::fromUtf8(object->GetLayer()->GetFullName().c_str()) != layer
	    || args["object_guid"].toString() != Guid(object->GetId()))
		return Failure("Check the managed object GUID and its layer.");
	auto* instance = character ? FindCharacter(*object, name) : nullptr;
	if (method == "save_model_layer")
	{
		if (character ? !instance : (!object->GetIStatObj() || geometry.compare(QString::fromUtf8(object->GetIStatObj()->GetFilePath()), Qt::CaseInsensitive)))
			return Failure("The object's geometry has changed.");
		if (!EditorMfcFree::SaveNewObjectLayer(object))
			return Failure("Only new, single-object layers can be saved.");
		return { { "layer", QString::fromUtf8(object->GetLayer()->GetLayerFilepath().c_str()) } };
	}
	if (!instance)
		return Failure("This object has no matching animated mesh.");
	if (method == "refresh_model_skin")
		return RefreshSkin(root, name, *instance, args);
	return Animation(*instance, args, method == "control_animation");
}
}

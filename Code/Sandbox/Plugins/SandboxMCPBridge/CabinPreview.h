// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#include <AssetSystem/AssetImportContext.h>
#include <AssetSystem/AssetImporter.h>
#include <AssetSystem/AssetManager.h>
#include <AssetSystem/Asset.h>
#include <IEditorMfcFree.h>
#include <IObjectManager.h>
#include <IUndoObject.h>
#include <Preferences/ViewportPreferences.h>
#include <Objects/BaseObject.h>
#include <Objects/IObjectLayer.h>
#include <ThreadingUtils.h>
#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/ITimeOfDay.h>
#include <CryRenderer/StaticDDGISettings.h>
#include <QCryptographicHash>
#include <QRegularExpression>
#include <QSaveFile>
#include <QXmlStreamReader>

namespace SandboxCabin
{
inline QJsonArray Point(const Vec3& point)
{
	return { point.x, point.y, point.z };
}

inline bool ReadPoint(const QJsonValue& input, Vec3& result)
{
	const auto a = input.toArray();
	if (a.size() != 3)
		return false;
	for (int i = 0; i < 3; ++i)
	{
		if (!a.at(i).isDouble() || fabs(a.at(i).toDouble()) > 1.e6)
			return false;
		result[i] = float(a.at(i).toDouble());
	}
	return result.IsValid();
}

inline QString Guid(const CryGUID& guid)
{
	return QString::fromLatin1(guid.ToString().c_str());
}

inline QJsonObject Transform(const Matrix34& tm)
{
	const Ang3 angles(tm);
	return { { "position", Point(tm.GetTranslation()) }, { "angles", Point(Vec3(angles.x, angles.y, angles.z) * RAD2DEG(1.f)) },
	         { "basis", QJsonArray{ Point(tm.GetColumn0()), Point(tm.GetColumn1()), Point(tm.GetColumn2()) } } };
}

inline QJsonObject Describe(CBaseObject& object)
{
	QJsonObject data = Transform(object.GetWorldTM());
	data["name"] = QString::fromUtf8(object.GetName().c_str());
	data["guid"] = Guid(object.GetId());
	if (auto* layer = object.GetLayer())
		data["layer"] = QString::fromUtf8(layer->GetFullName().c_str());
	AABB box;
	object.GetBoundBox(box);
	data["min"] = Point(box.min);
	data["max"] = Point(box.max);
	object.GetLocalBounds(box);
	data["local_min"] = Point(box.min);
	data["local_max"] = Point(box.max);
	if (auto* mesh = object.GetIStatObj())
	{
		data["geometry"] = QString::fromUtf8(mesh->GetFilePath());
		data["placeholder"] = mesh->IsDefaultObject();
		IStatObj::SStatistics stats;
		mesh->GetStatistics(stats);
		data["triangles"] = int(stats.nIndicesPerLod[0] / 3);
	}
	return data;
}

inline QJsonObject Camera(CRenderViewport& viewport)
{
	QJsonObject view = Transform(viewport.GetViewTM());
	const CCamera& camera = viewport.GetCamera();
	view["fov"] = RAD2DEG(viewport.GetFOV());
	view["rendered"] = Transform(camera.GetMatrix());
	view["rendered_fov"] = RAD2DEG(camera.GetFov());
	view["near_plane"] = camera.GetNearPlane();
	view["resolution"] = QJsonArray{ camera.GetViewSurfaceX(), camera.GetViewSurfaceZ() };
	view["window_size"] = viewport.GetResolutionMode() == CViewport::Window;
	auto* renderer = GetIEditor()->GetRenderer();
	view["frame"] = renderer->GetFrameID(false);
	SShaderCacheStatistics stats;
	renderer->EF_Query(EFQ_GetShaderCacheInfo, stats);
	view["shaders_pending"] = int(stats.m_nNumShaderAsyncCompiles);
	view["shader_misses"] = int(stats.m_nTotalLevelShaderCacheMisses);
	auto* tod = gEnv->p3DEngine->GetTimeOfDay();
	if (tod)
	{
		view["time"] = tod->GetTime();
		view["preset"] = QString::fromUtf8(tod->GetCurrentPresetName());
		ITimeOfDay::SVariableInfo low = {}, high = {};
		if (tod->GetVariableInfo(ITimeOfDay::PARAM_HDR_EYEADAPTATION_EV_MIN, low)
		    && tod->GetVariableInfo(ITimeOfDay::PARAM_HDR_EYEADAPTATION_EV_MAX, high))
			view["ev"] = QJsonArray{ low.fValue[0], high.fValue[0] };
	}
	if (auto* ddgi = StaticDDGI::GetEditor())
	{
		const auto status = ddgi->GetEditorStatus();
		view["ddgi_active"] = status.active;
		view["baked_probes"] = int(status.bakedProbes);
		view["usable_probes"] = int(status.usableProbes);
	}
	return view;
}

inline bool ValidName(const QString& name)
{
	static const QRegularExpression valid(QStringLiteral("\\Ace_cabin_[a-z0-9_]{1,32}\\z"));
	return valid.match(name).hasMatch();
}

// Probe the compiled, rendered mesh (not the FBX recipe or a physics proxy).
// Only intersections at the front facade count. A ray can hit the back wall
// through a perfectly valid opening.
inline QJsonObject MeasureOpenings(IStatObj& mesh)
{
	auto solid = [&mesh](float y)
	{
		SRayHitInfo hit;
		hit.inReferencePoint = Vec3(4.f, y, 1.5f);
		hit.inRay = Ray(hit.inReferencePoint, Vec3(-1.f, 0.f, 0.f));
		return mesh.RayIntersection(hit) && hit.vHitPos.x > 2.f;
	};
	QJsonObject report;
	for (const float center : { -2.2f, 0.f, 2.2f })
	{
		if (solid(center) || !solid(center - 1.f) || !solid(center + 1.f))
			continue;
		QJsonArray edges;
		for (const float sign : { -1.f, 1.f })
		{
			float lo = 0.f, hi = 1.f;
			for (int i = 0; i < 14; ++i)
			{
				const float mid = (lo + hi) * 0.5f;
				if (solid(center + sign * mid))
					hi = mid;
				else
					lo = mid;
			}
			edges.append(center + sign * hi);
		}
		report[center < 0.f ? "window_left" : center > 0.f ? "window_right" : "door_front"] = edges;
	}
	return report;
}

inline QString Directory(const QString& name)
{
	return QStringLiteral("objects/generated/") + name;
}

inline QString Stem(const QString& name)
{
	return Directory(name) + "/" + name;
}

inline bool Contained(const QDir& parent, const QString& path)
{
	const QString root = parent.canonicalPath();
	const QString actual = QFileInfo(path).canonicalFilePath();
	return !root.isEmpty() && actual.startsWith(root + "/", Qt::CaseInsensitive)
		&& !actual.compare(QDir::cleanPath(path), Qt::CaseInsensitive);
}

inline QByteArray ReadFile(const QString& path)
{
	QFile file(path);
	if (file.open(QIODevice::ReadOnly) && file.size() <= 64 * 1024 * 1024)
		return file.readAll();
	return {};
}

inline bool WriteFile(const QString& path, const QByteArray& data)
{
	QSaveFile file(path);
	return !data.isEmpty() && file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}

inline QString Hash(const QByteArray& data)
{
	return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

inline QByteArray AssetGuid(const QByteArray& xml)
{
	QXmlStreamReader reader(xml);
	while (reader.readNextStartElement())
	{
		for (const auto& attribute : reader.attributes())
			if (attribute.name().compare(QLatin1String("guid"), Qt::CaseInsensitive) == 0)
				return attribute.value().toLatin1();
	}
	return {};
}

// Run on the same serial IO queue as normal FBX drag-and-drop. MeshImporter
// posts material creation back to the UI thread, so never block it on get().
struct SResult
{
	std::vector<CAsset*> assets;
	QString error;
};

inline SResult Import(CAssetImporter* importer, const QString& name, const QString& source, const QString& target, CAssetPtr existing, bool character)
{
	SResult result;
	CAssetImportContext ctx;
	ctx.SetInputFilePath(source.toUtf8().constData());
	ctx.SetOutputDirectoryPath(Directory(name).toUtf8().constData());
	ctx.SetImportAll(true);
	if (!existing)
	{
		if (character)
		{
			ctx.SetSharedData("FBX.UseAssetMaterialForSkeleton", true);
			result.assets = importer->Import({ "Skeleton", "SkinnedMesh", "Animation" }, ctx);
		}
		else
			result.assets = importer->Import({ "Mesh" }, ctx);
		if (result.assets.empty())
			result.error = "FBX import produced no assets. See Editor.log and RC log.";
		return result;
	}

	// Reuse the import settings embedded in the CGF. Only the files belonging
	// to this generated mesh may change. In particular, preserve its material.
	const QString fbx = target + ".fbx", cgf = target + ".cgf", metadata = cgf + ".cryasset";
	const auto oldFbx = ReadFile(fbx), oldMesh = ReadFile(cgf), oldMeta = ReadFile(metadata);
	const auto newFbx = ReadFile(source);
	const auto oldId = AssetGuid(oldMeta);
	if (oldFbx.isEmpty() || oldMesh.isEmpty() || oldId.isEmpty() || !WriteFile(fbx, newFbx))
	{
		result.error = "Cannot take a mesh snapshot or publish the generated FBX.";
		return result;
	}
	importer->Reimport(existing);
	auto newMeta = ReadFile(metadata);
	const auto newId = AssetGuid(newMeta);
	// Some RC versions seed a new GUID in the importer's temporary directory.
	const bool validId = !newId.isEmpty() && (newId == oldId || WriteFile(metadata, newMeta.replace(newId, oldId)));
	const auto newMesh = ReadFile(cgf);
	if (validId && !newMesh.isEmpty() && newMesh != oldMesh && ReadFile(fbx) == newFbx)
	{
		if (auto* asset = ctx.LoadAsset(metadata.toUtf8().constData()))
		{
			if (asset->GetGUID() == existing->GetGUID())
			{
				result.assets.push_back(asset);
				return result;
			}
			delete asset;
		}
	}
	const bool restoredFbx = WriteFile(fbx, oldFbx);
	const bool restoredCgf = WriteFile(cgf, oldMesh);
	const bool restoredMeta = WriteFile(metadata, oldMeta);
	result.error = restoredFbx && restoredCgf && restoredMeta ? "Reimport failed or the mesh did not change. Restored previous files." : "Reimport and rollback failed. Inspect generated assets.";
	return result;
}

inline bool FindPlacement(CBaseObject& reference, IStatObj& mesh, Matrix34& tm)
{
	tm = reference.GetWorldTM();
	tm.OrthonormalizeFast();
	const AABB local(mesh.GetBoxMin(), mesh.GetBoxMax());
	const Vec3 size = local.GetSize();
	if (fabsf(size.x - 6.5f) > 0.10f || fabsf(size.y - 8.5f) > 0.10f || fabsf(size.z - 5.7f) > 0.20f)
		return false;
	// Neither the free camera nor the view restored when the level opens is
	// a scene object. A review shot can also have moved the camera since load.
	Matrix34 viewportTM;
	if (!EditorMfcFree::TryGetGameViewportViewTM(viewportTM))
		return false;
	const Vec3 camera = viewportTM.GetTranslation();
	Vec3 openingCamera = camera;
	const string levelPath = EditorMfcFree::GetLevelDocumentPath();
	if (!levelPath.empty())
	{
		if (XmlNodeRef level = GetISystem()->LoadXmlFromFile(levelPath.c_str()))
		{
			if (XmlNodeRef view = level->findChild("View"))
				view->getAttr("ViewerPos", openingCamera);
		}
	}

	constexpr float clearance = 0.6f;
	// Try a little farther along the same side before swapping sides.
	for (const float offset : { 12.f, 16.f, -12.f, -16.f })
	{
		Vec3 origin = reference.GetWorldPos() + tm.GetColumn1() * offset;
		float lo = 1.e8f, hi = -1.e8f;
		for (const float dx : { -2.9f, 0.f, 2.9f, 3.6f })
			for (const float dy : { -3.9f, 0.f, 3.9f })
			{
				const Vec3 p = origin + tm.TransformVector(Vec3(dx, dy, 0.f));
				const float ground = gEnv->p3DEngine->GetTerrainElevation(p.x, p.y);
				lo = min(lo, ground);
				hi = max(hi, ground);
			}
		if (hi - lo > 0.09f || fabsf(hi - origin.z) > 1.f)
			continue;
		origin.z = hi + 0.015f;
		tm.SetTranslation(origin);
		AABB world;
		world.SetTransformedAABB(tm, local);
		if (world.GetDistanceSqr(camera) <= clearance * clearance ||
		    world.GetDistanceSqr(openingCamera) <= clearance * clearance)
			continue;
		world.Expand(Vec3(clearance, clearance, 0.f));
		std::vector<CBaseObject*> overlaps;
		GetIEditor()->GetObjectManager()->FindObjectsInAABB(world, overlaps);
		if (overlaps.empty())
			return true;
	}
	return false;
}
} // namespace SandboxCabin

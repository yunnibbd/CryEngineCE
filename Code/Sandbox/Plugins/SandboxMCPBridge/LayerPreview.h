// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once
#include "CabinPreview.h"
#include <Objects/IObjectLayerManager.h>
#include <QSet>
#include <QUuid>

namespace SandboxLayers
{
using namespace SandboxCabin;
using SandboxModel::Failure;

inline bool IsLight(const XmlNodeRef& obj)
{
	if (strcmp(obj->getAttr("Type"), "Entity") || strcmp(obj->getAttr("EntityClass"), "Light"))
		return false;
	const auto properties = obj->findChild("Properties");
	if (!properties || obj->getChildCount() != 1)
		return false;
	for (int i = 0; i < properties->getChildCount(); ++i)
	{
		const auto child = properties->getChild(i);
		if (child->getChildCount() || !(child->isTag("Color") || child->isTag("Shadows")
		    || child->isTag("Options") || child->isTag("Style")))
			return false;
	}
	return true;
}

inline bool IsModel(const QDir& root, const QString& layer, const XmlNodeRef& obj)
{
	const QString name = QString::fromUtf8(obj->getAttr("Name"));
	if (layer != "MCP_" + name || !SandboxModel::ValidId(name))
		return false;
	const QString type = QString::fromUtf8(obj->getAttr("Type"));
	const bool mesh = type == "Brush";
	const QString rel = Stem(name) + (mesh ? ".cgf" : ".cdf");
	if (!Contained(root, root.filePath(rel)) || !QFileInfo(root.filePath(rel)).size())
		return false;
	if (mesh)
		return !rel.compare(QString::fromUtf8(obj->getAttr("Prefab")), Qt::CaseInsensitive);
	const auto comps = obj->findChild("Components");
	if (type != "EntityWithAnimatedMeshComponent" || !comps)
		return false;
	for (int i = 0; i < comps->getChildCount(); ++i)
	{
		auto c = comps->getChild(i);
		if (strcmp(c->getAttr("TypeName"), "Cry::DefaultComponents::CAnimatedMeshComponent"))
			continue;
		const auto props = c->findChild("properties");
		return props && !rel.compare(QString::fromUtf8(props->getAttr("FilePath")), Qt::CaseInsensitive);
	}
	return false;
}

inline QJsonObject Request(const QDir& root, const QString& level, const QString& method, const QJsonObject& args)
{
	const auto name = args.value("layer").toString();
	static const QRegularExpression safeName(QStringLiteral("\\A[A-Za-z][A-Za-z0-9_]{0,62}\\z"));
	if (!safeName.match(name).hasMatch())
		return Failure("Specify one top-level layer name, without a directory or extension.");
	auto* objects = GetIEditor()->GetObjectManager();
	auto* manager = objects->GetIObjectLayerManager();
	auto* current = manager->FindLayerByFullName(name.toUtf8().constData());
	const auto folder = QFileInfo(root.filePath(level)).absoluteDir().filePath("layers");
	const auto path = QDir(folder).filePath(name.toLower() + ".lyr");
	if (!Contained(root, folder) || (QFileInfo::exists(path) && !Contained(root, path)))
		return Failure("The layer must be inside the open level's layers folder.");
	const bool importing = method == "import_light_layer";
	const bool reloading = method == "reload_layer";
	bool modified = false;
	if (current && !EditorMfcFree::QueryLayerModified(current, modified))
		return Failure("Editor is busy or simulating.");
	const auto disk = ReadFile(path);
	if (importing || reloading)
	{
		if (name.compare("Main", Qt::CaseInsensitive) == 0 || name.compare("Terrain", Qt::CaseInsensitive) == 0)
			return Failure("The main and terrain layers cannot be replaced.");
		if (importing && (current || manager->FindLayerByName(name.toUtf8().constData()) || QFileInfo::exists(path)))
			return Failure("The target layer already exists. It has not been changed.");
		if (reloading)
		{
			if (!current || current->GetChildCount() || current->GetParentIObjectLayer() || current->IsFolder()
			    || Guid(current->GetGUID()) != args["layer_guid"].toString() || disk.isEmpty()
			    || Hash(disk) != args["disk_sha256"].toString())
				return Failure("Layer identity or file changed. Check get_layer_info again.");
			if (modified && !args["discard_unsaved"].toBool(false))
				return Failure("Layer has unsaved changes. No edits discarded.");
		}
		// Preflight the source before the native ReloadLayer removes the in-memory layer.
		const auto data = importing ? args["layer_xml"].toString().toUtf8() : disk;
		if (data.isEmpty() || data.contains("<!"))
			return Failure("Missing layer or unsupported XML.");
		const auto xml = gEnv->pSystem->LoadXmlFromBuffer(data.constData(), size_t(data.size()));
		const auto desc = xml && xml->isTag("ObjectLayer") ? xml->findChild("Layer") : XmlNodeRef();
		if (!desc || xml->getChildCount() != 1 || name != QString::fromUtf8(desc->getAttr("Name"))
		    || name != QString::fromUtf8(desc->getAttr("FullName")) || strcmp(desc->getAttr("Type"), "0"))
			return Failure("Unexpected layer type or name.");
		const auto guid = QString::fromLatin1(desc->getAttr("GUID"));
		if (QUuid(guid).isNull() || (current ? guid != Guid(current->GetGUID()) : manager->FindLayer(CryGUID::FromString(guid.toLatin1().constData())) != nullptr))
			return Failure("Layer GUID mismatch or conflict.");
		const auto group = desc->findChild("LayerObjects");
		if (!group || group->getChildCount() < 1 || group->getChildCount() > 32)
			return Failure("Expected a small light rig or one managed model.");
		QSet<QString> ids, names;
		for (int i = 0; i < group->getChildCount(); ++i)
		{
			const auto obj = group->getChild(i);
			const QString objName = QString::fromUtf8(obj->getAttr("Name"));
			const auto id = QString::fromLatin1(obj->getAttr("Id"));
			const auto idKey = QUuid(id).toString();
			if (!obj->isTag("Object") || QUuid(id).isNull() || ids.contains(idKey) || objName.isEmpty()
			    || names.contains(objName.toLower()) || name != QString::fromUtf8(obj->getAttr("Layer"))
			    || guid != QString::fromLatin1(obj->getAttr("LayerGUID")))
				return Failure("Invalid or duplicate object in layer.");
			ids.insert(idKey);
			names.insert(objName.toLower());
			if (!IsLight(obj) && !(reloading && group->getChildCount() == 1 && IsModel(root, name, obj)))
				return Failure("Only light rigs and saved MCP model layers can be reloaded.");
			auto* byId = objects->FindObject(CryGUID::FromString(id.toLatin1().constData()));
			auto* byName = objects->FindObject(objName.toUtf8().constData());
			if (importing ? (byName || byId) : (!byId || byId != byName || byId->GetLayer() != current))
				return Failure("An object name, layer or GUID conflicts with the scene.");
		}
		if (importing)
		{
			// Create exclusively. No overwrite prompt, no full-level save.
			QFile file(path);
			if (!file.open(QIODevice::NewOnly | QIODevice::WriteOnly))
				return Failure("Unable to create a new layer file.");
			if (file.write(data) != data.size() || !file.flush())
			{
				file.remove();
				return Failure("Could not write the complete layer.");
			}
			file.close();
			current = manager->ImportLayerFromFile(path.toUtf8().constData());
			if (!current)
			{
				file.remove();
				return Failure("Native light layer import failed.");
			}
		}
		else
		{
			if (!EditorMfcFree::ReloadObjectLayer(current, args["discard_unsaved"].toBool(false)))
				return Failure("Native layer reload failed. Check the editor log.");
			current = manager->FindLayerByFullName(name.toUtf8().constData());
		}
		if (!current || guid != Guid(current->GetGUID()) || !EditorMfcFree::QueryLayerModified(current, modified))
			return Failure("Layer was not restored under the expected identity.");
		for (const auto& key : ids)
		{
			auto* obj = objects->FindObject(CryGUID::FromString(key.toLatin1().constData()));
			if (!obj || obj->GetLayer() != current)
				return Failure("One of the layer objects was not instantiated.");
		}
	}
	const auto hash = importing ? Hash(ReadFile(path)) : (disk.isEmpty() ? QString() : Hash(disk));
	QJsonArray members;
	if (current)
	{
		DynArray<CBaseObject*> all;
		objects->GetObjects(all);
		for (auto* obj : all)
			if (obj->GetLayer() == current)
				members.append(QJsonObject{ { "name", QString::fromUtf8(obj->GetName().c_str()) }, { "guid", Guid(obj->GetId()) },
				                             { "position", Point(obj->GetWorldPos()) } });
	}
	return { { "layer", name }, { "layer_guid", current ? Guid(current->GetGUID()) : QString() }, { "loaded", current != nullptr },
	         { "modified", modified }, { "disk_sha256", hash }, { "file", root.relativeFilePath(path) }, { "objects", members } };
}
}

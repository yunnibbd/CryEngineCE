// Copyright 2001-2026 Crytek GmbH / Crytek Group. All rights reserved.

#include <CryCore/Platform/platform.h>

#include <AssetSystem/Asset.h>
#include <AssetSystem/AssetManager.h>
#include <FileSystem/FileSystem_Enumerator.h>
#include <FileSystem/FileSystem_FileFilter.h>
#include <IEditor.h>
#include <IEditorMfcFree.h>
#include <ILevelEditor.h>
#include <IPlugin.h>
#include <IViewportManager.h>
#include <RenderViewport.h>

#include <CryRenderer/IRenderer.h>
#include <CrySystem/IProjectManager.h>
#include <CrySystem/ISystem.h>

#include <QCoreApplication>
#include <QApplication>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMap>
#include <QPointer>
#include <QScopedValueRollback>
#include <QTemporaryFile>
#include <QTimer>
#include "CabinPreview.h"
#include "ModelPreview.h"
#include "LayerPreview.h"

#include <CryCore/Platform/platform_impl.inl>

namespace
{
constexpr int kProtocolVersion = 1;
constexpr int kMaxRequestBytes = 16 * 1024;
constexpr int kMaxPngBytes = 24 * 1024 * 1024;

QJsonObject Ok(const QJsonObject& result)
{
	return { { "version", kProtocolVersion }, { "result", result } };
}

QJsonObject Error(const char* code, const QString& message)
{
	return { { "version", kProtocolVersion }, { "error", QJsonObject{ { "code", code }, { "message", message } } } };
}

bool IsLevelDocumentReady()
{
	IEditor* const pEditor = GetIEditor();
	if (!pEditor->GetDocument() || !pEditor->IsDocumentReady())
		return false;

	ILevelEditor* const pLevelEditor = pEditor->GetLevelEditor();
	return pLevelEditor && pLevelEditor->IsLevelLoaded();
}

class CLevelFrameProbe final : public IPostRenderer
{
public:
	void OnPostRender() const override
	{
		if (!m_submitted)
			m_submitted = IsLevelDocumentReady();
	}

	void Reset() { m_submitted = false; }
	bool WasSubmitted() const { return m_submitted; }

private:
	mutable bool m_submitted = false;
};

const char* RendererName(IRenderer* pRenderer)
{
	if (pRenderer)
	{
		switch (pRenderer->GetRenderType())
		{
		case ERenderType::Direct3D11: return "Direct3D11";
		case ERenderType::Direct3D12: return "Direct3D12";
		case ERenderType::Vulkan:     return "Vulkan";
		case ERenderType::GNM:        return "GNM";
		case ERenderType::WebGPU:     return "WebGPU";
		default:                    break;
		}
	}
	return "unavailable";
}

QStringList LevelFiles(const QDir& assets)
{
	const QString canonicalRoot = assets.canonicalPath();
	if (canonicalRoot.isEmpty())
		return {};

	QMap<QString, QString> levels;
	const QDir canonicalAssets(canonicalRoot);
	const auto addLevel = [&](const QString& filename)
	{
		const QString relative = QDir::cleanPath(assets.relativeFilePath(QDir::fromNativeSeparators(filename)));
		if (!relative.endsWith(".level", Qt::CaseInsensitive) || relative.startsWith("../") || QDir::isAbsolutePath(relative))
			return;

		const QString key = relative.toCaseFolded();
		if (levels.contains(key))
			return;

		const QFileInfo file(assets, relative);
		if (!file.isFile() || file.isSymLink() || file.isHidden())
			return;

		const QString canonicalPath = file.canonicalFilePath();
		if (canonicalPath.isEmpty())
			return;
		const QString canonicalRelative = canonicalAssets.relativeFilePath(canonicalPath);
		if (!canonicalRelative.startsWith("../") && !QDir::isAbsolutePath(canonicalRelative))
			levels.insert(key, relative);
	};

	IEditor* const pEditor = GetIEditor();
	if (CAssetManager* const pAssetManager = pEditor->GetAssetManager())
	{
		if (const CAssetType* const pLevelType = pAssetManager->FindAssetType("Level"))
		{
			pAssetManager->ForeachAssetOfType(pLevelType, [&addLevel](const CAsset* pAsset)
			{
				for (const string& filename : pAsset->GetFiles())
					addLevel(QString::fromUtf8(filename.c_str()));
			});
		}
	}

	// Include loose level files alongside indexed assets. Reuse Sandbox's live
	// filesystem snapshot when available, including after the initial scan.
	FileSystem::SnapshotPtr snapshot;
	const FileSystem::CEnumerator* const pEnumerator = pEditor->GetFileSystemEnumerator();
	if (pEnumerator && !pEnumerator->IsScannerActive() && QDir(pEnumerator->GetProjectRootPath()) == assets)
		snapshot = pEnumerator->GetCurrentSnapshot();

	if (snapshot && snapshot->GetEngineRootDirectory())
	{
		FileSystem::SFileFilter filter;
		filter.fileExtensions.insert(QStringLiteral("level"));
		filter.recursiveSubdirectories = true;
		for (const FileSystem::FilePtr& file : snapshot->FindFiles(filter))
			addLevel(file->enginePath.full.mid(1)); // Engine file paths start with a root slash.
	}
	else
	{
		QDirIterator files(assets.absolutePath(), { "*.level" }, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
		while (files.hasNext())
			addLevel(files.next());
	}
	return levels.values();
}

class CSandboxMCPBridge final : public QObject, public IPlugin, public IEditorNotifyListener
{
public:
	CSandboxMCPBridge()
		: m_frameProbe(new CLevelFrameProbe)
		, m_documentOpened(IsLevelDocumentReady())
	{
		GetIEditor()->RegisterNotifyListener(this);
		connect(&m_server, &QLocalServer::newConnection, this, &CSandboxMCPBridge::AcceptConnections);
		m_server.setSocketOptions(QLocalServer::UserAccessOption);

		const QString name = QStringLiteral("CryEngineCE.SandboxMCP.%1").arg(QCoreApplication::applicationPid());
		if (!m_server.listen(name))
		{
			CryWarning(VALIDATOR_MODULE_EDITOR, VALIDATOR_ERROR, "Sandbox MCP: %s", m_server.errorString().toUtf8().constData());
			return;
		}
		CryLogAlways("Sandbox MCP listening on %s (protocol %d)", name.toUtf8().constData(), kProtocolVersion);
	}

	~CSandboxMCPBridge() override
	{
		ClearReviewLight();
		m_server.close();
		if (m_pObservedViewport)
			EditorMfcFree::RemoveGameViewportPostRenderer(m_frameProbe);
		GetIEditor()->UnregisterNotifyListener(this);
	}

	int32 GetPluginVersion() override { return kProtocolVersion; }
	const char* GetPluginName() override { return "Sandbox MCP Bridge"; }
	const char* GetPluginDescription() override { return "Local MCP access to the Sandbox editor"; }

	void OnEditorNotifyEvent(EEditorNotifyEvent event) override
	{
		switch (event)
		{
		case eNotify_OnBeginSceneOpen:
		case eNotify_OnBeginSceneClose:
		case eNotify_OnBeginNewScene:
			ClearReviewLight();
			++m_sceneGeneration;
			m_documentOpened = false;
			ResetFrame();
			break;
		case eNotify_OnEndSceneOpen:
		case eNotify_OnEndNewScene:
			m_documentOpened = true;
			ResetFrame();
			UpdateViewportProbe();
			break;
		case eNotify_OnIdleUpdate:
			++m_editorTick;
			PollImport();
			UpdateViewportProbe();
			break;
		case eNotify_OnQuit:
			ClearReviewLight();
			m_server.close();
			break;
		default:
			break;
		}
	}

private:
	void AcceptConnections()
	{
		while (QLocalSocket* pClient = m_server.nextPendingConnection())
		{
			pClient->setReadBufferSize(kMaxRequestBytes + 1);
			connect(pClient, &QLocalSocket::disconnected, pClient, &QObject::deleteLater);
			connect(pClient, &QLocalSocket::readyRead, this, [this, pClient] { ReadRequest(pClient); });
			QTimer::singleShot(10000, pClient, [pClient]
			{
				if (!pClient->property("requestReceived").toBool())
					pClient->abort();
			});
			ReadRequest(pClient);
		}
	}

	void ReadRequest(QLocalSocket* pClient)
	{
		if (pClient->property("requestReceived").toBool())
			return;
		if (!pClient->canReadLine() && pClient->bytesAvailable() <= kMaxRequestBytes)
			return;

		pClient->setProperty("requestReceived", true);
		const QByteArray request = pClient->readLine(kMaxRequestBytes + 1);
		const QPointer<QLocalSocket> client(pClient);
		const QJsonObject reply = request.endsWith('\n')
			? HandleRequest(request)
			: Error("request_too_large", "Sandbox MCP requests are limited to 16 KiB.");

		// Loading a level can permit nested Qt events, including peer disconnects.
		if (client && client->state() == QLocalSocket::ConnectedState)
		{
			client->write(QJsonDocument(reply).toJson(QJsonDocument::Compact) + '\n');
			client->disconnectFromServer();
		}
	}

	QJsonObject HandleRequest(const QByteArray& request)
	{
		const QJsonDocument parsed = QJsonDocument::fromJson(request);
		if (!parsed.isObject())
			return Error("invalid_request", "Expected a JSON request object.");

		const QJsonObject message = parsed.object();
		if (message.value("version").toInt() != kProtocolVersion)
			return Error("version_mismatch", "The Sandbox MCP bridge expects pipe protocol version 1.");

		if (m_servicingRequest)
			return Error("editor_busy", "Sandbox is processing another MCP request.");
		const QScopedValueRollback<bool> servicingRequest(m_servicingRequest, true);

		const QString method = message.value("method").toString();
		if (method == "get_editor_state")
			return Ok(EditorState());
		if (method == "capture_viewport")
			return CaptureViewport();
		if (method != "list_levels" && method != "open_level")
			return PreviewRequest(method, message.value("params").toObject());
		if (method == "open_level" && m_pending.valid())
			return Error("editor_busy", "Wait for the pending mesh import.");

		const char* assetPath = GetIEditor()->GetProjectManager()->GetCurrentAssetDirectoryAbsolute();
		if (!assetPath || !*assetPath)
			return Error("no_project", "Sandbox has no project asset directory.");
		const QDir assets(QString::fromUtf8(assetPath));
		const QStringList levels = LevelFiles(assets);
		if (method == "list_levels")
			return Ok({ { "levels", QJsonArray::fromStringList(levels) } });

		const QString level = message.value("params").toObject().value("level").toString().trimmed();
		if (level.isEmpty())
			return Error("invalid_level", "Specify a level name or a project asset-relative .level path.");
		return OpenLevel(assets, levels, QDir::fromNativeSeparators(level));
	}

	QJsonObject OpenLevel(const QDir& assets, const QStringList& levels, const QString& level)
	{
		QStringList matches;
		const bool byName = !level.contains('/');
		for (const QString& path : levels)
		{
			const QFileInfo entry(path);
			if (path.compare(level, Qt::CaseInsensitive) == 0
			    || (byName && (entry.completeBaseName().compare(level, Qt::CaseInsensitive) == 0
			                  || entry.fileName().compare(level, Qt::CaseInsensitive) == 0)))
				matches.push_back(path);
		}
		if (matches.isEmpty())
			return Error("level_not_found", QStringLiteral("No level in this project matches '%1'.").arg(level));
		if (matches.size() > 1)
			return Error("ambiguous_level", QStringLiteral("Use one of these project asset-relative paths: %1").arg(matches.join(", ")));

		const QByteArray absolutePath = assets.absoluteFilePath(matches.front()).toUtf8();
		switch (EditorMfcFree::OpenLevelDocument(absolutePath.constData()))
		{
		case EditorMfcFree::EOpenLevelResult::Opened:
			return Ok(EditorState());
		case EditorMfcFree::EOpenLevelResult::Busy:
			return Error("editor_busy", "Wait for Sandbox to finish loading or exit game mode.");
		case EditorMfcFree::EOpenLevelResult::UnsavedChanges:
			return Error("unsaved_changes", "Save the current level in Sandbox before opening another one.");
		case EditorMfcFree::EOpenLevelResult::Failed:
			return Error("level_open_failed", QStringLiteral("Sandbox did not open '%1'. Check the editor log.").arg(matches.front()));
		}
		return Error("level_open_failed", "Sandbox returned an unexpected level open result.");
	}

	QJsonObject EditorState()
	{
		IEditor* const pEditor = GetIEditor();
		const Cry::IProjectManager* pProject = pEditor->GetProjectManager();
		const QString levelPath = QDir::fromNativeSeparators(QString::fromUtf8(EditorMfcFree::GetLevelDocumentPath().c_str()));
		const bool documentLoaded = m_documentOpened && IsLevelDocumentReady();
		const QString assetDirectory = QString::fromUtf8(pProject->GetCurrentAssetDirectoryAbsolute());
		const QString relativeLevelPath = levelPath.isEmpty() || assetDirectory.isEmpty()
			? levelPath : QDir(assetDirectory).relativeFilePath(QFileInfo(levelPath).absoluteFilePath());
		return {
			{ "pid", static_cast<int>(QCoreApplication::applicationPid()) },
			{ "engine_directory", QString::fromUtf8(pEditor->GetSystem()->GetRootFolder()) },
			{ "project", QString::fromUtf8(pProject->GetProjectFilePath()) },
			{ "project_name", QString::fromUtf8(pProject->GetCurrentProjectName()) },
			{ "renderer", RendererName(pEditor->GetRenderer()) },
			{ "level", QJsonObject{
				{ "path", relativeLevelPath },
				{ "name", QFileInfo(levelPath).completeBaseName() },
				{ "modified", EditorMfcFree::HasUnsavedLevelChanges() },
				{ "document_loaded", documentLoaded },
				{ "first_frame_presented", documentLoaded && HasPresentedFrame() }
			} }
		};
	}

	void ResetFrame()
	{
		m_frameProbe->Reset();
		m_firstFramePresented = false;
	}

	void UpdateViewportProbe()
	{
		IViewportManager* const pManager = GetIEditor()->GetViewportManager();
		CViewport* const pViewport = pManager ? pManager->GetGameViewport() : nullptr;
		if (pViewport == m_pObservedViewport)
			return;

		if (m_pObservedViewport)
			EditorMfcFree::RemoveGameViewportPostRenderer(m_frameProbe);
		ResetFrame();
		m_pObservedViewport = pViewport && EditorMfcFree::AddGameViewportPostRenderer(m_frameProbe) ? pViewport : nullptr;
	}

	bool HasPresentedFrame()
	{
		UpdateViewportProbe();
		if (!m_frameProbe->WasSubmitted())
			return false;

		// The post-render callback runs before RenderEnd queues presentation.
		// Drain that queue from the editor thread before reporting the frame.
		if (!m_firstFramePresented)
		{
			IRenderer* const pRenderer = GetIEditor()->GetRenderer();
			m_firstFramePresented = pRenderer && pRenderer->FlushRTCommands(true, true, true);
		}
		return m_firstFramePresented;
	}

	QJsonObject CaptureViewport()
	{
		if (!m_documentOpened || !IsLevelDocumentReady() || !HasPresentedFrame())
			return Error("viewport_not_ready", "Wait for the level's first Perspective frame before capturing.");

		const auto* pViewport = dynamic_cast<CRenderViewport*>(m_pObservedViewport);
		IRenderer* const pRenderer = GetIEditor()->GetRenderer();
		if (!pViewport || !pRenderer)
			return Error("viewport_unavailable", "Sandbox has no Perspective render viewport.");

		QTemporaryFile screenshot(QDir::temp().filePath("SandboxMCP-XXXXXX.png"));
		if (!screenshot.open())
			return Error("capture_failed", screenshot.errorString());
		screenshot.close();

		const QByteArray filename = screenshot.fileName().toUtf8();
		if (!pRenderer->ScreenShot(filename.constData(), pViewport->GetDisplayContextKey()))
			return Error("capture_failed", "The renderer could not read back the Perspective viewport.");

		QFile png(screenshot.fileName());
		if (!png.open(QIODevice::ReadOnly) || png.size() > kMaxPngBytes)
			return Error("capture_failed", "The rendered PNG could not be read or is larger than 24 MiB.");
		const QByteArray image = png.readAll();
		if (!image.startsWith(QByteArray::fromHex("89504e470d0a1a0a")))
			return Error("capture_failed", "The renderer did not write a valid PNG header.");
		return Ok({ { "png_base64", QString::fromLatin1(image.toBase64()) } });
	}


	QJsonObject PreviewRequest(const QString& method, const QJsonObject& args)
	{
		using namespace SandboxCabin;
		auto* editor = GetIEditor();
		auto* objects = editor->GetObjectManager();
		auto* assets = editor->GetAssetManager();
		if (method == "get_capabilities")
			return Ok({ { "cabin_version", 1 }, { "fbx_mesh", assets->GetAssetImporter("fbx", "Mesh") != nullptr },
			            { "model_version", 1 }, { "fbx_character", assets->GetAssetImporter("fbx", "Skeleton") != nullptr
			                && assets->GetAssetImporter("fbx", "SkinnedMesh") && assets->GetAssetImporter("fbx", "Animation") },
			            { "animation_preview", true },
			            { "layer_version", 1 }, { "skin_preview", true },
			            { "assets", QString::fromUtf8(editor->GetProjectManager()->GetCurrentAssetDirectoryAbsolute()) },
			            { "scanning", assets->IsScanning() }, { "static_ddgi", StaticDDGI::GetEditor() != nullptr } });
		if (method == "cabin_status" || method == "model_status")
		{
			if (m_job.isEmpty() || args.value("job").toString() != m_job)
				return Error("unknown_job", "No such import in this editor.");
			PollImport();
			return m_jobReply;
		}
		if (!m_documentOpened || !IsLevelDocumentReady() || editor->IsInGameMode())
			return Error("not_editing", "Open a level in edit mode first.");
		if (method == "get_layer_info" || method == "import_light_layer" || method == "reload_layer")
		{
			const auto level = EditorState()["level"].toObject()["path"].toString();
			if (level.isEmpty() || level != args["level"].toString())
				return Error("level_changed", "Specify the active level's relative .level path.");
			if (m_pending.valid() || QApplication::activeModalWidget() || (method != "get_layer_info" && assets->IsScanning()))
				return Error("editor_busy", "Finish the current dialog or asset operation first.");
			const QDir root(QString::fromUtf8(editor->GetProjectManager()->GetCurrentAssetDirectoryAbsolute()));
			const auto result = SandboxLayers::Request(root, level, method, args);
			if (result.contains("error"))
				return Error("layer_error", result["error"].toString());
			if (method != "get_layer_info")
			{
				ResetFrame();
				UpdateViewportProbe();
				EditorMfcFree::RequestEditorTick();
			}
			return Ok(result);
		}
		if (method == "get_selection")
		{
			const QString query = args.value("name").toString();
			DynArray<CBaseObject*> all;
			objects->GetObjects(all);
			QJsonArray matches;
			for (auto* object : all)
			{
				if (query.isEmpty() ? object->IsSelected() : !query.compare(QString::fromUtf8(object->GetName().c_str()), Qt::CaseInsensitive))
					matches.append(Describe(*object));
			}
			return Ok({ { "objects", matches } });
		}
		if (method == "cabin_review_light")
		{
			const QString name = args.value("asset_id").toString();
			const float strength = float(args.value("strength").toDouble(-1));
			if (!ValidName(name) || !(strength >= 0.f && strength <= 1000000.f))
				return Error("invalid_light", "Specify the generated asset ID and a valid review intensity.");
			ClearReviewLight();
			if (strength > 0)
			{
				auto* cabin = objects->FindObject(name.toUtf8().constData());
				if (!cabin || !cabin->GetLayer() || cabin->GetLayer()->GetFullName() != "AI_Generated" || !cabin->GetIStatObj()
				    || (Stem(name) + ".cgf").compare(QString::fromUtf8(cabin->GetIStatObj()->GetFilePath()), Qt::CaseInsensitive))
					return Error("missing_cabin", "Only a generated preview Brush supports review lighting.");
				m_reviewLight = gEnv->p3DEngine->CreateLightSource();
				if (!m_reviewLight)
					return Error("light_failed", "Cannot allocate preview light.");
				Matrix34 tm(IDENTITY);
				tm.SetTranslation(cabin->GetWorldTM().TransformPoint(Vec3(8.25f, -0.9f, 4.4f)));
				SRenderLight light;
				light.m_Flags = DLF_DEFERRED_LIGHT | DLF_POINT | DLF_IGNORES_VISAREAS;
				light.m_sName = "Cabin review";
				light.SetLightColor(ColorF(strength, strength * .96f, strength * .89f, 1.f));
				light.SetSpecularMult(.12f);
				light.SetRadius(11.f, .5f);
				m_reviewLight->SetLightProperties(light);
				m_reviewLight->SetMatrix(tm);
				m_strength = strength;
				const uint64 serial = m_lightSerial;
				QTimer::singleShot(120000, this, [this, serial]() {
					if (m_lightSerial == serial)
						ClearReviewLight();
				});
			}
			ResetFrame();
			return Ok({ { "strength", m_strength } });
		}
		if (method == "get_camera" || method == "set_camera" || method == "refresh_viewport")
		{
			UpdateViewportProbe();
			auto* viewport = dynamic_cast<CRenderViewport*>(m_pObservedViewport);
			if (!viewport)
				return Error("viewport_unavailable", "Open the Perspective view.");
			if (method == "refresh_viewport")
			{
				if (QApplication::activeModalWidget() || m_pending.valid())
					return Error("editor_busy", "Wait for the current editor operation.");
				// The regular idle path updates the game, viewport and skinning together.
				// Calling viewport->Update here can submit the same cached pose again.
				EditorMfcFree::RequestEditorTick();
				auto view = Camera(*viewport);
				view["editor_tick"] = double(m_editorTick);
				view["presented"] = HasPresentedFrame();
				return Ok(view);
			}
			if (method == "set_camera")
			{
				Vec3 position, angles;
				const float fov = float(args.value("fov").toDouble());
				if (!ReadPoint(args.value("position"), position) || !ReadPoint(args.value("angles"), angles) || !(fov >= 10.f && fov <= 120.f))
					return Error("invalid_view", "Provide XYZ position, XYZ degrees and field of view (10 to 120 degrees).");
				if (viewport->GetCameraObject())
					return Error("bound_camera", "Use the free Perspective camera.");
				const auto size = args.value("resolution").toArray();
				if (size.size() == 2)
				{
					const int w = size.at(0).toInt(), h = size.at(1).toInt();
					if (w < 160 || h < 90 || w > 4096 || h > 2160)
						return Error("invalid_view", "Invalid preview resolution.");
					int oldW, oldH;
					viewport->GetResolution(oldW, oldH);
					if (oldW != w || oldH != h)
						viewport->SetResolution(w, h);
					if (args.value("window_size").toBool())
						viewport->SetResolutionMode(CViewport::Window);
				}
				Matrix34 tm;
				tm.SetRotationXYZ(Ang3(angles.x, angles.y, angles.z) * DEG2RAD(1.f), position);
				gViewportPreferences.defaultFOV = DEG2RAD(fov);
				viewport->SetFOV(DEG2RAD(fov));
				viewport->SetViewTM(tm);
				ResetFrame();
			}
			// Only request a redraw while waiting for the camera we just changed.
			// The editor normally stops submitting viewports after losing focus.
			if (!m_firstFramePresented && !m_redrawScheduled)
			{
				m_redrawScheduled = true;
				const int frame = editor->GetRenderer()->GetFrameID(false);
				QTimer::singleShot(75, this, [this, frame]() {
					m_redrawScheduled = false;
					if (!m_documentOpened || m_firstFramePresented || QApplication::activeModalWidget()
					    || !IsLevelDocumentReady() || GetIEditor()->IsInGameMode()
					    || GetIEditor()->GetRenderer()->GetFrameID(false) != frame)
						return;
					UpdateViewportProbe();
					if (m_pObservedViewport)
						m_pObservedViewport->Update();
				});
			}
			auto result = Camera(*viewport);
			result["review_light"] = m_strength;
			return Ok(result);
		}
		const bool model = method == "import_model" || method == "place_model" || method == "model_asset"
			|| method == "save_model_layer" || method == "animation_info" || method == "control_animation"
			|| method == "refresh_model_skin";
		if (!model && method != "import_cabin" && method != "place_cabin" && method != "cabin_asset" && method != "save_cabin_layer")
			return Error("unknown_method", "Unknown Sandbox MCP method.");

		const QString name = args.value("asset_id").toString();
		if (model ? !SandboxModel::ValidId(name) : !ValidName(name))
			return Error("invalid_id", model ? "Expected a model_ asset ID." : "Expected a generated cabin asset ID.");
		const auto kind = args.value("kind").toString();
		if (model && kind != "mesh" && kind != "character")
			return Error("invalid_kind", "Specify mesh or character.");
		const bool character = model && kind == "character";
		const QString relative = Stem(name);
		const QString geometry = relative + (character ? ".chr" : ".cgf");
		auto* project = editor->GetProjectManager();
		const QDir root(QString::fromUtf8(project->GetCurrentAssetDirectoryAbsolute()));
		const QString target = root.filePath(relative);
		auto* existing = assets->FindAssetForMetadata((geometry + ".cryasset").toUtf8().constData());
		if (method == "model_asset")
			return Ok(SandboxModel::Asset(root, name, character, existing));
		if (method == "cabin_asset")
		{
			if (!existing)
				return Ok({ { "exists", false } });
			QJsonObject info{ { "exists", true }, { "asset_guid", Guid(existing->GetGUID()) }, { "geometry", geometry },
			                  { "source", QString::fromUtf8(existing->GetSourceFile().c_str()) }, { "mesh_hash", Hash(ReadFile(target + ".cgf")) } };
			auto* preview = objects->FindObject(name.toUtf8().constData());
			if (preview && preview->GetIStatObj())
				info["openings"] = MeasureOpenings(*preview->GetIStatObj());
			return Ok(info);
		}
		if (args.value("level").toString() != EditorState()["level"].toObject()["path"].toString())
			return Error("level_changed", "The preview was prepared for a different level.");
		if (assets->IsScanning() || m_pending.valid())
			return Error("editor_busy", "Wait for the current asset operation to finish.");

		const QString expected = args.value("asset_guid").toString();
		if ((existing && (expected != Guid(existing->GetGUID()) || existing->IsModified())) || (!existing && !expected.isEmpty()))
			return Error("asset_conflict", "Generated asset identity or editor state changed.");
		if (model && method != "import_model")
		{
			if (!existing || !existing->GetFilesCount() || stricmp(existing->GetFile(0), geometry.toUtf8().constData()))
				return Error("asset_missing", "Import the model first.");
			if (QApplication::activeModalWidget())
				return Error("editor_busy", "Dismiss the editor dialog first.");
			const auto result = SandboxModel::Request(root, name, character, method, args);
			if (result.contains("error"))
				return Error("model_error", result.value("error").toString());
			if (method == "place_model" || method == "control_animation" || method == "refresh_model_skin")
			{
				ResetFrame();
				UpdateViewportProbe();
				EditorMfcFree::RequestEditorTick();
			}
			return Ok(result);
		}
		if (method == "save_cabin_layer")
		{
			auto* cabin = objects->FindObject(name.toUtf8().constData());
			if (!existing || !cabin || Guid(cabin->GetId()) != args.value("object_guid").toString()
			    || !cabin->GetLayer() || cabin->GetLayer()->GetFullName() != "AI_Generated"
			    || !cabin->GetIStatObj() || geometry.compare(QString::fromUtf8(cabin->GetIStatObj()->GetFilePath()), Qt::CaseInsensitive)
			    || !EditorMfcFree::SaveNewObjectLayer(cabin))
				return Error("layer_conflict", "Can only create a new AI_Generated layer containing this one cabin.");
			return Ok({ { "layer", QString::fromUtf8(cabin->GetLayer()->GetLayerFilepath().c_str()) } });
		}
		if (method == "place_cabin")
		{
			if (!existing || existing->GetFilesCount() == 0 || stricmp(existing->GetFile(0), geometry.toUtf8().constData()))
				return Error("asset_missing", "Import the generated mesh first.");
			auto* reference = objects->FindObject(args.value("reference").toString().toUtf8().constData());
			if (!reference || Guid(reference->GetId()) != args.value("reference_guid").toString())
				return Error("reference_changed", "The reference object changed.");
			if (objects->FindObject(name.toUtf8().constData()))
				return Error("name_conflict", "An object with this name already exists.");
			_smart_ptr<IStatObj> mesh = gEnv->p3DEngine->LoadStatObj(geometry.toUtf8().constData(), nullptr, nullptr, false);
			if (!mesh || mesh->IsDefaultObject())
				return Error("mesh_load_failed", "The imported CGF could not be loaded.");
			Matrix34 tm;
			if (!FindPlacement(*reference, *mesh, tm))
				return Error("no_space", QString("Check the current and saved cameras, nearby terrain, obstacles and mesh size %1 x %2 x %3.")
					.arg(mesh->GetBoxMax().x - mesh->GetBoxMin().x).arg(mesh->GetBoxMax().y - mesh->GetBoxMin().y).arg(mesh->GetBoxMax().z - mesh->GetBoxMin().z));
			CUndo undo("Place generated cabin");
			auto* cabin = EditorMfcFree::CreateBrushOnLayer("AI_Generated", name.toUtf8().constData(), geometry.toUtf8().constData(), tm);
			if (!cabin)
			{
				undo.Cancel();
				return Error("placement_failed", "Failed to create a Brush on AI_Generated.");
			}
			ResetFrame();
			return Ok(Describe(*cabin));
		}

		const QString job = args.value("job").toString();
		if (!QRegularExpression("\\A[a-f0-9]{32}\\z").match(job).hasMatch())
			return Error("invalid_job", "Invalid staging ID.");
		if (job == m_job)
			return name == m_jobAsset && character == m_jobCharacter ? m_jobReply : Error("invalid_job", "This job belongs to another import.");
		if (model && existing)
			return Error("asset_conflict", "Choose a new model ID. Existing assets cannot be replaced.");
		const QDir projectRoot(QString::fromUtf8(project->GetCurrentProjectDirectoryAbsolute()));
		const QString source = projectRoot.filePath("Builds/SandboxMCP/" + job + "/" + name + ".fbx");
		if (!Contained(projectRoot, source) || !ReadFile(source).startsWith("Kaydara FBX Binary"))
			return Error("invalid_source", "Expected a staged binary FBX in this project.");
		if (!existing)
		{
			const QString folder = root.filePath(Directory(name));
			if (QFileInfo::exists(folder) || !root.mkpath(Directory(name)) || !Contained(root, folder))
				return Error("folder_conflict", "Choose a new asset ID. Output directory must be new and inside the asset root.");
		}
		else if (!Contained(root, target + ".fbx") || !Contained(root, target + ".cgf") || !Contained(root, target + ".cgf.cryasset")
		         || stricmp(existing->GetSourceFile(), (relative + ".fbx").toUtf8().constData())
		         || !existing->GetFilesCount() || stricmp(existing->GetFile(0), geometry.toUtf8().constData())
		         || Hash(ReadFile(target + ".cgf")) != args.value("mesh_hash").toString())
			return Error("asset_conflict", "The generated mesh changed or points outside the managed directory.");
		CAssetImporter* importer = assets->GetAssetImporter("fbx", character ? "Skeleton" : "Mesh");
		if (!importer)
			return Error("importer_missing", "Load the FBX Mesh importer.");
		m_job = job;
		m_jobAsset = name;
		m_jobCharacter = character;
		m_jobReply = Ok({ { "job", job }, { "phase", "importing" } });
		m_jobLevel = m_sceneGeneration;
		CAssetPtr asset = existing;
		m_pending = ThreadingUtils::AsyncQueue([importer, name, source, target, asset, character] {
			return SandboxCabin::Import(importer, name, source, target, asset, character);
		});
		return m_jobReply;
	}

	void PollImport()
	{
		using namespace SandboxCabin;
		if (!m_pending.valid() || m_pending.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
			return;
		auto result = m_pending.get();
		auto* assets = GetIEditor()->GetAssetManager();
		assets->MergeAssets(std::move(result.assets));
		if (!result.error.isEmpty() || m_jobLevel != m_sceneGeneration)
		{
			m_jobReply = Error("import_failed", result.error.isEmpty() ? "Level changed during import." : result.error);
			return;
		}
		const QString geometry = Stem(m_jobAsset) + (m_jobCharacter ? ".chr" : ".cgf");
		auto* asset = assets->FindAssetForMetadata((geometry + ".cryasset").toUtf8().constData());
		if (!asset)
		{
			m_jobReply = Error("mesh_missing", "No registered asset after import: " + geometry);
			return;
		}
		if (SandboxModel::ValidId(m_jobAsset))
		{
			const QDir root(QString::fromUtf8(GetIEditor()->GetProjectManager()->GetCurrentAssetDirectoryAbsolute()));
			auto info = SandboxModel::Asset(root, m_jobAsset, m_jobCharacter, asset);
			info["job"] = m_job;
			info["phase"] = info["complete"].toBool() ? "ready" : "incomplete";
			ResetFrame();
			m_jobReply = Ok(info);
			return;
		}
		auto* object = GetIEditor()->GetObjectManager()->FindObject(m_jobAsset.toUtf8().constData());
		if (object && object->GetIStatObj() && !geometry.compare(QString::fromUtf8(object->GetIStatObj()->GetFilePath()), Qt::CaseInsensitive))
		{
			object->GetIStatObj()->Refresh(FRO_GEOMETRY);
			object->InvalidateGeometryFile(geometry.toUtf8().constData());
		}
		ResetFrame();
		m_jobReply = Ok({ { "phase", "ready" }, { "job", m_job }, { "asset_guid", Guid(asset->GetGUID()) }, { "geometry", geometry } });
	}

	void ClearReviewLight()
	{
		++m_lightSerial;
		if (m_reviewLight && gEnv && gEnv->p3DEngine)
			gEnv->p3DEngine->DeleteRenderNode(m_reviewLight);
		m_reviewLight = nullptr;
		m_strength = 0;
	}

	ILightSource* m_reviewLight = nullptr;
	float m_strength = 0;
	uint64 m_lightSerial = 0;
	std::future<SandboxCabin::SResult> m_pending;
	QString m_job, m_jobAsset;
	bool m_jobCharacter = false;
	QJsonObject m_jobReply;
	uint64 m_sceneGeneration = 0, m_jobLevel = 0, m_editorTick = 0;

	QLocalServer m_server;
	_smart_ptr<CLevelFrameProbe> m_frameProbe;
	CViewport* m_pObservedViewport = nullptr;
	bool m_documentOpened;
	bool m_firstFramePresented = false;
	bool m_redrawScheduled = false;
	bool m_servicingRequest = false;
};
}

REGISTER_PLUGIN(CSandboxMCPBridge);

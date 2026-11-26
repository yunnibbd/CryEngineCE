#include "StdAfx.h"
#include "CryFairyGuiSystem.h"
#include "CryRenderSurface.h"

#include "CryEnvironment.h"

#include "../Format/OwnedBuffer.h"
#include "../Format/PackageParser.h"
#include "../Runtime/Controls/GRoot.h"
#include "../Runtime/Controls/GGraph.h"
#include "../Runtime/Controls/GLoader.h"
#include "../Runtime/Controls/GTextField.h"
#include "../Runtime/Controls/GList.h"
#include "../Runtime/Controls/GTree.h"
#include "../Runtime/Controls/GTreeNode.h"
#include "../Runtime/Display/Stage.h"
#include "../Runtime/Foundation/UIContext.h"
#include "../Runtime/Input/InputRouter.h"
#include "../Runtime/Package/ObjectFactory.h"
#include "../Runtime/Text/Utf8.h"

#include <CryRenderer/IRenderer.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <memory>

namespace Cry::FairyGUI
{
namespace
{
std::string NormalizeHotReloadPath(const char* path)
{
	std::string normalized = path != nullptr ? path : "";
	std::replace(normalized.begin(), normalized.end(), '\\', '/');
	std::transform(normalized.begin(), normalized.end(), normalized.begin(),
		[](unsigned char value) { return static_cast<char>(std::tolower(value)); });
	return normalized;
}
}

CCryFairyGuiSystem::CCryFairyGuiSystem()
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* pUiRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	m_fontReady = m_fontBackend.Initialize(m_fileSystem, pUiRenderer);
	FPlatformServices services;
	services.pFileSystem = &m_fileSystem;
	services.pTextureProvider = &m_textureProvider;
	services.pRenderer = &m_renderer;
	services.pClock = &m_clock;
	services.pAudioBackend = &m_audioBackend;
	services.pLocalization = &m_localizationProvider;
	services.pJobs = &m_jobDispatcher;
	services.pInputSource = &m_inputSource;
	// Keep the backend wired even when the renderer is initialized after this
	// plugin. EnsureFontBackend() activates it before the first rendered frame.
	services.pFontBackend = &m_fontBackend;
	m_pContext = std::make_unique<CUIContext>(services);
	m_asyncOwner = m_pContext->AsyncLoads().RegisterOwner();
	m_pObjectFactory = std::make_unique<CObjectFactory>(*m_pContext, m_packages);
	m_pStage = std::make_shared<CStage>();
	m_pRoot = std::make_unique<CGRoot>(*m_pContext, m_pStage);
	m_pInputRouter = std::make_unique<CInputRouter>(*m_pContext, *m_pStage, *m_pRoot);
	m_pDrawList = std::make_unique<CDrawList>();
	m_inputSource.SetPointerConsumer([this](const FPointerInput& input)
	{
		if (m_pInputRouter != nullptr)
		{
			m_pInputRouter->Queue(input);
		}
	});
	m_inputSource.SetKeyConsumer([this](const FKeyInput& input)
	{
		if (m_pInputRouter != nullptr) m_pInputRouter->Queue(input);
	});
	m_inputSource.SetTextConsumer([this](const FTextInput& input)
	{
		if (m_pInputRouter != nullptr) m_pInputRouter->Queue(input);
	});
	m_inputSource.SetImeConsumer([this](const FImeInput& input)
	{
		m_inputMethodBridge.Submit(input);
	});
	m_inputMethodBridge.SetConsumer([this](const FImeInput& input)
	{
		if (m_pInputRouter != nullptr) m_pInputRouter->Queue(input);
	});
	m_inputSource.Start();
	SetDesignResolution(m_designWidth, m_designHeight, m_scaleMode);
}

void CCryFairyGuiSystem::RefreshLocalization()
{
	if (!m_shuttingDown && m_pContext != nullptr)
		m_pContext->RefreshLocalization();
}

bool CCryFairyGuiSystem::SubmitPointerEvent(const SFairyGuiPointerEvent& event,
	SFairyGuiError* pError)
{
	if (m_shuttingDown || m_pInputRouter == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0,
			"FairyGUI is shutting down");
		return false;
	}
	if (!std::isfinite(event.screenX) || !std::isfinite(event.screenY)
		|| !std::isfinite(event.wheelDelta))
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"pointer coordinates and wheel delta must be finite");
		return false;
	}
	FPointerInput input;
	switch (event.type)
	{
	case EFairyGuiPointerEventType::Move: input.type = FPointerInput::EType::Move; break;
	case EFairyGuiPointerEventType::Down: input.type = FPointerInput::EType::Down; break;
	case EFairyGuiPointerEventType::Up: input.type = FPointerInput::EType::Up; break;
	case EFairyGuiPointerEventType::DoubleClick: input.type = FPointerInput::EType::DoubleClick; break;
	case EFairyGuiPointerEventType::Wheel: input.type = FPointerInput::EType::Wheel; break;
	case EFairyGuiPointerEventType::Cancel: input.type = FPointerInput::EType::Cancel; break;
	default:
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"pointer event type is invalid");
		return false;
	}
	input.pointerId = event.pointerId;
	input.screenPosition = { event.screenX, event.screenY };
	input.wheelDelta = event.wheelDelta;
	input.buttons = event.buttons;
	input.modifiers = event.modifiers;
	m_pInputRouter->Queue(input);
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

CCryFairyGuiSystem::~CCryFairyGuiSystem()
{
	Shutdown();
}

void CCryFairyGuiSystem::SetError(SFairyGuiError* pError, EFairyGuiErrorCode code,
	uint64_t offset, const char* message)
{
	if (pError == nullptr)
	{
		return;
	}
	pError->code = code;
	pError->offset = offset;
	std::snprintf(pError->message, sizeof(pError->message), "%s", message != nullptr ? message : "");
}

bool CCryFairyGuiSystem::LoadPackage(const char* path, SFairyGuiPackageHandle& outHandle,
	SFairyGuiError* pError)
{
	outHandle.Reset();
	if (m_shuttingDown)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0, "FairyGUI is shutting down");
		return false;
	}
	if (path == nullptr || path[0] == '\0')
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0, "package path is empty");
		return false;
	}
	const SFairyGuiPackageHandle existing = m_packages.FindByPath(path);
	if (m_packages.Resolve(existing) != nullptr)
	{
		outHandle = existing;
		TrackPackageForHotReload(path, outHandle);
		SetError(pError, EFairyGuiErrorCode::None, 0, "");
		return true;
	}

	std::vector<uint8_t> bytes;
	std::string readError;
	if (!m_fileSystem.ReadAllBytes(path, bytes, readError))
	{
		SetError(pError, readError == "file was not found" ? EFairyGuiErrorCode::FileNotFound
			: EFairyGuiErrorCode::ReadFailed, 0, readError.c_str());
		return false;
	}
	Format::FOwnedBuffer ownedBuffer(std::move(bytes));
	Format::FPackageParserOptions options;
	options.sourcePath = path;
	auto parsed = Format::CPackageParser::Parse(ownedBuffer, options);
	if (!parsed)
	{
		const EFairyGuiErrorCode code = parsed.Error().code == Format::EFuiErrorCode::UnsupportedVersion
			? EFairyGuiErrorCode::UnsupportedVersion
			: parsed.Error().code == Format::EFuiErrorCode::UnsupportedCompression
				? EFairyGuiErrorCode::UnsupportedCompression : EFairyGuiErrorCode::MalformedPackage;
		SetError(pError, code, parsed.Error().offset, parsed.Error().message.c_str());
		return false;
	}
	outHandle = m_packages.Add(path, parsed.TakeValue());
	if (!outHandle.IsValid())
	{
		SetError(pError, EFairyGuiErrorCode::MalformedPackage, 0, "package ID, name, or path is already registered");
		return false;
	}
	TrackPackageForHotReload(path, outHandle);
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::LoadPackageAsync(const char* path, FFairyGuiPackageLoadCallback callback,
	void* pUserData, SFairyGuiRequestHandle& outRequest, SFairyGuiError* pError)
{
	outRequest.Reset();
	if (m_shuttingDown || m_pContext == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0, "FairyGUI is shutting down");
		return false;
	}
	if (path == nullptr || path[0] == '\0' || callback == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			callback == nullptr ? "package callback is null" : "package path is empty");
		return false;
	}
	struct FAsyncPackageResult
	{
		std::string path;
		Format::FPackageData package;
		Format::FFuiError error;
		SFairyGuiRequestHandle publicRequest;
	};
	const std::shared_ptr<FAsyncPackageResult> result = std::make_shared<FAsyncPackageResult>();
	result->path = path;
	const FResourceRequestHandle request = m_pContext->AsyncLoads().Queue(m_asyncOwner,
		[this, result](std::string& outError)
		{
			std::vector<uint8_t> bytes;
			if (!m_fileSystem.ReadAllBytes(result->path.c_str(), bytes, outError)) return false;
			Format::FOwnedBuffer ownedBuffer(std::move(bytes));
			Format::FPackageParserOptions options;
			options.sourcePath = result->path;
			auto parsed = Format::CPackageParser::Parse(ownedBuffer, options);
			if (!parsed)
			{
				result->error = parsed.Error();
				outError = result->error.message;
				return false;
			}
			result->package = parsed.TakeValue();
			return true;
		},
		[this, result, callback, pUserData](EResourceState state, const std::string& error)
		{
			SFairyGuiPackageHandle package;
			SFairyGuiError publicError;
			if (state == EResourceState::Ready)
			{
				package = m_packages.Add(result->path, std::move(result->package));
				if (!package.IsValid())
					SetError(&publicError, EFairyGuiErrorCode::MalformedPackage, 0,
						"package ID, name, or path is already registered");
				else
					TrackPackageForHotReload(result->path, package);
			}
			else if (result->error.code != Format::EFuiErrorCode::None)
			{
				const EFairyGuiErrorCode code = result->error.code == Format::EFuiErrorCode::UnsupportedVersion
					? EFairyGuiErrorCode::UnsupportedVersion
					: result->error.code == Format::EFuiErrorCode::UnsupportedCompression
						? EFairyGuiErrorCode::UnsupportedCompression : EFairyGuiErrorCode::MalformedPackage;
				SetError(&publicError, code, result->error.offset, result->error.message.c_str());
			}
			else
			{
				SetError(&publicError, error == "file was not found" ? EFairyGuiErrorCode::FileNotFound
					: EFairyGuiErrorCode::ReadFailed, 0, error.c_str());
			}
			callback(pUserData, result->publicRequest, package, publicError);
			if (m_pContext != nullptr)
				m_pContext->AsyncLoads().ReleaseRequest({ result->publicRequest.index,
					result->publicRequest.generation });
		});
	if (!request.IsValid())
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"asynchronous job dispatch is unavailable");
		return false;
	}
	outRequest = { request.index, request.generation };
	result->publicRequest = outRequest;
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::ReloadPackage(SFairyGuiPackageHandle package,
	SFairyGuiError* pError)
{
	if (m_shuttingDown)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0,
			"FairyGUI is shutting down");
		return false;
	}
	CUIPackage* const pExisting = m_packages.Resolve(package);
	if (pExisting == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::PackageNotFound, 0,
			"package handle is invalid");
		return false;
	}
	const std::string path = pExisting->Path();
	std::vector<uint8_t> bytes;
	std::string readError;
	if (!m_fileSystem.ReadAllBytes(path.c_str(), bytes, readError))
	{
		SetError(pError, readError == "file was not found" ? EFairyGuiErrorCode::FileNotFound
			: EFairyGuiErrorCode::ReadFailed, 0, readError.c_str());
		return false;
	}
	Format::FOwnedBuffer ownedBuffer(std::move(bytes));
	Format::FPackageParserOptions options;
	options.sourcePath = path;
	auto parsed = Format::CPackageParser::Parse(ownedBuffer, options);
	if (!parsed)
	{
		const EFairyGuiErrorCode code = parsed.Error().code == Format::EFuiErrorCode::UnsupportedVersion
			? EFairyGuiErrorCode::UnsupportedVersion
			: parsed.Error().code == Format::EFuiErrorCode::UnsupportedCompression
				? EFairyGuiErrorCode::UnsupportedCompression : EFairyGuiErrorCode::MalformedPackage;
		SetError(pError, code, parsed.Error().offset, parsed.Error().message.c_str());
		return false;
	}
	if (!m_packages.Replace(package, parsed.TakeValue()))
	{
		SetError(pError, EFairyGuiErrorCode::MalformedPackage, 0,
			"reloaded package ID or name differs from the loaded package");
		return false;
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	CryLogAlways("[FairyGUI] Reloaded package '%s'", path.c_str());
	return true;
}

void CCryFairyGuiSystem::CancelRequest(SFairyGuiRequestHandle request)
{
	if (m_pContext != nullptr)
		m_pContext->AsyncLoads().Cancel({ request.index, request.generation });
}

void CCryFairyGuiSystem::UnloadPackage(SFairyGuiPackageHandle package)
{
	if (const CUIPackage* const pPackage = m_packages.Resolve(package))
	{
		std::lock_guard<std::mutex> lock(m_hotReloadMutex);
		m_hotReloadPackages.erase(NormalizeHotReloadPath(pPackage->Path().c_str()));
	}
	m_packages.Remove(package);
}

void CCryFairyGuiSystem::TrackPackageForHotReload(const std::string& path,
	SFairyGuiPackageHandle package)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (!package.IsValid() || pEnv == nullptr || !pEnv->IsEditing()
		|| pEnv->pFileChangeMonitor == nullptr)
	{
		return;
	}
	const std::string normalized = NormalizeHotReloadPath(path.c_str());
	bool registerPath = false;
	{
		std::lock_guard<std::mutex> lock(m_hotReloadMutex);
		m_hotReloadPackages[normalized] = package;
		registerPath = m_registeredHotReloadPaths.insert(normalized).second;
	}
	if (registerPath && !pEnv->pFileChangeMonitor->RegisterListener(this, path.c_str()))
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
			"[FairyGUI] Could not monitor package for hot reload: '%s'", path.c_str());
	}
}

void CCryFairyGuiSystem::OnFileChange(const char* filename, EChangeType type)
{
	if (type != eChangeType_Created && type != eChangeType_Modified
		&& type != eChangeType_RenamedNewName)
	{
		return;
	}
	std::lock_guard<std::mutex> lock(m_hotReloadMutex);
	const auto found = m_hotReloadPackages.find(NormalizeHotReloadPath(filename));
	if (found == m_hotReloadPackages.end()) return;
	if (std::find(m_pendingHotReloads.begin(), m_pendingHotReloads.end(), found->second)
		== m_pendingHotReloads.end())
	{
		m_pendingHotReloads.push_back(found->second);
	}
}

void CCryFairyGuiSystem::ProcessPendingHotReloads()
{
	std::vector<SFairyGuiPackageHandle> pending;
	{
		std::lock_guard<std::mutex> lock(m_hotReloadMutex);
		pending.swap(m_pendingHotReloads);
	}
	for (const SFairyGuiPackageHandle package : pending)
	{
		SFairyGuiError error;
		if (!ReloadPackage(package, &error))
		{
			CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
				"[FairyGUI] Package hot reload failed at byte %llu: %s",
				static_cast<unsigned long long>(error.offset), error.message);
		}
	}
}

bool CCryFairyGuiSystem::CreateObject(SFairyGuiPackageHandle package, const char* resourceName,
	SFairyGuiObjectHandle& outObject, SFairyGuiError* pError)
{
	outObject.Reset();
	if (m_shuttingDown)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0, "FairyGUI is shutting down");
		return false;
	}
	CUIPackage* pPackage = m_packages.Resolve(package);
	if (pPackage == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::PackageNotFound, 0, "package handle is invalid");
		return false;
	}
	if (resourceName == nullptr || resourceName[0] == '\0')
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0, "resource name is empty");
		return false;
	}
	auto created = m_pObjectFactory->Create(*pPackage, resourceName);
	if (!created)
	{
		const EFairyGuiErrorCode code = created.Error().code == Format::EFuiErrorCode::MissingReference
			? EFairyGuiErrorCode::ResourceNotFound
			: created.Error().code == Format::EFuiErrorCode::UnsupportedItemType
				? EFairyGuiErrorCode::CapabilityUnavailable
				: EFairyGuiErrorCode::MalformedPackage;
		SetError(pError, code,
			created.Error().offset, created.Error().message.c_str());
		return false;
	}
	std::unique_ptr<CGObject> object = created.TakeValue();
	outObject = object->GetHandle();
	// Dispose() invalidates a public object immediately, while ownership is
	// reclaimed at the next update boundary. CreateObject is also a public
	// switching boundary, so reclaim disposed roots here before appending a new
	// top-level object in the same frame.
	m_pRoot->CollectDisposedChildren();
	if (!m_pRoot->AddChild(std::move(object)))
	{
		outObject.Reset();
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0, "object could not be attached to GRoot");
		return false;
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

SFairyGuiObjectHandle CCryFairyGuiSystem::GetRoot() const
{
	return m_pRoot != nullptr ? m_pRoot->GetHandle() : SFairyGuiObjectHandle{};
}

IFairyGuiObject* CCryFairyGuiSystem::ResolveObject(SFairyGuiObjectHandle handle)
{
	return m_pContext != nullptr ? m_pContext->Objects().ResolveAs<IFairyGuiObject>(handle) : nullptr;
}

bool CCryFairyGuiSystem::ReparentObject(SFairyGuiObjectHandle objectHandle,
	SFairyGuiObjectHandle newParentHandle, SFairyGuiError* pError)
{
	CGObject* const pObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(objectHandle) : nullptr;
	CGObject* const pParentObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(newParentHandle) : nullptr;
	CGComponent* const pNewParent = pParentObject != nullptr
		&& (pParentObject->Type() == EObjectType::Component
			|| pParentObject->Type() == EObjectType::Button
			|| pParentObject->Type() == EObjectType::Label
			|| pParentObject->Type() == EObjectType::ComboBox
			|| pParentObject->Type() == EObjectType::List
			|| pParentObject->Type() == EObjectType::Tree)
		? static_cast<CGComponent*>(pParentObject) : nullptr;
	if (pObject == nullptr || pNewParent == nullptr || pObject->IsDisposed()
		|| pNewParent->IsDisposed() || pObject == pNewParent)
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"object or new parent handle is invalid");
		return false;
	}
	for (CGComponent* pAncestor = pNewParent; pAncestor != nullptr;
		pAncestor = pAncestor->Parent())
	{
		if (pAncestor == pObject)
		{
			SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
				"reparenting would create a component cycle");
			return false;
		}
	}
	CGComponent* const pOldParent = pObject->Parent();
	if (pOldParent == pNewParent)
	{
		SetError(pError, EFairyGuiErrorCode::None, 0, "");
		return true;
	}
	if (pOldParent == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"object is not owned by a component");
		return false;
	}
	std::unique_ptr<CGObject> object = pOldParent->RemoveChild(pObject);
	if (!object)
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"object could not be detached from its current parent");
		return false;
	}
	if (!pNewParent->AddChild(std::move(object)))
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"object could not be attached to the new parent");
		return false;
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::CreateRectangle(SFairyGuiObjectHandle parentHandle,
	SFairyGuiObjectHandle insertBeforeHandle, float x, float y, float width, float height,
	float lineWidth, uint32_t lineColorRgba, uint32_t fillColorRgba,
	SFairyGuiObjectHandle& outObject, SFairyGuiError* pError)
{
	outObject.Reset();
	CGObject* const pParentObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(parentHandle) : nullptr;
	CGComponent* const pParent = pParentObject != nullptr
		&& (pParentObject->Type() == EObjectType::Component
			|| pParentObject->Type() == EObjectType::Button
			|| pParentObject->Type() == EObjectType::Label
			|| pParentObject->Type() == EObjectType::ComboBox
			|| pParentObject->Type() == EObjectType::List
			|| pParentObject->Type() == EObjectType::Tree)
		? static_cast<CGComponent*>(pParentObject) : nullptr;
	if (pParent == nullptr || pParent->IsDisposed() || !std::isfinite(x)
		|| !std::isfinite(y) || !std::isfinite(width) || !std::isfinite(height)
		|| !std::isfinite(lineWidth) || width < 0.0f || height < 0.0f
		|| lineWidth < 0.0f)
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"rectangle parent or geometry is invalid");
		return false;
	}

	// Dispose() detaches a public object from the display tree immediately, but
	// its owning component keeps the unique_ptr until a collection boundary.
	// Public primitive creation is also a switching boundary (just like
	// CreateObject above), so stale disposed children must not contribute to the
	// insertion index used by the display container.
	pParent->CollectDisposedChildren();
	size_t insertIndex = pParent->ChildCount();
	if (insertBeforeHandle.IsValid())
	{
		CGObject* const pBefore = m_pContext->Objects().ResolveAs<CGObject>(insertBeforeHandle);
		const int32_t childIndex = pBefore != nullptr && pBefore->Parent() == pParent
			? pParent->ChildIndex(pBefore) : -1;
		if (childIndex < 0)
		{
			SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
				"insertBefore is not a direct child of the rectangle parent");
			return false;
		}
		insertIndex = static_cast<size_t>(childIndex);
	}

	auto decodeColor = [](uint32_t color)
	{
		return FColor{ ((color >> 24) & 0xffu) / 255.0f,
			((color >> 16) & 0xffu) / 255.0f,
			((color >> 8) & 0xffu) / 255.0f,
			(color & 0xffu) / 255.0f };
	};
	auto rectangle = std::make_unique<CGGraph>(*m_pContext);
	rectangle->SetPosition(x, y);
	rectangle->SetSize(width, height);
	rectangle->ShapeNode()->SetShape(1, lineWidth,
		decodeColor(lineColorRgba), decodeColor(fillColorRgba));
	outObject = rectangle->GetHandle();
	if (!pParent->AddChildAt(std::move(rectangle), insertIndex))
	{
		outObject.Reset();
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"rectangle could not be attached to its parent");
		return false;
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::CreateText(SFairyGuiObjectHandle parentHandle,
	float x, float y, float width, float height, const char* text, float fontSize,
	uint32_t colorRgba, uint8_t horizontalAlign, uint8_t verticalAlign, bool bold,
	bool singleLine,
	SFairyGuiObjectHandle& outObject, SFairyGuiError* pError)
{
	outObject.Reset();
	CGObject* const pParentObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(parentHandle) : nullptr;
	CGComponent* const pParent = pParentObject != nullptr
		&& (pParentObject->Type() == EObjectType::Component
			|| pParentObject->Type() == EObjectType::Button
			|| pParentObject->Type() == EObjectType::Label
			|| pParentObject->Type() == EObjectType::ComboBox
			|| pParentObject->Type() == EObjectType::List
			|| pParentObject->Type() == EObjectType::Tree)
		? static_cast<CGComponent*>(pParentObject) : nullptr;
	if (pParent == nullptr || pParent->IsDisposed() || text == nullptr
		|| !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(width)
		|| !std::isfinite(height) || !std::isfinite(fontSize)
		|| width < 0.0f || height < 0.0f || fontSize <= 0.0f
		|| horizontalAlign > 2 || verticalAlign > 2)
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"text parent, geometry or format is invalid");
		return false;
	}

	auto decodeColor = [](uint32_t color)
	{
		return FColor{ ((color >> 24) & 0xffu) / 255.0f,
			((color >> 16) & 0xffu) / 255.0f,
			((color >> 8) & 0xffu) / 255.0f,
			(color & 0xffu) / 255.0f };
	};
	auto textObject = std::make_unique<CGTextField>(*m_pContext);
	textObject->SetPosition(x, y);
	textObject->SetSize(width, height);
	textObject->SetTextFormat({}, fontSize, decodeColor(colorRgba),
		horizontalAlign, verticalAlign, 0.0f, 0.0f,
		bold, false, false, singleLine);
	textObject->SetText(text);
	textObject->SetTouchable(false);
	outObject = textObject->GetHandle();
	// Keep primitive creation consistent with CreateObject/CreateRectangle when
	// a caller replaces a screen in the same update tick.
	pParent->CollectDisposedChildren();
	if (!pParent->AddChild(std::move(textObject)))
	{
		outObject.Reset();
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"text object could not be attached to its parent");
		return false;
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::CreateImage(SFairyGuiObjectHandle parentHandle,
	float x, float y, float width, float height, const char* texturePath,
	uint8_t fillMode, float alpha, SFairyGuiObjectHandle& outObject,
	SFairyGuiError* pError)
{
	outObject.Reset();
	CGObject* const pParentObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(parentHandle) : nullptr;
	CGComponent* const pParent = pParentObject != nullptr
		&& (pParentObject->Type() == EObjectType::Component
			|| pParentObject->Type() == EObjectType::Button
			|| pParentObject->Type() == EObjectType::Label
			|| pParentObject->Type() == EObjectType::ComboBox
			|| pParentObject->Type() == EObjectType::List
			|| pParentObject->Type() == EObjectType::Tree)
		? static_cast<CGComponent*>(pParentObject) : nullptr;
	if (pParent == nullptr || pParent->IsDisposed() || texturePath == nullptr
		|| texturePath[0] == '\0' || !std::isfinite(x) || !std::isfinite(y)
		|| !std::isfinite(width) || !std::isfinite(height) || !std::isfinite(alpha)
		|| width < 0.0f || height < 0.0f
		|| fillMode > static_cast<uint8_t>(ELoaderFillType::ScaleNoBorder))
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"image parent, path, geometry or fill mode is invalid");
		return false;
	}

	auto image = std::make_unique<CGLoader>(*m_pContext);
	image->SetPackageRegistry(&m_packages);
	image->SetPosition(x, y);
	image->SetSize(width, height);
	image->SetFillMode(fillMode);
	image->SetAlpha(std::max(0.0f, std::min(alpha, 1.0f)));
	image->SetTouchable(false);
	if (!image->SetTexturePath(texturePath))
	{
		SetError(pError, EFairyGuiErrorCode::ResourceNotFound, 0,
			"image texture could not be loaded through CryPak");
		return false;
	}

	outObject = image->GetHandle();
	pParent->CollectDisposedChildren();
	if (!pParent->AddChild(std::move(image)))
	{
		outObject.Reset();
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"image object could not be attached to its parent");
		return false;
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::ConfigureList(SFairyGuiObjectHandle listHandle,
	uint32_t itemCount, bool virtualList, FFairyGuiListItemProvider provider,
	FFairyGuiListItemRenderer renderer, void* pUserData, SFairyGuiError* pError)
{
	CGObject* const pObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(listHandle) : nullptr;
	CGList* const pList = pObject != nullptr
		&& (pObject->Type() == EObjectType::List || pObject->Type() == EObjectType::Tree)
		? static_cast<CGList*>(pObject) : nullptr;
	if (pList == nullptr || pList->IsDisposed())
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"list handle is invalid or does not reference a GList");
		return false;
	}
	const std::shared_ptr<CUIPackage> package = pList->PackageOwner();
	const std::string defaultUrl = pList->DefaultItemUrl();
	if (package == nullptr || defaultUrl.empty())
	{
		SetError(pError, EFairyGuiErrorCode::ResourceNotFound, 0,
			"list has no authored default item template");
		return false;
	}

	auto resolveItemUrl = [defaultUrl, provider, pUserData](size_t index)
	{
		const char* const pProvided = provider != nullptr
			? provider(static_cast<uint32_t>(index), pUserData) : nullptr;
		return pProvided != nullptr && *pProvided != '\0'
			? pProvided : defaultUrl;
	};
	auto createItem = [this, package, resolveItemUrl](size_t index)
		-> std::unique_ptr<CGObject>
	{
		const std::string url = resolveItemUrl(index);
		auto created = m_pObjectFactory->CreateFromUrl(*package, url.c_str());
		return created ? created.TakeValue() : std::unique_ptr<CGObject>{};
	};
	auto resolveResourceKey = [this, package, resolveItemUrl](size_t index)
	{
		const std::string url = resolveItemUrl(index);
		std::string canonicalUrl;
		return m_pObjectFactory->CanonicalizeUrl(*package, url.c_str(), canonicalUrl)
			? canonicalUrl : url;
	};
	auto renderItem = [renderer, pUserData](size_t index, CGObject& item)
	{
		if (renderer != nullptr)
			renderer(static_cast<uint32_t>(index), &item, pUserData);
	};

	if (virtualList)
	{
		std::unique_ptr<CGObject> probe = createItem(0);
		if (!probe)
		{
			SetError(pError, EFairyGuiErrorCode::ResourceNotFound, 0,
				"list item template could not be constructed");
			return false;
		}
		const float extent = pList->IsHorizontalLayout()
			? probe->Size().x : probe->Size().y;
		probe.reset();
		if (!pList->EnableVirtual(itemCount, extent, std::move(createItem),
			std::move(renderItem), std::move(resolveResourceKey)))
		{
			SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
				"authored list layout does not support virtualization");
			return false;
		}
	}
	else
	{
		pList->DisableVirtual();
		while (pList->ChildCount() > itemCount)
		{
			std::unique_ptr<CGObject> removed = pList->RemoveChild(
				pList->ChildAt(pList->ChildCount() - 1));
		}
		while (pList->ChildCount() < itemCount)
		{
			std::unique_ptr<CGObject> item = createItem(pList->ChildCount());
			if (!item || !pList->AddChild(std::move(item)))
			{
				SetError(pError, EFairyGuiErrorCode::ResourceNotFound, 0,
					"list item template could not be constructed");
				return false;
			}
		}
		for (size_t index = 0; index < pList->ChildCount(); ++index)
		{
			if (CGObject* const pItem = pList->ChildAt(index))
				renderItem(index, *pItem);
		}
		pList->LayoutItems();
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::SetListItemCount(SFairyGuiObjectHandle listHandle,
	uint32_t itemCount, SFairyGuiError* pError)
{
	CGObject* const pObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(listHandle) : nullptr;
	CGList* const pList = pObject != nullptr
		&& (pObject->Type() == EObjectType::List || pObject->Type() == EObjectType::Tree)
		? static_cast<CGList*>(pObject) : nullptr;
	if (pList == nullptr || pList->IsDisposed())
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"list handle is invalid or does not reference a GList");
		return false;
	}
	if (!pList->IsVirtual())
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"dynamic item count is only available after virtual list configuration");
		return false;
	}
	pList->SetVirtualItemCount(itemCount);
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

bool CCryFairyGuiSystem::ConfigureTree(SFairyGuiObjectHandle treeHandle,
	const SFairyGuiTreeNodeDesc* pNodes, uint32_t nodeCount, SFairyGuiError* pError)
{
	CGObject* const pObject = m_pContext != nullptr
		? m_pContext->Objects().ResolveAs<CGObject>(treeHandle) : nullptr;
	CGTree* const pTree = pObject != nullptr && pObject->Type() == EObjectType::Tree
		? static_cast<CGTree*>(pObject) : nullptr;
	if (pTree == nullptr || pTree->IsDisposed() || (nodeCount != 0 && pNodes == nullptr))
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"tree handle or node descriptor array is invalid");
		return false;
	}
	const std::shared_ptr<CUIPackage> package = pTree->PackageOwner();
	if (package == nullptr || pTree->DefaultItemUrl().empty())
	{
		SetError(pError, EFairyGuiErrorCode::ResourceNotFound, 0,
			"tree has no authored default item template");
		return false;
	}
	std::vector<CGTreeNode*> nodes;
	nodes.reserve(nodeCount);
	for (uint32_t index = 0; index < nodeCount; ++index)
	{
		const SFairyGuiTreeNodeDesc& desc = pNodes[index];
		CGTreeNode* pParent = &pTree->RootNode();
		if (desc.parentIndex >= 0)
		{
			if (static_cast<uint32_t>(desc.parentIndex) >= index
				|| static_cast<size_t>(desc.parentIndex) >= nodes.size()
				|| nodes[static_cast<size_t>(desc.parentIndex)] == nullptr
				|| !nodes[static_cast<size_t>(desc.parentIndex)]->IsFolder())
			{
				SetError(pError, EFairyGuiErrorCode::InvalidArgument, index,
					"tree parentIndex must reference a previous folder node");
				return false;
			}
			pParent = nodes[static_cast<size_t>(desc.parentIndex)];
		}
		auto created = m_pObjectFactory->CreateFromUrl(*package,
			pTree->DefaultItemUrl().c_str());
		if (!created)
		{
			SetError(pError, EFairyGuiErrorCode::ResourceNotFound, index,
				"tree item template could not be constructed");
			return false;
		}
		std::unique_ptr<CGObject> cell = created.TakeValue();
		cell->SetText(desc.text != nullptr ? desc.text : "");
		cell->SetIcon(desc.icon != nullptr ? desc.icon : "");
		auto node = std::make_unique<CGTreeNode>(desc.folder);
		node->SetText(desc.text != nullptr ? desc.text : "");
		node->SetIcon(desc.icon != nullptr ? desc.icon : "");
		CGTreeNode* const pNode = pTree->AddNode(*pParent, std::move(node),
			std::move(cell));
		if (pNode == nullptr)
		{
			SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, index,
				"tree node could not be attached");
			return false;
		}
		nodes.push_back(pNode);
		if (desc.folder && desc.expanded) pNode->SetExpanded(true);
	}
	pTree->RefreshTree();
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

void CCryFairyGuiSystem::SetDesignResolution(uint32_t width, uint32_t height, EFairyGuiScaleMode mode)
{
	m_designWidth = std::max<uint32_t>(width, 1);
	m_designHeight = std::max<uint32_t>(height, 1);
	m_scaleMode = mode;
	if (m_pContext != nullptr)
	{
		m_pContext->SetDesignResolution(m_designWidth, m_designHeight, mode);
	}
	if (m_pRoot != nullptr)
	{
		m_pRoot->SetSize(static_cast<float>(m_designWidth), static_cast<float>(m_designHeight));
	}
}

void CCryFairyGuiSystem::SetDpiScale(float dpiScale)
{
	m_dpiScale = std::clamp(dpiScale, 0.25f, 8.0f);
}

void CCryFairyGuiSystem::SetSafeArea(float left, float top, float right, float bottom)
{
	if (m_pStage != nullptr)
		m_pStage->SetSafeArea({ std::max(0.0f, left), std::max(0.0f, top),
			std::max(0.0f, right), std::max(0.0f, bottom) });
}

void CCryFairyGuiSystem::SetColorSpace(EFairyGuiColorSpace colorSpace)
{
	if (m_pStage == nullptr) return;
	switch (colorSpace)
	{
	case EFairyGuiColorSpace::Linear:
		m_pStage->SetColorSpace(FRenderFrame::EColorSpace::Linear);
		break;
	case EFairyGuiColorSpace::Hdr10:
		m_pStage->SetColorSpace(FRenderFrame::EColorSpace::Hdr10);
		break;
	default:
		m_pStage->SetColorSpace(FRenderFrame::EColorSpace::Srgb);
		break;
	}
}

bool CCryFairyGuiSystem::SubmitImeEvent(EFairyGuiImeEventType type, const char* utf8Text,
	uint32_t selectionStart, uint32_t selectionLength, SFairyGuiError* pError)
{
	if (m_shuttingDown || m_pInputRouter == nullptr)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0, "FairyGUI is shutting down");
		return false;
	}
	if (type > EFairyGuiImeEventType::Cancel)
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0, "IME event type is invalid");
		return false;
	}
	const char* const pText = utf8Text != nullptr ? utf8Text : "";
	if (!CUtf8::IsValid(pText))
	{
		SetError(pError, EFairyGuiErrorCode::InvalidUtf8, 0, "IME text is not valid UTF-8");
		return false;
	}
	FImeInput input;
	input.type = static_cast<FImeInput::EType>(type);
	input.text = pText;
	input.selectionStart = selectionStart;
	input.selectionLength = selectionLength;
	if (!m_inputMethodBridge.Submit(std::move(input)))
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0, "IME event could not be submitted");
		return false;
	}
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

SFairyGuiEventSubscriptionHandle CCryFairyGuiSystem::SubscribeBusinessEvent(
	SFairyGuiBusinessEventType type, SFairyGuiBusinessEventSchema schema,
	FairyGuiBusinessEventCallback callback, void* pUserData, int32_t priority, bool once)
{
	if (m_shuttingDown)
	{
		return {};
	}
	return m_businessEvents.Subscribe(type, schema, callback, pUserData, priority, once);
}

bool CCryFairyGuiSystem::UnsubscribeBusinessEvent(
	SFairyGuiEventSubscriptionHandle subscription)
{
	return m_businessEvents.Unsubscribe(subscription);
}

bool CCryFairyGuiSystem::PublishBusinessEvent(const SFairyGuiBusinessEvent& event,
	uint32_t* pDeliveredCount, SFairyGuiError* pError)
{
	if (pDeliveredCount != nullptr)
	{
		*pDeliveredCount = 0;
	}
	if (m_shuttingDown)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0,
			"FairyGUI is shutting down");
		return false;
	}
	const EBusinessEventDispatchResult result = m_businessEvents.Dispatch(event,
		pDeliveredCount);
	if (result == EBusinessEventDispatchResult::Success)
	{
		SetError(pError, EFairyGuiErrorCode::None, 0, "");
		return true;
	}
	if (result == EBusinessEventDispatchResult::InvalidUtf8)
	{
		SetError(pError, EFairyGuiErrorCode::InvalidUtf8, 0,
			"business event contains invalid UTF-8");
	}
	else if (result == EBusinessEventDispatchResult::DuplicateField)
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"business event contains duplicate field IDs");
	}
	else
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"business event type, schema, or fields are invalid");
	}
	return false;
}

bool CCryFairyGuiSystem::CreateRenderSurface(const SFairyGuiRenderSurfaceDesc& desc,
	SFairyGuiRenderSurfaceHandle& outHandle, SFairyGuiError* pError)
{
	outHandle.Reset();
	if (m_shuttingDown)
	{
		SetError(pError, EFairyGuiErrorCode::SystemShuttingDown, 0,
			"FairyGUI is shutting down");
		return false;
	}
	if (desc.width == 0 || desc.height == 0 || desc.width > 16384
		|| desc.height > 16384 || !std::isfinite(desc.dpiScale)
		|| desc.dpiScale <= 0.0f
		|| !std::all_of(std::begin(desc.clearColor), std::end(desc.clearColor),
			[](float value) { return std::isfinite(value); }))
	{
		SetError(pError, EFairyGuiErrorCode::InvalidArgument, 0,
			"render surface dimensions, DPI, or clear color are invalid");
		return false;
	}
	FRenderTargetDesc targetDesc;
	targetDesc.width = desc.width;
	targetDesc.height = desc.height;
	targetDesc.clearColor = { desc.clearColor[0], desc.clearColor[1],
		desc.clearColor[2], desc.clearColor[3] };
	targetDesc.transient = desc.transient;
	targetDesc.clearOnRender = desc.clearOnRender;
	switch (desc.colorSpace)
	{
	case EFairyGuiColorSpace::Linear:
		targetDesc.colorSpace = FRenderTargetDesc::EColorSpace::Linear; break;
	case EFairyGuiColorSpace::Hdr10:
		targetDesc.colorSpace = FRenderTargetDesc::EColorSpace::Hdr10; break;
	default: targetDesc.colorSpace = FRenderTargetDesc::EColorSpace::Srgb; break;
	}
	const FRenderTargetResource resource = m_renderer.CreateRenderTarget(targetDesc);
	if (!resource)
	{
		SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
			"UI2D render target creation is unavailable");
		return false;
	}

	size_t slotIndex = 0;
	for (; slotIndex < m_renderSurfaces.size()
		&& m_renderSurfaces[slotIndex].pSurface != nullptr; ++slotIndex) {}
	if (slotIndex == m_renderSurfaces.size())
	{
		if (m_renderSurfaces.size() >= static_cast<size_t>(UINT32_MAX))
		{
			m_renderer.DestroyRenderTarget(resource.target);
			SetError(pError, EFairyGuiErrorCode::CapabilityUnavailable, 0,
				"render surface handle table is full");
			return false;
		}
		m_renderSurfaces.emplace_back();
	}
	FRenderSurfaceSlot& slot = m_renderSurfaces[slotIndex];
	outHandle = { static_cast<uint32_t>(slotIndex), slot.generation };
	slot.pSurface = std::make_unique<CCryRenderSurface>(*this, outHandle, desc, resource);
	SetError(pError, EFairyGuiErrorCode::None, 0, "");
	return true;
}

void CCryFairyGuiSystem::DestroyRenderSurface(SFairyGuiRenderSurfaceHandle surface)
{
	if (!surface.IsValid() || surface.index >= m_renderSurfaces.size())
	{
		return;
	}
	FRenderSurfaceSlot& slot = m_renderSurfaces[surface.index];
	if (slot.generation != surface.generation || slot.pSurface == nullptr)
	{
		return;
	}
	slot.pSurface.reset();
	if (++slot.generation == 0)
	{
		slot.generation = 1;
	}
}

IUIRenderSurface* CCryFairyGuiSystem::ResolveRenderSurface(
	SFairyGuiRenderSurfaceHandle surface)
{
	if (!surface.IsValid() || surface.index >= m_renderSurfaces.size())
	{
		return nullptr;
	}
	FRenderSurfaceSlot& slot = m_renderSurfaces[surface.index];
	return slot.generation == surface.generation ? slot.pSurface.get() : nullptr;
}

SFairyGuiRuntimeStats CCryFairyGuiSystem::GetRuntimeStats() const
{
	SFairyGuiRuntimeStats stats;
	if (m_pContext != nullptr)
	{
		stats = m_pContext->GetRuntimeStats();
	}
	stats.frameId = m_frameId;
	stats.livePackageCount = static_cast<uint32_t>(m_packages.EntryCount());
	stats.shuttingDown = m_shuttingDown;
	stats.imeCompositionActive = m_inputMethodBridge.IsComposing();
	stats.businessEventListenerCount = static_cast<uint32_t>(m_businessEvents.ListenerCount());
	stats.renderSurfaceCount = static_cast<uint32_t>(std::count_if(m_renderSurfaces.begin(),
		m_renderSurfaces.end(), [](const FRenderSurfaceSlot& slot)
		{
			return slot.pSurface != nullptr;
		}));
	if (m_pInputRouter != nullptr)
	{
		m_pInputRouter->AccumulateRuntimeStats(stats);
	}
	if (m_pDrawList != nullptr)
	{
		stats.drawCallCount = static_cast<uint32_t>(m_pDrawList->Commands().size());
		stats.vertexCount = static_cast<uint32_t>(m_pDrawList->Vertices().size());
		stats.indexCount = static_cast<uint32_t>(m_pDrawList->Indices().size());
	}
	return stats;
}

void CCryFairyGuiSystem::UpdateStageMetrics(bool captureActiveDisplayContext)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (m_pStage == nullptr || m_pRoot == nullptr || pEnv == nullptr || pEnv->pRenderer == nullptr)
	{
		return;
	}
	uint32_t width = m_renderViewportWidth != 0 ? m_renderViewportWidth
		: static_cast<uint32_t>(std::max(1, pEnv->pRenderer->GetWidth()));
	uint32_t height = m_renderViewportHeight != 0 ? m_renderViewportHeight
		: static_cast<uint32_t>(std::max(1, pEnv->pRenderer->GetHeight()));
	if (captureActiveDisplayContext)
	{
		if (IUIRenderer* const pUiRenderer = pEnv->pRenderer->GetUIRenderer())
		{
			SUIDisplayContext displayContext;
			if (pUiRenderer->GetActiveDisplayContext(displayContext))
			{
				width = std::max<uint32_t>(1, displayContext.width);
				height = std::max<uint32_t>(1, displayContext.height);
				m_renderViewportWidth = width;
				m_renderViewportHeight = height;
			}
		}
	}
	const float widthScale = static_cast<float>(width) / m_designWidth;
	const float heightScale = static_cast<float>(height) / m_designHeight;
	float scale = 1.0f;
	if (m_scaleMode == EFairyGuiScaleMode::MatchWidth)
	{
		scale = widthScale;
	}
	else if (m_scaleMode == EFairyGuiScaleMode::MatchHeight)
	{
		scale = heightScale;
	}
	else if (m_scaleMode == EFairyGuiScaleMode::MatchWidthOrHeight)
	{
		scale = std::min(widthScale, heightScale);
	}
	m_pRoot->SetScale(scale, scale);
	m_pRoot->SetPosition((static_cast<float>(width) - m_designWidth * scale) * 0.5f,
		(static_cast<float>(height) - m_designHeight * scale) * 0.5f);
	m_pStage->SetViewport(width, height, m_dpiScale);
}

void CCryFairyGuiSystem::Update(float frameTime)
{
	m_jobDispatcher.PumpCompletions();
	if (m_shuttingDown || m_pRoot == nullptr || m_pStage == nullptr)
	{
		return;
	}
	// Sandbox can initialize the keyboard input system before its viewport
	// hardware-mouse bridge. Start() is idempotent and connects any channel that
	// was unavailable when this plugin was constructed.
	m_inputSource.Start();
	EnsureFontBackend();
	// Input is hit-tested against the viewport dimensions captured by the last
	// rendered UI frame. During Sandbox MainUpdate the renderer's active output
	// can be the full editor window rather than the Perspective game viewport.
	UpdateStageMetrics(false);
	ProcessPendingHotReloads();
	if (m_pInputRouter != nullptr)
	{
		m_pInputRouter->Update();
	}
	m_pRoot->CollectDisposedChildren();
	m_pContext->Update(frameTime);
	// Transition/tween completion callbacks can dispose an object during the
	// context update. Reclaim it before the relation pass in the same frame so
	// the tree never exposes an already-disposed component to layout traversal.
	m_pRoot->CollectDisposedChildren();
	m_pRoot->ResolveRelations();

}

void CCryFairyGuiSystem::Render()
{
	if (m_shuttingDown || m_pStage == nullptr || m_pDrawList == nullptr)
	{
		return;
	}
	EnsureFontBackend();
	// In Sandbox the active Perspective display context is selected by
	// ISystem::RenderBegin, after MainUpdate. Refresh once more here so both the
	// layout metrics and the submitted frame target the Play viewport.
	UpdateStageMetrics(true);
	const uint64_t frameId = ++m_frameId;
	m_renderer.BeginFrame(frameId, m_pStage->ViewportWidth(),
		m_pStage->ViewportHeight(), m_pStage->DpiScale());
	// UI2D consumes offscreen routes in submission order and presents the screen
	// route last. This lets materials sample freshly rendered surfaces in the
	// same graphics-stage execution without changing screen composition order.
	for (FRenderSurfaceSlot& slot : m_renderSurfaces)
	{
		if (slot.pSurface != nullptr)
		{
			slot.pSurface->Render(frameId);
		}
	}
	FRenderFrame frame;
	m_pStage->BuildFrame(frameId, *m_pDrawList, frame);
	m_renderer.SubmitFrame(frame, *m_pDrawList);
}

void CCryFairyGuiSystem::PostRender()
{
	m_renderer.EndFrame();
}

void CCryFairyGuiSystem::Shutdown()
{
	if (m_shuttingDown)
	{
		return;
	}
	m_shuttingDown = true;
	if (SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
		pEnv != nullptr && pEnv->pFileChangeMonitor != nullptr)
	{
		pEnv->pFileChangeMonitor->UnregisterListener(this);
	}
	{
		std::lock_guard<std::mutex> lock(m_hotReloadMutex);
		m_hotReloadPackages.clear();
		m_registeredHotReloadPaths.clear();
		m_pendingHotReloads.clear();
	}
	m_renderSurfaces.clear();
	if (m_pContext != nullptr) m_pContext->AsyncLoads().InvalidateOwner(m_asyncOwner);
	m_businessEvents.Reset();
	m_inputSource.Shutdown();
	m_inputMethodBridge.CancelComposition();
	m_inputMethodBridge.SetConsumer({});
	if (m_pInputRouter != nullptr)
	{
		m_pInputRouter->Reset();
		m_pInputRouter.reset();
	}
	if (m_pRoot != nullptr)
	{
		m_pRoot->Dispose();
		m_pRoot.reset();
	}
	m_pStage.reset();
	m_pDrawList.reset();
	m_pObjectFactory.reset();
	m_packages.Clear();
	if (m_pContext != nullptr)
	{
		m_pContext->Shutdown();
		m_pContext.reset();
	}
	m_renderer.Shutdown();
	m_fontBackend.Shutdown();
	m_fontReady = false;
	m_textureProvider.Shutdown();
	m_jobDispatcher.Shutdown();
}

void CCryFairyGuiSystem::EnsureFontBackend()
{
	if (m_fontReady || m_shuttingDown)
	{
		return;
	}
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* const pUiRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	if (pUiRenderer != nullptr)
	{
		m_fontReady = m_fontBackend.Initialize(m_fileSystem, pUiRenderer);
	}
}
}

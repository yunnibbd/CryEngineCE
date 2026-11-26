#pragma once

#include "../Interface/IFairyGuiSystem.h"
#include "CryPlatformServices.h"
#include "CryFontBackend.h"
#include "../Runtime/Package/PackageRegistry.h"
#include "../Runtime/Resources/ResourceHandle.h"
#include "../Runtime/Input/InputMethodBridge.h"
#include "../Runtime/Events/BusinessEventBridge.h"

#include <CrySystem/File/IFileChangeMonitor.h>

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace Cry::FairyGUI
{
class CUIContext;
class CObjectFactory;
class CGRoot;
class CStage;
class CInputRouter;
class CDrawList;
class CCryRenderSurface;

class CCryFairyGuiSystem final : public IFairyGuiSystem, private IFileChangeListener
{
public:
	CCryFairyGuiSystem();
	~CCryFairyGuiSystem() override;
	bool LoadPackage(
		const char* path,
		SFairyGuiPackageHandle& outHandle,
		SFairyGuiError* pError = nullptr) override;
	bool LoadPackageAsync(
		const char* path,
		FFairyGuiPackageLoadCallback callback,
		void* pUserData,
		SFairyGuiRequestHandle& outRequest,
		SFairyGuiError* pError = nullptr) override;
	bool ReloadPackage(SFairyGuiPackageHandle package,
		SFairyGuiError* pError = nullptr) override;
	void CancelRequest(SFairyGuiRequestHandle request) override;
	void UnloadPackage(SFairyGuiPackageHandle package) override;
	bool CreateObject(
		SFairyGuiPackageHandle package,
		const char* resourceName,
		SFairyGuiObjectHandle& outObject,
		SFairyGuiError* pError = nullptr) override;
	SFairyGuiObjectHandle GetRoot() const override;
	IFairyGuiObject* ResolveObject(SFairyGuiObjectHandle handle) override;
	bool ReparentObject(SFairyGuiObjectHandle object, SFairyGuiObjectHandle newParent,
		SFairyGuiError* pError = nullptr) override;
	bool CreateRectangle(SFairyGuiObjectHandle parent, SFairyGuiObjectHandle insertBefore,
		float x, float y, float width, float height, float lineWidth,
		uint32_t lineColorRgba, uint32_t fillColorRgba,
		SFairyGuiObjectHandle& outObject, SFairyGuiError* pError = nullptr) override;
	bool CreateText(SFairyGuiObjectHandle parent, float x, float y, float width,
		float height, const char* text, float fontSize, uint32_t colorRgba,
		uint8_t horizontalAlign, uint8_t verticalAlign, bool bold, bool singleLine,
		SFairyGuiObjectHandle& outObject, SFairyGuiError* pError = nullptr) override;
	bool CreateImage(SFairyGuiObjectHandle parent, float x, float y, float width,
		float height, const char* texturePath, uint8_t fillMode, float alpha,
		SFairyGuiObjectHandle& outObject, SFairyGuiError* pError = nullptr) override;
	bool ConfigureList(SFairyGuiObjectHandle list, uint32_t itemCount, bool virtualList,
		FFairyGuiListItemProvider provider, FFairyGuiListItemRenderer renderer,
		void* pUserData, SFairyGuiError* pError = nullptr) override;
	bool SetListItemCount(SFairyGuiObjectHandle list, uint32_t itemCount,
		SFairyGuiError* pError = nullptr) override;
	bool ConfigureTree(SFairyGuiObjectHandle tree, const SFairyGuiTreeNodeDesc* pNodes,
		uint32_t nodeCount, SFairyGuiError* pError = nullptr) override;
	void SetDesignResolution(uint32_t width, uint32_t height, EFairyGuiScaleMode mode) override;
	void SetDpiScale(float dpiScale) override;
	void SetSafeArea(float left, float top, float right, float bottom) override;
	void SetColorSpace(EFairyGuiColorSpace colorSpace) override;
	bool SubmitPointerEvent(const SFairyGuiPointerEvent& event,
		SFairyGuiError* pError = nullptr) override;
	void RefreshLocalization() override;
	bool SubmitImeEvent(EFairyGuiImeEventType type, const char* utf8Text,
		uint32_t selectionStart = 0, uint32_t selectionLength = 0,
		SFairyGuiError* pError = nullptr) override;
	SFairyGuiEventSubscriptionHandle SubscribeBusinessEvent(
		SFairyGuiBusinessEventType type, SFairyGuiBusinessEventSchema schema,
		FairyGuiBusinessEventCallback callback, void* pUserData,
		int32_t priority = 0, bool once = false) override;
	bool UnsubscribeBusinessEvent(SFairyGuiEventSubscriptionHandle subscription) override;
	bool PublishBusinessEvent(const SFairyGuiBusinessEvent& event,
		uint32_t* pDeliveredCount = nullptr, SFairyGuiError* pError = nullptr) override;
	bool CreateRenderSurface(const SFairyGuiRenderSurfaceDesc& desc,
		SFairyGuiRenderSurfaceHandle& outHandle,
		SFairyGuiError* pError = nullptr) override;
	void DestroyRenderSurface(SFairyGuiRenderSurfaceHandle surface) override;
	IUIRenderSurface* ResolveRenderSurface(
		SFairyGuiRenderSurfaceHandle surface) override;
	SFairyGuiRuntimeStats GetRuntimeStats() const override;
	void Shutdown() override;

	void Update(float frameTime);
	void Render();
	void PostRender();

private:
	friend class CCryRenderSurface;
	struct FRenderSurfaceSlot
	{
		std::unique_ptr<CCryRenderSurface> pSurface;
		uint32_t generation = 1;
	};

	static void SetError(SFairyGuiError* pError, EFairyGuiErrorCode code, uint64_t offset, const char* message);
	void TrackPackageForHotReload(const std::string& path, SFairyGuiPackageHandle package);
	void ProcessPendingHotReloads();
	void OnFileChange(const char* filename, EChangeType type) override;
	void EnsureFontBackend();
	void UpdateStageMetrics(bool captureActiveDisplayContext);

	CCryFileSystem m_fileSystem;
	CCryTextureProvider m_textureProvider;
	CCryFontBackend m_fontBackend;
	CCryRuntimeRenderer m_renderer;
	CCryClock m_clock;
	CCryAudioBackend m_audioBackend;
	CCryLocalizationProvider m_localizationProvider;
	CCryJobDispatcher m_jobDispatcher;
	CCryInputSource m_inputSource;
	CInputMethodBridge m_inputMethodBridge;
	CBusinessEventBridge m_businessEvents;
	std::unique_ptr<CUIContext> m_pContext;
	CPackageRegistry m_packages;
	std::unique_ptr<CObjectFactory> m_pObjectFactory;
	std::unique_ptr<CGRoot> m_pRoot;
	std::shared_ptr<CStage> m_pStage;
	std::unique_ptr<CInputRouter> m_pInputRouter;
	std::unique_ptr<CDrawList> m_pDrawList;
	std::vector<FRenderSurfaceSlot> m_renderSurfaces;
	std::unordered_map<std::string, SFairyGuiPackageHandle> m_hotReloadPackages;
	std::unordered_set<std::string> m_registeredHotReloadPaths;
	std::vector<SFairyGuiPackageHandle> m_pendingHotReloads;
	std::mutex m_hotReloadMutex;
	FResourceOwnerHandle m_asyncOwner;
	uint32_t m_designWidth = 1920;
	uint32_t m_designHeight = 1080;
	uint32_t m_renderViewportWidth = 0;
	uint32_t m_renderViewportHeight = 0;
	float m_dpiScale = 1.0f;
	EFairyGuiScaleMode m_scaleMode = EFairyGuiScaleMode::MatchWidthOrHeight;
	uint64_t m_frameId = 0;
	bool m_fontReady = false;
	bool m_shuttingDown = false;
};
}

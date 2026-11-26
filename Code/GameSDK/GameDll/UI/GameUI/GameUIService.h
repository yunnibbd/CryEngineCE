#pragma once

#include "IGameUIService.h"
#include "../HUD/HUDEventDispatcher.h"

#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI
{
struct SFairyGuiEvent;
}

namespace GameUI
{
class CGameUIPageController;
struct SRuntimeScreen;
struct SRuntimeButton;
struct SDeferredRuntimeAction;
struct SCrosshairRuntimeState;

class CGameUIService final : public IGameUIService, private IHUDEventListener
{
public:
	explicit CGameUIService(ISystem& system);
	~CGameUIService() override;

	bool Initialize() override;
	bool IsAvailable() const override;
	void Update() override;
	void SetRuntimePresentationEnabled(bool enabled) override;
	bool IsRuntimePresentationEnabled() const override { return m_runtimePresentationEnabled; }
	Cry::FairyGUI::IFairyGuiSystem* GetRuntime() const override;
	bool LoadPackage(EPackage package, const char* path) override;
	void UnloadPackage(EPackage package) override;
	bool CreateObject(EPackage package, const char* resourceName,
		Cry::FairyGUI::SFairyGuiObjectHandle& outObject) override;
	bool Publish(Cry::FairyGUI::SFairyGuiBusinessEventType type,
		Cry::FairyGUI::SFairyGuiBusinessEventSchema schema,
		const Cry::FairyGUI::SFairyGuiBusinessEventField* pFields,
		uint32_t fieldCount,
		Cry::FairyGUI::SFairyGuiObjectHandle source = {}) override;
	Cry::FairyGUI::SFairyGuiEventSubscriptionHandle Subscribe(
		Cry::FairyGUI::SFairyGuiBusinessEventType type,
		Cry::FairyGUI::SFairyGuiBusinessEventSchema schema,
		Cry::FairyGUI::FairyGuiBusinessEventCallback callback,
		void* pUserData,
		int32_t priority = 0,
		bool once = false) override;
	bool Unsubscribe(Cry::FairyGUI::SFairyGuiEventSubscriptionHandle subscription) override;
	void Shutdown() override;

private:
	static size_t ToIndex(EPackage package);
	bool EnsurePackageLoaded(EPackage package);
	bool ShowScreen(const std::string& name);
	void HideScreen(const std::string& name);
	bool IsRuntimeScreen(const std::string& name) const;
	bool ShowRuntimeScreen(const std::string& name);
	void HideRuntimeScreen(const std::string& name);
	void UpdateHardwareMouseVisibility();
	void SetHardwareMouseVisible(bool visible);
	bool AddRuntimeRectangle(SRuntimeScreen& screen, float x, float y, float width,
		float height, uint32_t fillColorRgba, bool touchable = false,
		uint32_t lineColorRgba = 0x00000000u, float lineWidth = 0.0f,
		Cry::FairyGUI::SFairyGuiObjectHandle* pOutObject = nullptr);
	bool AddRuntimeText(SRuntimeScreen& screen, float x, float y, float width,
		float height, const char* text, float fontSize, uint32_t colorRgba,
		uint8_t horizontalAlign = 0, uint8_t verticalAlign = 1, bool bold = false,
		bool singleLine = false);
	bool AddRuntimeImage(SRuntimeScreen& screen, float x, float y, float width,
		float height, const char* texturePath, uint8_t fillMode = 4,
		float alpha = 1.0f);
	bool AddRuntimeButton(SRuntimeScreen& screen, float x, float y, float width,
		float height, const char* text, uint32_t action, const char* argument = nullptr,
		bool server = false, const char* gameRules = nullptr, uint64_t fieldId = 0,
		double fieldValue = 0.0, const char* fieldText = nullptr);
	bool PublishCommand(const char* command, const char* argument = nullptr,
		bool server = false, const char* gameRules = nullptr);
	bool PublishHostGameCommand(const char* mapPath, const char* gameRules, bool lan);
	bool PublishNumberCommand(const char* command, uint64_t fieldId, double value);
	bool PublishBooleanCommand(const char* command, uint64_t fieldId, bool value);
	bool PublishTextCommand(const char* command, uint64_t fieldId, const char* value);
	bool PublishResolutionCommand(int width, int height);
	bool PublishLeaderboardCommand();
	bool NavigateRuntimeScreen(const std::string& source, const std::string& target);
	bool NavigateBack(const std::string& source);
	void QueueRuntimeAction(uint32_t action, const std::string& sourceScreen,
		const std::string& argument, const std::string& gameRules, bool server,
		uint64_t fieldId, double fieldValue, const std::string& fieldText);
	void ProcessRuntimeAction(const SDeferredRuntimeAction& action);
	static void OnRuntimeButtonClicked(Cry::FairyGUI::SFairyGuiEvent& event,
		void* pUserData);
	void HandleScreenEvent(Cry::FairyGUI::SFairyGuiBusinessEventType type,
		const Cry::FairyGUI::SFairyGuiBusinessEventField* pFields,
		uint32_t fieldCount);
	void OnHUDEvent(const SHUDEvent& event) override;
	void RegisterHudEvents();
	void UnregisterHudEvents();
	bool CreateRuntimeCrosshair(SRuntimeScreen& screen);
	void UpdateRuntimeCrosshair(float frameTime);
	void ResetRuntimeCrosshairHandles();

	ISystem& m_system;
	std::array<Cry::FairyGUI::SFairyGuiPackageHandle,
		static_cast<size_t>(EPackage::Count)> m_packages;
	std::unordered_map<std::string, Cry::FairyGUI::SFairyGuiObjectHandle> m_screens;
	std::unordered_map<std::string, std::unique_ptr<CGameUIPageController>> m_pageControllers;
	std::unordered_map<std::string, std::unique_ptr<SRuntimeScreen>> m_runtimeScreens;
	std::unordered_map<std::string, std::string> m_runtimeBackTargets;
	std::vector<SDeferredRuntimeAction> m_deferredRuntimeActions;
	std::unique_ptr<SCrosshairRuntimeState> m_crosshair;
	bool m_runtimePresentationEnabled = true;
	bool m_hardwareMouseVisible = false;
	bool m_hudEventsRegistered = false;
};

class CNullGameUIService final : public IGameUIService
{
public:
	bool Initialize() override { return true; }
	bool IsAvailable() const override { return false; }
	void Update() override {}
	void SetRuntimePresentationEnabled(bool) override {}
	bool IsRuntimePresentationEnabled() const override { return false; }
	Cry::FairyGUI::IFairyGuiSystem* GetRuntime() const override { return nullptr; }
	bool LoadPackage(EPackage, const char*) override { return false; }
	void UnloadPackage(EPackage) override {}
	bool CreateObject(EPackage, const char*, Cry::FairyGUI::SFairyGuiObjectHandle&) override
	{
		return false;
	}
	bool Publish(Cry::FairyGUI::SFairyGuiBusinessEventType,
		Cry::FairyGUI::SFairyGuiBusinessEventSchema,
		const Cry::FairyGUI::SFairyGuiBusinessEventField*, uint32_t,
		Cry::FairyGUI::SFairyGuiObjectHandle) override
	{
		return false;
	}
	Cry::FairyGUI::SFairyGuiEventSubscriptionHandle Subscribe(
		Cry::FairyGUI::SFairyGuiBusinessEventType,
		Cry::FairyGUI::SFairyGuiBusinessEventSchema,
		Cry::FairyGUI::FairyGuiBusinessEventCallback,
		void*, int32_t, bool) override
	{
		return {};
	}
	bool Unsubscribe(Cry::FairyGUI::SFairyGuiEventSubscriptionHandle) override { return false; }
	void Shutdown() override {}
};

std::unique_ptr<IGameUIService> CreateGameUIService(ISystem* pSystem, bool dedicatedServer);
}

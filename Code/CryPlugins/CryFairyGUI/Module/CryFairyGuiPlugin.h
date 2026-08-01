#pragma once

#include "../Interface/FairyGuiHandles.h"
#include "../Interface/IFairyGuiPlugin.h"

#include <memory>

struct IConsoleCmdArgs;

namespace Cry::FairyGUI
{
class CCryFairyGuiSystem;
struct SFairyGuiError;

class CCryFairyGuiPlugin final : public IFairyGuiPlugin
{
public:
	CRYINTERFACE_BEGIN()
	CRYINTERFACE_ADD(CCryFairyGuiPlugin)
	CRYINTERFACE_ADD(IFairyGuiPlugin)
	CRYINTERFACE_ADD(Cry::IEnginePlugin)
	CRYINTERFACE_END()

	CRYGENERATE_SINGLETONCLASS_GUID(
		CCryFairyGuiPlugin,
		"CryFairyGUI",
		"{A9F40DE7-6448-48EF-B1DF-33C54574EA52}"_cry_guid)

	~CCryFairyGuiPlugin() override;

	const char* GetName() const override { return "CryFairyGUI"; }
	const char* GetCategory() const override { return "Render"; }
	bool Initialize(SSystemGlobalEnvironment& env, const SSystemInitParams& initParams) override;
	void OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam) override;
	void MainUpdate(float frameTime) override;
	void UpdateBeforeRender() override;
	void UpdateAfterRender() override;
	IFairyGuiSystem* GetSystem() override;

private:
	static void CommandOpenDemo(IConsoleCmdArgs* pArgs);
	static void CommandCloseDemo(IConsoleCmdArgs* pArgs);
	static void CommandCapturePpm(IConsoleCmdArgs* pArgs);
	static void CommandPrintStats(IConsoleCmdArgs* pArgs);
	void CloseDemo();

	static CCryFairyGuiPlugin* s_pInstance;
	std::unique_ptr<CCryFairyGuiSystem> m_pSystem;
	SFairyGuiPackageHandle m_demoPackage;
	SFairyGuiObjectHandle m_demoObject;
};
}

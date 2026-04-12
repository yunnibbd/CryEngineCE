#pragma once

#include <CryEntitySystem/IEntityClass.h>
#include "ICryUIPlugin.h"
#include "CryUISystem.h"

namespace CryUI
{
class CPlugin_CryUI final
	: public ICryUIPlugin
{
public:
	CRYINTERFACE_BEGIN()
	CRYINTERFACE_ADD(CPlugin_CryUI)
	CRYINTERFACE_ADD(Cry::IEnginePlugin)
	CRYINTERFACE_END()

	CRYGENERATE_SINGLETONCLASS_GUID(CryUI::CPlugin_CryUI, "CryUI", "{56f3c151-af6d-4fa1-9ce6-2c75a36de2f6}"_cry_guid)

	PLUGIN_FLOWNODE_REGISTER;
	PLUGIN_FLOWNODE_UNREGISTER;

	virtual ~CPlugin_CryUI();
public:
	// ICryPlugin
	virtual const char* GetName() const override { return "CPlugin_CryUI"; }
	virtual const char* GetCategory() const override { return "Render"; }
	virtual bool        Initialize(SSystemGlobalEnvironment& env, const SSystemInitParams& initParams) override;
	// ~ICryPlugin

	// ISystemEventListener
	virtual void        OnSystemEvent(ESystemEvent event, UINT_PTR wparam, UINT_PTR lparam) override;
	// ~ISystemEventListener

	virtual void MainUpdate(float frameTime) override;

	virtual ICryUISystem* GetCryUISystem() override 
	{
		return m_pUISystem.get();
	}

private:
	std::unique_ptr<CryUI::CCryUISystem> m_pUISystem;
};

}

using namespace CryUI;
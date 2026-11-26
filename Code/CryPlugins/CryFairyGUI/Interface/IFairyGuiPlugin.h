#pragma once

#include <CrySystem/ICryPlugin.h>

namespace Cry::FairyGUI
{
struct IFairyGuiSystem;

struct IFairyGuiPlugin
	: public Cry::IEnginePlugin
	, public ISystemEventListener
{
	CRYINTERFACE_DECLARE_GUID(Cry::FairyGUI::IFairyGuiPlugin, "{EE069BC0-7D40-4C85-B226-852ED5D6B1E5}"_cry_guid)

	virtual IFairyGuiSystem* GetSystem() = 0;
};

// Query the currently loaded runtime without caching a DLL-owned pointer.
// Returns null on dedicated servers or when the plugin is absent. Callers
// decide whether UI is optional, inspect GetRuntimeStats().shuttingDown before
// use, and can report a product-specific startup error when it is required.
inline IFairyGuiSystem* QueryFairyGuiSystem(ISystem* pSystem)
{
	if (pSystem == nullptr || pSystem->GetIPluginManager() == nullptr)
	{
		return nullptr;
	}
	IFairyGuiPlugin* const pPlugin = pSystem->GetIPluginManager()->QueryPlugin<IFairyGuiPlugin>();
	return pPlugin != nullptr ? pPlugin->GetSystem() : nullptr;
}
}

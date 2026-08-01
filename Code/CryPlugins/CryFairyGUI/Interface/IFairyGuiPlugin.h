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
}

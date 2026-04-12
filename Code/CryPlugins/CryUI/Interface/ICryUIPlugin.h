#pragma once

#include <CrySystem/ICryPlugin.h>

namespace CryUI
{

class ICryUISystem;

class ICryUIPlugin
	: public Cry::IEnginePlugin,
	public ISystemEventListener
{
public:
	CRYINTERFACE_DECLARE_GUID(CryUI::ICryUIPlugin, "{38665e2f-6212-498b-a462-adc008513968}"_cry_guid)
	virtual ~ICryUIPlugin() {}

	virtual ICryUISystem* GetCryUISystem() = 0;
};

}
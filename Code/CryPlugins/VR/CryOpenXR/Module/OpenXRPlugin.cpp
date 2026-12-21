#include "StdAfx.h"
#include "OpenXRDevice.h"
#include <CrySystem/ICryPlugin.h>
#include <CrySystem/VR/IHMDManager.h>
#include <CryCore/Platform/platform_impl.inl>

namespace CryVR
{
class COpenXRPlugin final : public Cry::IEnginePlugin, public ISystemEventListener
{
	CRYINTERFACE_BEGIN()
		CRYINTERFACE_ADD(Cry::IEnginePlugin)
	CRYINTERFACE_END()
	CRYGENERATE_SINGLETONCLASS_GUID(COpenXRPlugin, "Plugin_OpenXR", "56703ce4-adfb-4f75-b2bd-3a5f7b215fe4"_cry_guid)

public:
	~COpenXRPlugin() override
	{
		if (m_system)
			m_system->GetISystemEventDispatcher()->RemoveListener(this);
		if (m_device)
		{
			m_system->GetHmdManager()->UnregisterDevice(GetName());
			m_device->Release();
		}
	}

	bool Initialize(SSystemGlobalEnvironment& env, const SSystemInitParams&) override
	{
		m_system = env.pSystem;
		m_system->GetISystemEventDispatcher()->RegisterListener(this, "OpenXR");
		return true;
	}

	void OnSystemEvent(ESystemEvent event, UINT_PTR, UINT_PTR) override
	{
		if (event == ESYSTEM_EVENT_PRE_RENDERER_INIT && !m_device)
		{
			m_device = CreateOpenXRDevice();
			if (m_device)
				m_system->GetHmdManager()->RegisterDevice(GetName(), *m_device);
		}
		else if ((event == ESYSTEM_EVENT_FAST_SHUTDOWN || event == ESYSTEM_EVENT_FULL_SHUTDOWN) && m_device)
		{
			m_system->GetHmdManager()->UnregisterDevice(GetName());
			m_device->Release();
			m_device = nullptr;
		}
	}

private:
	ISystem* m_system = nullptr;
	IOpenXRDevice* m_device = nullptr;
};

CRYREGISTER_SINGLETON_CLASS(COpenXRPlugin)
}

#include <CryCore/CrtDebugStats.h>

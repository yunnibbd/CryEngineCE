// Copyright 2019-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "stdafx.h"

#include "CrySpatialPlugin.h"
#include "CrySpatialAttachmentPlugin.h"
#include "../SoundEnginePlugin/CrySpatialConfig.h"

#include <AK/Wwise/Utilities.h>
#include <AK/Tools/Common/AkAssert.h>

namespace CryAudio
{
namespace Impl
{
namespace Wwise
{
namespace Plugins
{
namespace
{
struct SPluginRegistration
{
	SPluginRegistration()
	{
		AK::Wwise::RegisterWwisePlugin();
	}
};

SPluginRegistration g_pluginRegistration;
}

//////////////////////////////////////////////////////////////////////////
AK::Wwise::IPluginBase* __stdcall AkCreatePlugin(unsigned short companyID, unsigned short pluginID)
{
	if (companyID == CrySpatialConfig::g_companyID && pluginID == CrySpatialConfig::g_pluginID)
	{
		return new CrySpatialPlugin;
	}

	if (companyID == CrySpatialAttachmentConfig::g_companyID && pluginID == CrySpatialAttachmentConfig::g_pluginID)
	{
		return new CrySpatialAttachmentPlugin;
	}

	return nullptr;
}
} // namespace Plugins
} // namespace Wwise
} // namespace Impl
} // namespace CryAudio
DEFINEDUMMYASSERTHOOK;

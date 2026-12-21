#pragma once
#include <CrySystem/VR/IOpenXRDevice.h>

namespace CryVR
{
// Returns one owned reference, or nullptr when the loader/runtime/headset is absent.
IOpenXRDevice* CreateOpenXRDevice();
}

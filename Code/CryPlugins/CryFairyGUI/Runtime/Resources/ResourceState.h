#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
enum class EResourceState : uint8_t
{
	Unloaded,
	Queued,
	Loading,
	Ready,
	Failed,
	Cancelled,
	Retiring
};
}

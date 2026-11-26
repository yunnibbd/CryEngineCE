#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace Cry::GameUI
{
// Offsets include both ends. Invalid UTF-8 returns false and clears the output.
bool GetGraphemeBoundaries(std::string_view text, std::vector<size_t>& offsets);
}

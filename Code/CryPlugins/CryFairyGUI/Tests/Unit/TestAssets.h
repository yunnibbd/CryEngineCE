#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Tests
{
std::string LoadTestText(const char* relativePath);
std::vector<uint8_t> LoadBase64Fixture(const char* fileName);
std::string Sha256Hex(const std::vector<uint8_t>& bytes);
}

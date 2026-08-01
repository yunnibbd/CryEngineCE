#include "TestAssets.h"

#include <array>
#include <cctype>
#include <cstdio>
#include <fstream>
#include <iterator>

namespace Cry::FairyGUI::Tests
{
namespace
{
constexpr std::array<uint32_t, 64> kSha256Constants = {
	0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
	0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
	0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
	0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
	0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
	0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
	0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
	0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

uint32_t RotateRight(uint32_t value, uint32_t amount)
{
	return (value >> amount) | (value << (32u - amount));
}

int DecodeBase64Character(char value)
{
	if (value >= 'A' && value <= 'Z') return value - 'A';
	if (value >= 'a' && value <= 'z') return value - 'a' + 26;
	if (value >= '0' && value <= '9') return value - '0' + 52;
	if (value == '+') return 62;
	if (value == '/') return 63;
	return -1;
}
}

std::vector<uint8_t> LoadBase64Fixture(const char* fileName)
{
	const std::string encoded = LoadTestText((std::string("Fixtures/") + (fileName != nullptr ? fileName : "")).c_str());
	if (encoded.empty()) return {};
	std::vector<uint8_t> output;
	output.reserve(encoded.size() * 3u / 4u);
	uint32_t accumulator = 0;
	uint32_t bits = 0;
	for (char character : encoded)
	{
		if (character == '=') break;
		if (std::isspace(static_cast<unsigned char>(character))) continue;
		const int decoded = DecodeBase64Character(character);
		if (decoded < 0) return {};
		accumulator = (accumulator << 6u) | static_cast<uint32_t>(decoded);
		bits += 6u;
		if (bits >= 8u)
		{
			bits -= 8u;
			output.push_back(static_cast<uint8_t>(accumulator >> bits));
			accumulator &= bits == 0u ? 0u : (1u << bits) - 1u;
		}
	}
	return output;
}

std::string LoadTestText(const char* relativePath)
{
	const std::string path = std::string(FAIRYGUI_TEST_SOURCE_DIR) + "/" + (relativePath != nullptr ? relativePath : "");
	std::ifstream input(path, std::ios::binary);
	if (!input) return {};
	return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

std::string Sha256Hex(const std::vector<uint8_t>& bytes)
{
	std::vector<uint8_t> padded = bytes;
	const uint64_t bitCount = static_cast<uint64_t>(bytes.size()) * 8u;
	padded.push_back(0x80u);
	while (padded.size() % 64u != 56u) padded.push_back(0u);
	for (int shift = 56; shift >= 0; shift -= 8)
	{
		padded.push_back(static_cast<uint8_t>(bitCount >> shift));
	}

	std::array<uint32_t, 8> hash = {
		0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
		0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u
	};
	for (size_t block = 0; block < padded.size(); block += 64u)
	{
		std::array<uint32_t, 64> words{};
		for (size_t i = 0; i < 16u; ++i)
		{
			const size_t offset = block + i * 4u;
			words[i] = (static_cast<uint32_t>(padded[offset]) << 24u)
				| (static_cast<uint32_t>(padded[offset + 1u]) << 16u)
				| (static_cast<uint32_t>(padded[offset + 2u]) << 8u)
				| static_cast<uint32_t>(padded[offset + 3u]);
		}
		for (size_t i = 16u; i < words.size(); ++i)
		{
			const uint32_t s0 = RotateRight(words[i - 15u], 7u) ^ RotateRight(words[i - 15u], 18u) ^ (words[i - 15u] >> 3u);
			const uint32_t s1 = RotateRight(words[i - 2u], 17u) ^ RotateRight(words[i - 2u], 19u) ^ (words[i - 2u] >> 10u);
			words[i] = words[i - 16u] + s0 + words[i - 7u] + s1;
		}

		uint32_t a = hash[0];
		uint32_t b = hash[1];
		uint32_t c = hash[2];
		uint32_t d = hash[3];
		uint32_t e = hash[4];
		uint32_t f = hash[5];
		uint32_t g = hash[6];
		uint32_t h = hash[7];
		for (size_t i = 0; i < words.size(); ++i)
		{
			const uint32_t sigma1 = RotateRight(e, 6u) ^ RotateRight(e, 11u) ^ RotateRight(e, 25u);
			const uint32_t choose = (e & f) ^ (~e & g);
			const uint32_t temporary1 = h + sigma1 + choose + kSha256Constants[i] + words[i];
			const uint32_t sigma0 = RotateRight(a, 2u) ^ RotateRight(a, 13u) ^ RotateRight(a, 22u);
			const uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
			const uint32_t temporary2 = sigma0 + majority;
			h = g;
			g = f;
			f = e;
			e = d + temporary1;
			d = c;
			c = b;
			b = a;
			a = temporary1 + temporary2;
		}
		hash[0] += a;
		hash[1] += b;
		hash[2] += c;
		hash[3] += d;
		hash[4] += e;
		hash[5] += f;
		hash[6] += g;
		hash[7] += h;
	}

	constexpr char kHex[] = "0123456789abcdef";
	std::string output(64u, '0');
	for (size_t wordIndex = 0; wordIndex < hash.size(); ++wordIndex)
	{
		for (size_t nibble = 0; nibble < 8u; ++nibble)
		{
			const uint32_t shift = static_cast<uint32_t>((7u - nibble) * 4u);
			output[wordIndex * 8u + nibble] = kHex[(hash[wordIndex] >> shift) & 0x0fu];
		}
	}
	return output;
}
}

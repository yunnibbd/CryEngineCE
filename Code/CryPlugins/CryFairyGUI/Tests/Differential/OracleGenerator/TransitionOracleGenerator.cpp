#include "EaseManager.h"

#include <array>
#include <cstdio>

int main()
{
	constexpr std::array<float, 5> times = { 0.125f, 0.25f, 0.5f, 0.75f, 1.0f };
	constexpr float startX = 10.0f;
	constexpr float startY = 20.0f;
	constexpr float endX = 110.0f;
	constexpr float endY = 220.0f;
	std::puts("{");
	std::puts("  \"schema\": \"cry-fairygui-transition-oracle-v1\",");
	std::puts("  \"upstreamRepository\": \"fairygui/FairyGUI-cocos2dx\",");
	std::puts("  \"upstreamCommit\": \"94fa2231db6814ce26631823ea6f2fafc442eb0c\",");
	std::puts("  \"upstreamSource\": \"libfairygui/Classes/tween/EaseManager.cpp\",");
	std::puts("  \"upstreamSourceSha256\": \"6550f86e9816617c92db7688c1f6326a33c8b23942133accfded8887bc067ed3\",");
	std::puts("  \"transition\": {");
	std::puts("    \"type\": \"XY\",");
	std::puts("    \"ease\": \"QuadOut\",");
	std::puts("    \"duration\": 1.0,");
	std::puts("    \"start\": [10.0, 20.0],");
	std::puts("    \"end\": [110.0, 220.0]");
	std::puts("  },");
	std::puts("  \"samples\": [");
	for (size_t index = 0; index < times.size(); ++index)
	{
		const float amount = fairygui::EaseManager::evaluate(
			fairygui::EaseType::QuadOut, times[index], 1.0f, 1.70158f, 0.0f);
		const float x = startX + (endX - startX) * amount;
		const float y = startY + (endY - startY) * amount;
		std::printf("    { \"time\": %.3f, \"x\": %.6f, \"y\": %.6f }%s\n",
			times[index], x, y, index + 1 == times.size() ? "" : ",");
	}
	std::puts("  ]");
	std::puts("}");
	return 0;
}


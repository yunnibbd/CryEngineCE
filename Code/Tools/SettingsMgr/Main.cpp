#include <CryCore/Platform/platform.h>
#include <CryCore/ToolsHelpers/SettingsManagerHelpers.inl>
#include <CryCore/ToolsHelpers/EngineSettingsManager.inl>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	CEngineSettingsManager settings;
	settings.CallRootPathDialog(nullptr);
	return 0;
}

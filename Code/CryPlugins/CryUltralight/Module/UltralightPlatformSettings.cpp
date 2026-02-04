#include "StdAfx.h"
#include "UltralightPlatformSettings.h"
#include <Ultralight/Ultralight.h>
#include <AppCore/Platform.h>

namespace CryUltralight
{

void CUltralightPlatformSettings::Initial(int width, int height)
{
	m_width = width;
	m_height = height;
	ultralight::Config cfg;
	cfg.user_stylesheet = "body { background: transparent; }";
	ultralight::Platform::instance().set_config(cfg);

	ultralight::Platform::instance().set_file_system(ultralight::GetPlatformFileSystem("E:/code/Cry/ultralight-free-sdk-1.4.0-win-x64/build/out/Samples/Sample2/assets"));
	ultralight::Platform::instance().set_font_loader(ultralight::GetPlatformFontLoader());
	ultralight::Platform::instance().set_logger(ultralight::GetDefaultLogger("ultralight.log"));
}

}

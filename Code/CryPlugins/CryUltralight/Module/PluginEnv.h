#pragma once

namespace CryUltralight
{
	class ICryUltralightSystem;
	class CUltralightSettings;
	class CUltralightCaptureFrameListener;
	class CUltralightRenderer;

	// Global plugin environment
	struct SPluginEnv
	{
		ICryUltralightSystem* pUltralightSystem = nullptr;

		CUltralightSettings* pUltralightSettings = nullptr;

		CUltralightCaptureFrameListener* m_UltralightCaptureFrameListener = nullptr;

		CUltralightRenderer* m_UltralightRenderer = nullptr;
	};

	extern SPluginEnv* mEnv;
}
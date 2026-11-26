#pragma once

#include "../Runtime/Foundation/PlatformServices.h"

#include <CryInput/IHardwareMouse.h>
#include <CryInput/IInput.h>

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

namespace Cry::FairyGUI
{
class CCryFileSystem final : public IFileSystem
{
public:
	bool ReadAllBytes(const char* logicalPath, std::vector<uint8_t>& outBytes, std::string& outError) override;
};

class CCryTextureProvider final : public ITextureProvider
{
public:
	~CCryTextureProvider() override;
	FTextureHandle RequestTexture(const FTextureRequest& request) override;
	void ReleaseTexture(FTextureHandle texture) override;
	void Shutdown();

private:
	struct FEntry
	{
		uint32_t references = 0;
		std::string cacheKey;
	};
	std::unordered_map<std::string, FTextureHandle> m_pathCache;
	std::unordered_map<FTextureHandle, FEntry> m_entries;
};

class CCryRuntimeRenderer final : public IRuntimeRenderer
{
public:
	~CCryRuntimeRenderer() override;
	void BeginFrame(uint64_t frameId, uint32_t width, uint32_t height, float dpiScale) override;
	void SubmitFrame(const FRenderFrame& frame, const CDrawList& drawList) override;
	void EndFrame() override;
	FRenderTargetResource CreateRenderTarget(const FRenderTargetDesc& desc) override;
	void DestroyRenderTarget(FRenderTargetHandle renderTarget) override;
	void Shutdown();

private:
	bool EncodeFrame(const FRenderFrame& frame, const CDrawList& drawList);
	uint64_t m_frameId = 0;
	uint32_t m_width = 1;
	uint32_t m_height = 1;
	float m_dpiScale = 1.0f;
	bool m_reportedSubmissionFailure = false;
	std::unordered_map<FRenderTargetHandle, FTextureHandle> m_renderTargets;
};

class CCryClock final : public IClock
{
public:
	double GetUiTimeSeconds() const override;
};

class CCryAudioBackend final : public IAudioBackend
{
public:
	FAudioHandle Play(const char* logicalPath, float volume) override;
	void Stop(FAudioHandle handle) override;
};

class CCryLocalizationProvider final : public ILocalizationProvider
{
public:
	const char* GetLanguage() const override;
	bool Localize(const char* source, std::string& outText) const override;
};

class CCryJobDispatcher final : public IJobDispatcher
{
public:
	CCryJobDispatcher();
	~CCryJobDispatcher() override;
	void Dispatch(std::function<void()> work, std::function<void()> completion) override;
	void PumpCompletions();
	void Shutdown();
	size_t PendingCount() const;

private:
	struct FSharedState;
	std::shared_ptr<FSharedState> m_state;
};

class CCryInputSource final : public IInputSource, public IHardwareMouseEventListener,
	public IInputEventListener
{
public:
	~CCryInputSource() override;
	void SetPointerConsumer(std::function<void(const FPointerInput&)> consumer) override;
	void SetKeyConsumer(std::function<void(const FKeyInput&)> consumer) override;
	void SetTextConsumer(std::function<void(const FTextInput&)> consumer) override;
	void SetImeConsumer(std::function<void(const FImeInput&)> consumer) override;
	bool Start();
	void Shutdown();
	void OnHardwareMouseEvent(int x, int y, EHARDWAREMOUSEEVENT event, int wheelDelta = 0) override;
	bool OnInputEvent(const SInputEvent& event) override;
	bool OnInputEventUI(const SUnicodeEvent& event) override;

private:
	std::function<void(const FPointerInput&)> m_consumer;
	std::function<void(const FKeyInput&)> m_keyConsumer;
	std::function<void(const FTextInput&)> m_textConsumer;
	std::function<void(const FImeInput&)> m_imeConsumer;
	uint32_t m_buttons = 0;
	bool m_mouseStarted = false;
	bool m_inputStarted = false;
};
}

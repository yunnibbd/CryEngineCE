#include "StdAfx.h"
#include "CryPlatformServices.h"

#include "CryEnvironment.h"

#include "../Runtime/Rendering/DrawList.h"

#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IImage.h>
#include <CryRenderer/ITexture.h>
#include <CryRenderer/IUIRenderer.h>
#include <CryAudio/IAudioSystem.h>
#include <CryInput/IHardwareMouse.h>
#include <CrySystem/File/ICryPak.h>
#include <CrySystem/ISystem.h>
#include <CrySystem/ILocalizationManager.h>
#include <CrySystem/ITimer.h>
#include <CryThreading/IJobManager.h>

#include <condition_variable>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <deque>
#include <iterator>
#include <limits>
#include <mutex>
#include <string>
#include <unordered_set>
#include <utility>

namespace Cry::FairyGUI
{
namespace
{
class FScopedPakFile
{
public:
	explicit FScopedPakFile(FILE* pFile) : m_pFile(pFile) {}
	~FScopedPakFile()
	{
		SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
		if (m_pFile != nullptr && pEnv != nullptr && pEnv->pCryPak != nullptr)
		{
			pEnv->pCryPak->FClose(m_pFile);
		}
	}
	FILE* Get() const { return m_pFile; }

private:
	FILE* m_pFile = nullptr;
};

EKeyCode MapInputKey(EKeyId key)
{
	switch (key)
	{
	case eKI_Backspace: return EKeyCode::Backspace;
	case eKI_Delete: return EKeyCode::DeleteKey;
	case eKI_Left: return EKeyCode::Left;
	case eKI_Right: return EKeyCode::Right;
	case eKI_Up: return EKeyCode::Up;
	case eKI_Down: return EKeyCode::Down;
	case eKI_Home: return EKeyCode::Home;
	case eKI_End: return EKeyCode::End;
	case eKI_Enter:
	case eKI_NP_Enter: return EKeyCode::Enter;
	case eKI_Escape: return EKeyCode::Escape;
	case eKI_Tab: return EKeyCode::Tab;
	case eKI_Space: return EKeyCode::Space;
	case eKI_XI_DPadLeft:
	case eKI_XI_ThumbLLeft:
	case eKI_Orbis_Left: return EKeyCode::Left;
	case eKI_XI_DPadRight:
	case eKI_XI_ThumbLRight:
	case eKI_Orbis_Right: return EKeyCode::Right;
	case eKI_XI_DPadUp:
	case eKI_XI_ThumbLUp:
	case eKI_Orbis_Up: return EKeyCode::Up;
	case eKI_XI_DPadDown:
	case eKI_XI_ThumbLDown:
	case eKI_Orbis_Down: return EKeyCode::Down;
	case eKI_XI_A:
	case eKI_XI_Start:
	case eKI_Orbis_Cross:
	case eKI_Orbis_Options: return EKeyCode::Enter;
	case eKI_XI_B:
	case eKI_XI_Back:
	case eKI_Orbis_Circle: return EKeyCode::Escape;
	default: return EKeyCode::Unknown;
	}
}

EUIBlendMode ToUiBlend(EBlendMode mode)
{
	switch (mode)
	{
	case EBlendMode::Add: return EUIBlendMode::Add;
	case EBlendMode::Multiply: return EUIBlendMode::Multiply;
	case EBlendMode::Screen: return EUIBlendMode::Screen;
	case EBlendMode::Replace: return EUIBlendMode::Replace;
	default: return EUIBlendMode::NormalPremultiplied;
	}
}
}

bool CCryFileSystem::ReadAllBytes(const char* logicalPath, std::vector<uint8_t>& outBytes, std::string& outError)
{
	outBytes.clear();
	outError.clear();
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (logicalPath == nullptr || logicalPath[0] == '\0' || pEnv == nullptr || pEnv->pCryPak == nullptr)
	{
		outError = "CryPak is not available or the path is empty";
		return false;
	}
	std::string resolvedPath(logicalPath);
	unsigned openFlags = ICryPak::FOPEN_HINT_QUIET;
	constexpr char EnginePrefix[] = "%ENGINE%/";
	if (std::strncmp(logicalPath, EnginePrefix, sizeof(EnginePrefix) - 1) == 0
		&& pEnv->pSystem != nullptr && pEnv->pSystem->GetRootFolder() != nullptr)
	{
		resolvedPath = pEnv->pSystem->GetRootFolder();
		if (!resolvedPath.empty() && resolvedPath.back() != '/' && resolvedPath.back() != '\\')
		{
			resolvedPath.push_back('/');
		}
		resolvedPath.append("Engine/");
		resolvedPath.append(logicalPath + sizeof(EnginePrefix) - 1);
		openFlags |= ICryPak::FLAGS_PATH_REAL;
	}
	FScopedPakFile file(pEnv->pCryPak->FOpen(resolvedPath.c_str(), "rb", openFlags));
	if (file.Get() == nullptr)
	{
		outError = "file was not found";
		return false;
	}
	const size_t size = pEnv->pCryPak->FGetSize(file.Get());
	outBytes.resize(size);
	if (size != 0 && pEnv->pCryPak->FReadRaw(outBytes.data(), 1, size, file.Get()) != size)
	{
		outBytes.clear();
		outError = "file could not be read completely";
		return false;
	}
	return true;
}

CCryTextureProvider::~CCryTextureProvider()
{
	Shutdown();
}

FTextureHandle CCryTextureProvider::RequestTexture(const FTextureRequest& request)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* const pUiRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	if (request.path.empty() || pEnv == nullptr || pEnv->pRenderer == nullptr
		|| pUiRenderer == nullptr)
	{
		return 0;
	}
	const std::string cacheKey = request.path + (request.premultipliedAlpha ? "\n1" : "\n0");
	const auto cached = m_pathCache.find(cacheKey);
	if (cached != m_pathCache.end())
	{
		auto entry = m_entries.find(cached->second);
		if (entry != m_entries.end())
		{
			++entry->second.references;
			return cached->second;
		}
		m_pathCache.erase(cached);
	}
	// FairyGUI publishes source atlases (normally PNG), while CryEngine's
	// runtime renderer consumes compiled DDS textures. Keep the package path as
	// published and select its compiled sibling when one is available.
	std::string loadPath = request.path;
	const size_t separator = loadPath.find_last_of("/\\");
	const size_t extension = loadPath.find_last_of('.');
	if (extension != std::string::npos
		&& (separator == std::string::npos || extension > separator)
		&& pEnv->pCryPak != nullptr)
	{
		std::string compiledPath = loadPath.substr(0, extension + 1) + "dds";
		if (pEnv->pCryPak->IsFileExist(compiledPath.c_str()))
		{
			loadPath = std::move(compiledPath);
		}
	}
	_smart_ptr<IImageFile> pImage = pEnv->pRenderer->EF_LoadImage(
		loadPath.c_str(), FIM_FILESINGLE | FIM_SUPPRESS_DOWNSCALING);
	if (pImage == nullptr || pImage->mfGet_error() != eIFE_OK
		|| pImage->mfGet_width() <= 0 || pImage->mfGet_height() <= 0)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
			"[FairyGUI] Texture decode failed: logical='%s' load='%s' image=%s error=%d size=%dx%d",
			request.path.c_str(), loadPath.c_str(), pImage != nullptr ? "yes" : "no",
			pImage != nullptr ? static_cast<int>(pImage->mfGet_error()) : -1,
			pImage != nullptr ? pImage->mfGet_width() : 0,
			pImage != nullptr ? pImage->mfGet_height() : 0);
		return 0;
	}
	const uint64_t width = static_cast<uint64_t>(pImage->mfGet_width());
	const uint64_t height = static_cast<uint64_t>(pImage->mfGet_height());
	const uint64_t dataSize = width * height * 4u;
	if (dataSize > std::numeric_limits<uint32_t>::max()
		|| pImage->mfGet_ImageSize() <= 0)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
			"[FairyGUI] Texture storage is invalid: '%s' decoded=%llu source=%d",
			loadPath.c_str(), static_cast<unsigned long long>(dataSize), pImage->mfGet_ImageSize());
		return 0;
	}
	const byte* const pSource = pImage->mfGet_image(0);
	const size_t sourceDataSize = static_cast<size_t>(pImage->mfGet_ImageSize());
	if (pSource == nullptr)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
			"[FairyGUI] Texture has no CPU-readable top mip: '%s' format=%d",
			loadPath.c_str(), static_cast<int>(pImage->mfGetFormat()));
		return 0;
	}
	std::vector<uint8_t> pixels(static_cast<size_t>(dataSize));
	const ETEX_Format sourceFormat = pImage->mfGetFormat();
	if (sourceFormat == eTF_R8G8B8A8 || sourceFormat == eTF_R8G8B8A8S)
	{
		if (sourceDataSize < pixels.size()) return 0;
		std::memcpy(pixels.data(), pSource, pixels.size());
	}
	else if (sourceFormat == eTF_B8G8R8A8 || sourceFormat == eTF_B8G8R8X8)
	{
		if (sourceDataSize < pixels.size()) return 0;
		for (size_t pixel = 0; pixel < pixels.size(); pixel += 4)
		{
			pixels[pixel] = pSource[pixel + 2];
			pixels[pixel + 1] = pSource[pixel + 1];
			pixels[pixel + 2] = pSource[pixel];
			pixels[pixel + 3] = sourceFormat == eTF_B8G8R8X8 ? 0xff : pSource[pixel + 3];
		}
	}
	else if (!pEnv->pRenderer->DXTDecompress(pSource,
		sourceDataSize, pixels.data(),
		static_cast<int>(width), static_cast<int>(height), 1, sourceFormat, false, 4))
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
			"[FairyGUI] Texture decompression is unsupported: '%s' format=%d source=%zu",
			loadPath.c_str(), static_cast<int>(sourceFormat), sourceDataSize);
		return 0;
	}
	if (request.premultipliedAlpha)
	{
		for (size_t pixel = 0; pixel < pixels.size(); pixel += 4)
		{
			const uint32_t alpha = pixels[pixel + 3];
			pixels[pixel] = static_cast<uint8_t>((pixels[pixel] * alpha + 127u) / 255u);
			pixels[pixel + 1] = static_cast<uint8_t>((pixels[pixel + 1] * alpha + 127u) / 255u);
			pixels[pixel + 2] = static_cast<uint8_t>((pixels[pixel + 2] * alpha + 127u) / 255u);
		}
	}
	SUITextureDesc desc;
	desc.width = static_cast<uint32>(width);
	desc.height = static_cast<uint32>(height);
	desc.format = EUITextureFormat::Rgba8;
	desc.srgb = true;
	desc.premultipliedAlpha = request.premultipliedAlpha;
	SUITextureUpload upload;
	upload.pData = pixels.data();
	upload.dataSize = static_cast<uint32>(dataSize);
	upload.rowPitch = desc.width * 4u;
	upload.width = desc.width;
	upload.height = desc.height;
	const FTextureHandle handle = pUiRenderer->CreateTexture(desc, upload);
	if (handle == 0)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
			"[FairyGUI] UI texture creation failed: '%s' size=%ux%u",
			loadPath.c_str(), desc.width, desc.height);
		return 0;
	}
	m_pathCache.emplace(cacheKey, handle);
	FEntry& entry = m_entries[handle];
	entry.references = 1;
	entry.cacheKey = cacheKey;
	return handle;
}

void CCryTextureProvider::ReleaseTexture(FTextureHandle texture)
{
	const auto iterator = m_entries.find(texture);
	if (iterator == m_entries.end() || iterator->second.references == 0)
	{
		return;
	}
	if (--iterator->second.references != 0) return;
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* const pRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	if (pRenderer != nullptr) pRenderer->DestroyTexture(texture);
	m_pathCache.erase(iterator->second.cacheKey);
	m_entries.erase(iterator);
}

void CCryTextureProvider::Shutdown()
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* const pRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	if (pRenderer != nullptr)
	{
		for (const auto& entry : m_entries)
			pRenderer->DestroyTexture(entry.first);
	}
	m_entries.clear();
	m_pathCache.clear();
}

const char* CCryLocalizationProvider::GetLanguage() const
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	ILocalizationManager* const pLocalization = pEnv != nullptr && pEnv->pSystem != nullptr
		? pEnv->pSystem->GetLocalizationManager() : nullptr;
	return pLocalization != nullptr && pLocalization->GetLanguage() != nullptr
		? pLocalization->GetLanguage() : "";
}

bool CCryLocalizationProvider::Localize(const char* source, std::string& outText) const
{
	outText.clear();
	if (source == nullptr || source[0] == '\0')
	{
		return source != nullptr;
	}
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	ILocalizationManager* const pLocalization = pEnv != nullptr && pEnv->pSystem != nullptr
		? pEnv->pSystem->GetLocalizationManager() : nullptr;
	if (pLocalization == nullptr) return false;
	string localized;
	if (!pLocalization->LocalizeString(source, localized)) return false;
	outText.assign(localized.c_str(), localized.length());
	return true;
}

void CCryRuntimeRenderer::BeginFrame(uint64_t frameId, uint32_t width, uint32_t height, float dpiScale)
{
	m_frameId = frameId;
	m_width = width;
	m_height = height;
	m_dpiScale = dpiScale;
}

CCryRuntimeRenderer::~CCryRuntimeRenderer()
{
	Shutdown();
}

FRenderTargetResource CCryRuntimeRenderer::CreateRenderTarget(const FRenderTargetDesc& desc)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* const pRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	if (pRenderer == nullptr) return {};
	SUIRenderTargetDesc targetDesc;
	targetDesc.width = desc.width;
	targetDesc.height = desc.height;
	targetDesc.clearColor = Vec4(desc.clearColor.r, desc.clearColor.g,
		desc.clearColor.b, desc.clearColor.a);
	targetDesc.transient = desc.transient;
	targetDesc.clearOnRender = desc.clearOnRender;
	switch (desc.colorSpace)
	{
	case FRenderTargetDesc::EColorSpace::Linear: targetDesc.colorSpace = EUIColorSpace::Linear; break;
	case FRenderTargetDesc::EColorSpace::Hdr10: targetDesc.colorSpace = EUIColorSpace::Hdr10; break;
	default: targetDesc.colorSpace = EUIColorSpace::Srgb; break;
	}
	TUITextureHandle texture = 0;
	const TUIRenderTargetHandle target = pRenderer->CreateRenderTarget(targetDesc, texture);
	if (target == 0 || texture == 0) return {};
	m_renderTargets[target] = texture;
	return { target, texture };
}

void CCryRuntimeRenderer::DestroyRenderTarget(FRenderTargetHandle renderTarget)
{
	const auto found = m_renderTargets.find(renderTarget);
	if (found == m_renderTargets.end()) return;
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* const pRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	if (pRenderer != nullptr) pRenderer->DestroyRenderTarget(renderTarget);
	m_renderTargets.erase(found);
}

void CCryRuntimeRenderer::Shutdown()
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IRenderer* const pEngineRenderer = pEnv != nullptr ? pEnv->pRenderer : nullptr;
	IUIRenderer* const pRenderer = pEngineRenderer != nullptr
		? pEngineRenderer->GetUIRenderer() : nullptr;
	if (pRenderer != nullptr && pEngineRenderer != nullptr)
	{
		// First make every queued RC_UI2DSubmit visible to the frame pool. Target
		// destruction then sees the correct strong-reference counts.
		pEngineRenderer->FlushRTCommands(true, true, true);
		for (const auto& entry : m_renderTargets)
			pRenderer->DestroyRenderTarget(entry.first);
		pRenderer->DiscardAllFrames();
	}
	m_renderTargets.clear();
}

void CCryRuntimeRenderer::SubmitFrame(const FRenderFrame& frame, const CDrawList& drawList)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (pEnv == nullptr || pEnv->pRenderer == nullptr || frame.frameId != m_frameId)
	{
		return;
	}
	if (!EncodeFrame(frame, drawList) && !m_reportedSubmissionFailure)
	{
		CryWarning(VALIDATOR_MODULE_SYSTEM, VALIDATOR_WARNING,
			"[FairyGUI] UI2D frame submission is unavailable; the frame was dropped without a legacy rendering fallback.");
		m_reportedSubmissionFailure = true;
	}
}

bool CCryRuntimeRenderer::EncodeFrame(const FRenderFrame& frame, const CDrawList& drawList)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	IUIRenderer* pRenderer = pEnv != nullptr && pEnv->pRenderer != nullptr
		? pEnv->pRenderer->GetUIRenderer() : nullptr;
	if (pRenderer == nullptr) return false;
	const std::vector<FRenderVertex>& vertices = drawList.Vertices();
	const std::vector<uint32_t>& indices = drawList.Indices();
	const std::vector<FDrawCommand>& commands = drawList.Commands();
	if (vertices.size() > std::numeric_limits<uint32>::max()
		|| indices.size() > std::numeric_limits<uint32>::max()
		|| commands.size() > std::numeric_limits<uint32>::max()
		|| commands.size() > std::numeric_limits<uint32>::max() / sizeof(SUICommandConstants)
		|| frame.viewportWidth > static_cast<uint32>(std::numeric_limits<int32>::max())
		|| frame.viewportHeight > static_cast<uint32>(std::numeric_limits<int32>::max()))
	{
		return false;
	}
	for (const FDrawCommand& command : commands)
	{
		if (!command.state.clip.enabled) continue;
		const FRect& rectangle = command.state.clip.rectangle;
		const FInsets& softness = command.state.clip.softness;
		if (!std::isfinite(rectangle.x) || !std::isfinite(rectangle.y)
			|| !std::isfinite(rectangle.width) || !std::isfinite(rectangle.height)
			|| !std::isfinite(rectangle.x + rectangle.width)
			|| !std::isfinite(rectangle.y + rectangle.height)
			|| !std::isfinite(softness.left) || !std::isfinite(softness.top)
			|| !std::isfinite(softness.right) || !std::isfinite(softness.bottom))
		{
			return false;
		}
	}
	std::vector<TUITextureHandle> textureReferences;
	textureReferences.reserve(commands.size());
	for (const FDrawCommand& command : commands)
	{
		if (command.state.texture != 0
			&& std::find(textureReferences.begin(), textureReferences.end(), command.state.texture)
				== textureReferences.end())
			textureReferences.push_back(command.state.texture);
	}
	SUIFrameDesc desc;
	desc.frameId = frame.frameId;
	desc.deviceGeneration = pRenderer->GetDeviceGeneration();
	SUIDisplayContext displayContext;
	if (pRenderer->GetActiveDisplayContext(displayContext))
	{
		desc.displayContext = displayContext.id;
	}
	desc.viewportWidth = frame.viewportWidth;
	desc.viewportHeight = frame.viewportHeight;
	const float safeDpiScale = std::max(0.01f, frame.dpiScale);
	desc.logicalWidth = static_cast<float>(frame.viewportWidth) / safeDpiScale;
	desc.logicalHeight = static_cast<float>(frame.viewportHeight) / safeDpiScale;
	desc.dpiScale = frame.dpiScale;
	desc.safeArea.left = frame.safeArea.left;
	desc.safeArea.top = frame.safeArea.top;
	desc.safeArea.right = frame.safeArea.right;
	desc.safeArea.bottom = frame.safeArea.bottom;
	desc.renderTarget = frame.renderTarget;
	switch (frame.colorSpace)
	{
	case FRenderFrame::EColorSpace::Linear: desc.colorSpace = EUIColorSpace::Linear; break;
	case FRenderFrame::EColorSpace::Hdr10: desc.colorSpace = EUIColorSpace::Hdr10; break;
	default: desc.colorSpace = EUIColorSpace::Srgb; break;
	}
	SUIFrameCounts counts;
	counts.vertexCount = static_cast<uint32>(vertices.size());
	counts.indexCount = static_cast<uint32>(indices.size());
	counts.commandCount = static_cast<uint32>(commands.size());
	counts.constantsSize = static_cast<uint32>(commands.size() * sizeof(SUICommandConstants));
	counts.textureReferenceCount = static_cast<uint32>(textureReferences.size());
	TUIFrameHandle handle = 0;
	SUIFrameWriteView view;
	if (!pRenderer->AcquireFrame(desc, counts, handle, view)) return false;
	for (size_t index = 0; index < vertices.size(); ++index)
	{
		view.pVertices[index].position = Vec2(vertices[index].position.x, vertices[index].position.y);
		view.pVertices[index].uv = Vec2(vertices[index].uv.x, vertices[index].uv.y);
		view.pVertices[index].color = vertices[index].color;
	}
	std::copy(indices.begin(), indices.end(), view.pIndices);
	for (size_t index = 0; index < commands.size(); ++index)
	{
		const FDrawCommand& source = commands[index];
		SUIDrawCommand& target = view.pCommands[index];
		// AcquireFrame reuses command storage. Reset every field before encoding so
		// state that only applies to a clipped command (most notably scissor x/y)
		// cannot leak into an unclipped command in a later frame.
		target = SUIDrawCommand{};
		target.firstIndex = source.firstIndex;
		target.indexCount = source.indexCount;
		target.texture = source.state.texture;
		target.blend = ToUiBlend(source.state.blendMode);
		target.stencilRef = source.state.stencilReference;
		target.constantsOffset = static_cast<uint32>(index * sizeof(SUICommandConstants));
		// Commands without a soft clip still upload this block. Zero softness
		// explicitly disables every soft edge in UI2DSoftClipCoverage; leaving the
		// block uninitialized can randomly reject the entire primitive.
		SUICommandConstants constants{};
		switch (source.state.maskOperation)
		{
		case FDrawState::EMaskOperation::Push: target.maskOp = EUIMaskOp::Push; break;
		case FDrawState::EMaskOperation::Pop: target.maskOp = EUIMaskOp::Pop; break;
		case FDrawState::EMaskOperation::Test: target.maskOp = EUIMaskOp::Test; break;
		default: target.maskOp = EUIMaskOp::None; break;
		}
		switch (source.state.shader)
		{
		case FDrawState::EShader::Alpha: target.shader = EUIShaderVariant::Alpha; break;
		case FDrawState::EShader::SdfText: target.shader = EUIShaderVariant::SdfText; break;
		case FDrawState::EShader::Composite: target.shader = EUIShaderVariant::Composite; break;
		default: target.shader = EUIShaderVariant::Rgba; break;
		}
		if (source.state.clip.enabled)
		{
			const float left = source.state.clip.rectangle.x;
			const float top = source.state.clip.rectangle.y;
			const float right = left + source.state.clip.rectangle.width;
			const float bottom = top + source.state.clip.rectangle.height;
			const float scissorLeft = std::max(0.0f,
				std::min(static_cast<float>(frame.viewportWidth), left));
			const float scissorTop = std::max(0.0f,
				std::min(static_cast<float>(frame.viewportHeight), top));
			const float scissorRight = std::max(0.0f,
				std::min(static_cast<float>(frame.viewportWidth), right));
			const float scissorBottom = std::max(0.0f,
				std::min(static_cast<float>(frame.viewportHeight), bottom));
			target.scissor.x = static_cast<int32>(std::floor(scissorLeft));
			target.scissor.y = static_cast<int32>(std::floor(scissorTop));
			target.scissor.width = std::max(0,
				static_cast<int32>(std::ceil(scissorRight)) - target.scissor.x);
			target.scissor.height = std::max(0,
				static_cast<int32>(std::ceil(scissorBottom)) - target.scissor.y);
			constants.softClipRectangle = Vec4(left, top, right, bottom);
			constants.softClipSoftness = Vec4(source.state.clip.softness.left,
				source.state.clip.softness.top, source.state.clip.softness.right,
				source.state.clip.softness.bottom);
		}
		else
		{
			target.scissor.x = 0;
			target.scissor.y = 0;
			target.scissor.width = static_cast<int32>(frame.viewportWidth);
			target.scissor.height = static_cast<int32>(frame.viewportHeight);
		}
		std::memcpy(view.pConstants + target.constantsOffset, &constants, sizeof(constants));
	}
	std::copy(textureReferences.begin(), textureReferences.end(), view.pTextureReferences);
	pRenderer->SubmitFrame(handle);
	return true;
}

void CCryRuntimeRenderer::EndFrame()
{
}

double CCryClock::GetUiTimeSeconds() const
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	return pEnv != nullptr && pEnv->pTimer != nullptr
		? static_cast<double>(pEnv->pTimer->GetAsyncCurTime()) : 0.0;
}

FAudioHandle CCryAudioBackend::Play(const char* logicalPath, float volume)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (logicalPath == nullptr || logicalPath[0] == '\0' || volume <= 0.0f
		|| pEnv == nullptr || pEnv->pAudioSystem == nullptr)
	{
		return 0;
	}
	const CryAudio::ControlId trigger = CryAudio::StringToId(logicalPath);
	if (trigger == CryAudio::InvalidControlId) return 0;
	// CryAudio trigger volume is authored in the audio middleware. The runtime keeps the
	// FairyGUI volume gate (zero means muted); project-specific RTPC scaling can be added
	// without exposing CryAudio types to FairyGUIRuntime.
	pEnv->pAudioSystem->ExecuteTrigger(trigger);
	return static_cast<FAudioHandle>(trigger);
}

void CCryAudioBackend::Stop(FAudioHandle handle)
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (handle != 0 && pEnv != nullptr && pEnv->pAudioSystem != nullptr)
		pEnv->pAudioSystem->StopTrigger(static_cast<CryAudio::ControlId>(handle));
}

struct CCryJobDispatcher::FSharedState
{
	mutable std::mutex mutex;
	std::condition_variable idle;
	std::deque<std::function<void()>> completions;
	size_t activeJobs = 0;
	bool accepting = true;
};

CCryJobDispatcher::CCryJobDispatcher()
	: m_state(std::make_shared<FSharedState>())
{
}

CCryJobDispatcher::~CCryJobDispatcher()
{
	Shutdown();
}

void CCryJobDispatcher::Dispatch(std::function<void()> work, std::function<void()> completion)
{
	if (!work) return;
	const std::shared_ptr<FSharedState> shared = m_state;
	{
		std::lock_guard<std::mutex> lock(shared->mutex);
		if (!shared->accepting) return;
		++shared->activeJobs;
	}
	using FJobCallbacks = std::pair<std::function<void()>, std::function<void()>>;
	const std::shared_ptr<FJobCallbacks> callbacks = std::make_shared<FJobCallbacks>(
		std::move(work), std::move(completion));
	auto job = [shared, callbacks]()
	{
		callbacks->first();
		{
			std::lock_guard<std::mutex> lock(shared->mutex);
			if (shared->accepting && callbacks->second)
				shared->completions.push_back(std::move(callbacks->second));
			--shared->activeJobs;
		}
		shared->idle.notify_all();
	};
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (pEnv != nullptr && pEnv->pJobManager != nullptr)
	{
		pEnv->pJobManager->AddLambdaJob("FairyGUIAsyncLoad", std::move(job), JobManager::eStreamPriority);
	}
	else
	{
		job();
	}
}

void CCryJobDispatcher::PumpCompletions()
{
	std::deque<std::function<void()>> completions;
	{
		std::lock_guard<std::mutex> lock(m_state->mutex);
		completions.swap(m_state->completions);
	}
	for (std::function<void()>& completion : completions)
	{
		if (completion) completion();
	}
}

void CCryJobDispatcher::Shutdown()
{
	if (!m_state) return;
	std::unique_lock<std::mutex> lock(m_state->mutex);
	if (!m_state->accepting && m_state->activeJobs == 0) return;
	m_state->accepting = false;
	m_state->completions.clear();
	m_state->idle.wait(lock, [this]() { return m_state->activeJobs == 0; });
}

size_t CCryJobDispatcher::PendingCount() const
{
	std::lock_guard<std::mutex> lock(m_state->mutex);
	return m_state->activeJobs + m_state->completions.size();
}

CCryInputSource::~CCryInputSource()
{
	Shutdown();
}

void CCryInputSource::SetPointerConsumer(std::function<void(const FPointerInput&)> consumer)
{
	m_consumer = std::move(consumer);
}

void CCryInputSource::SetKeyConsumer(std::function<void(const FKeyInput&)> consumer)
{
	m_keyConsumer = std::move(consumer);
}

void CCryInputSource::SetTextConsumer(std::function<void(const FTextInput&)> consumer)
{
	m_textConsumer = std::move(consumer);
}

void CCryInputSource::SetImeConsumer(std::function<void(const FImeInput&)> consumer)
{
	m_imeConsumer = std::move(consumer);
}

bool CCryInputSource::Start()
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	// Keyboard input and the editor hardware-mouse bridge can become available
	// at different points during Sandbox startup. Register each channel
	// independently so an early keyboard registration does not permanently
	// prevent pointer input from being connected later.
	if (!m_mouseStarted)
	{
		IHardwareMouse* const pMouse = pEnv != nullptr && pEnv->pSystem != nullptr
			? pEnv->pSystem->GetIHardwareMouse() : nullptr;
		if (pMouse != nullptr)
		{
			pMouse->AddListener(this);
			m_mouseStarted = true;
			CryLogAlways("[FairyGUI] Hardware mouse input connected");
		}
	}
	if (!m_inputStarted && pEnv != nullptr && pEnv->pInput != nullptr)
	{
		pEnv->pInput->AddEventListener(this);
		m_inputStarted = true;
		CryLogAlways("[FairyGUI] Keyboard/text input connected");
	}
	return m_mouseStarted || m_inputStarted;
}

void CCryInputSource::Shutdown()
{
	SSystemGlobalEnvironment* const pEnv = GetCryEnvironment();
	if (m_mouseStarted && pEnv != nullptr && pEnv->pSystem != nullptr)
	{
		if (IHardwareMouse* pMouse = pEnv->pSystem->GetIHardwareMouse())
		{
			pMouse->RemoveListener(this);
		}
	}
	if (m_inputStarted && pEnv != nullptr && pEnv->pInput != nullptr)
		pEnv->pInput->RemoveEventListener(this);
	m_mouseStarted = false;
	m_inputStarted = false;
	m_buttons = 0;
	m_consumer = {};
	m_keyConsumer = {};
	m_textConsumer = {};
	m_imeConsumer = {};
}

void CCryInputSource::OnHardwareMouseEvent(int x, int y, EHARDWAREMOUSEEVENT event, int wheelDelta)
{
	if (!m_consumer)
	{
		return;
	}
	FPointerInput input;
	input.pointerId = 0;
	input.screenPosition = { static_cast<float>(x), static_cast<float>(y) };
	input.wheelDelta = static_cast<float>(wheelDelta);
	constexpr uint32_t leftButton = 1u << 0;
	constexpr uint32_t rightButton = 1u << 1;
	constexpr uint32_t middleButton = 1u << 2;
	switch (event)
	{
	case HARDWAREMOUSEEVENT_MOVE:
		input.type = FPointerInput::EType::Move;
		break;
	case HARDWAREMOUSEEVENT_LBUTTONDOWN:
		m_buttons |= leftButton;
		input.type = FPointerInput::EType::Down;
		break;
	case HARDWAREMOUSEEVENT_LBUTTONUP:
		m_buttons &= ~leftButton;
		input.type = FPointerInput::EType::Up;
		break;
	case HARDWAREMOUSEEVENT_LBUTTONDOUBLECLICK:
		input.type = FPointerInput::EType::DoubleClick;
		break;
	case HARDWAREMOUSEEVENT_RBUTTONDOWN:
		m_buttons |= rightButton;
		input.type = FPointerInput::EType::Down;
		break;
	case HARDWAREMOUSEEVENT_RBUTTONUP:
		m_buttons &= ~rightButton;
		input.type = FPointerInput::EType::Up;
		break;
	case HARDWAREMOUSEEVENT_RBUTTONDOUBLECLICK:
		input.type = FPointerInput::EType::DoubleClick;
		break;
	case HARDWAREMOUSEEVENT_MBUTTONDOWN:
		m_buttons |= middleButton;
		input.type = FPointerInput::EType::Down;
		break;
	case HARDWAREMOUSEEVENT_MBUTTONUP:
		m_buttons &= ~middleButton;
		input.type = FPointerInput::EType::Up;
		break;
	case HARDWAREMOUSEEVENT_MBUTTONDOUBLECLICK:
		input.type = FPointerInput::EType::DoubleClick;
		break;
	case HARDWAREMOUSEEVENT_WHEEL:
		input.type = FPointerInput::EType::Wheel;
		break;
	default:
		return;
	}
	input.buttons = m_buttons;
	m_consumer(input);
}

bool CCryInputSource::OnInputEvent(const SInputEvent& event)
{
	if (!m_keyConsumer
		|| (event.deviceType != eIDT_Keyboard && event.deviceType != eIDT_Gamepad)) return false;
	if (event.state != eIS_Pressed && event.state != eIS_Released) return false;
	const EKeyCode key = MapInputKey(event.keyId);
	if (key == EKeyCode::Unknown) return false;
	FKeyInput input;
	input.type = event.state == eIS_Pressed ? FKeyInput::EType::Down : FKeyInput::EType::Up;
	input.key = key;
	input.modifiers = static_cast<uint32_t>(event.modifiers);
	m_keyConsumer(input);
	return false;
}

bool CCryInputSource::OnInputEventUI(const SUnicodeEvent& event)
{
	if (m_textConsumer && event.inputChar != 0) m_textConsumer({ event.inputChar });
	return false;
}
}

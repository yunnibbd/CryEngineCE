#pragma once
#if defined(INCLUDE_VR_RENDERING) && CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
#define CRY_OPENXR_RENDERER 1
#endif
#if defined(CRY_OPENXR_RENDERER)
#include <CrySystem/VR/IOpenXRDevice.h>
#include <CryRenderer/IStereoRenderer.h>

class CD3DOpenXRRenderer final : public IHmdRenderer
{
public:
	CD3DOpenXRRenderer(CryVR::IOpenXRDevice* device, CD3D9Renderer* renderer, CD3DStereoRenderer* stereo);
	~CD3DOpenXRRenderer() override;
	bool Initialize(int width, int height) override;
	void Shutdown() override;
	void ReleaseBuffers() override { Shutdown(); }
	void OnResolutionChanged(int, int) override {} // eye extent remains fixed for this session
	void PrepareFrame(uint64 frameId) override;
	void SubmitFrame() override;
	RenderLayer::CProperties* GetQuadLayerProperties(RenderLayer::EQuadLayers id) override { return &m_properties[id]; }
	RenderLayer::CProperties* GetSceneLayerProperties(RenderLayer::ESceneLayers) override { return nullptr; }
	std::pair<CTexture*, Vec4> GetMirrorTexture(EEyeType eye) const override { return {m_eyes[eye], Vec4(1,1,0,0)}; }

private:
	_smart_ptr<CTexture> MakeTarget(const char* prefix, uint32 index, uint32 width, uint32 height);
	CryVR::IOpenXRDevice* m_device;
	CD3D9Renderer* m_renderer;
	CD3DStereoRenderer* m_stereo;
	std::array<_smart_ptr<CTexture>, 2> m_eyes;
	std::array<_smart_ptr<CTexture>, RenderLayer::eQuadLayers_Total> m_quads;
	std::array<RenderLayer::CProperties, RenderLayer::eQuadLayers_Total> m_properties;
	bool m_initialized = false;
};
#endif

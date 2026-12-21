#include "StdAfx.h"
#include "D3DOpenXR.h"
#if defined(CRY_OPENXR_RENDERER)
#include "D3DStereo.h"

CD3DOpenXRRenderer::CD3DOpenXRRenderer(CryVR::IOpenXRDevice* device, CD3D9Renderer* renderer, CD3DStereoRenderer* stereo)
	: m_device(device), m_renderer(renderer), m_stereo(stereo)
{
	m_device->AddRef();
	for (uint32 i = 0; i < m_properties.size(); ++i)
	{
		m_properties[i].SetId(i);
		m_properties[i].SetType(i == RenderLayer::eQuadLayers_0 ? RenderLayer::eLayer_Quad : RenderLayer::eLayer_Quad_HeadLocked);
		m_properties[i].SetPose(QuatTS(Quat(IDENTITY), Vec3(0, .8f, 0), 1.f));
	}
}

CD3DOpenXRRenderer::~CD3DOpenXRRenderer()
{
	Shutdown();
	m_device->Release();
}

_smart_ptr<CTexture> CD3DOpenXRRenderer::MakeTarget(const char* prefix, uint32 index, uint32 width, uint32 height)
{
	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = width; desc.Height = height; desc.MipLevels = desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT; desc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	ID3D11Texture2D* texture = nullptr;
	if (FAILED(m_renderer->GetDevice()->CreateTexture2D(&desc, nullptr, &texture))) return nullptr;
	stack_string name; name.Format("$OpenXR%s%u_%ux%u", prefix, index, width, height);
	auto target = m_stereo->WrapD3DRenderTarget(static_cast<D3DTexture*>(texture), width, height, desc.Format, name, true);
	texture->Release();
	return target;
}

bool CD3DOpenXRRenderer::Initialize(int width, int height)
{
	if (width <= 0 || height <= 0 || !m_device->InitializeD3D11(m_renderer->GetDevice(), width, height)) return false;
	for (uint32 eye = 0; eye < m_eyes.size(); ++eye)
	{
		m_eyes[eye] = MakeTarget("Eye", eye, width, height);
		if (!m_eyes[eye]) { Shutdown(); return false; }
	}
	for (uint32 quad = 0; quad < m_quads.size(); ++quad)
	{
		m_quads[quad] = MakeTarget("Quad", quad, width, height);
		if (!m_quads[quad]) { Shutdown(); return false; }
	}
	for (uint32 eye = 0; eye < m_eyes.size(); ++eye)
		m_stereo->CreateEyeDisplayContext(CCamera::EEye(eye), {m_eyes[eye]});
	for (uint32 quad = 0; quad < m_quads.size(); ++quad)
		m_stereo->CreateVrQuadLayerDisplayContext(RenderLayer::EQuadLayers(quad), {m_quads[quad]});
	m_initialized = true;
	return true;
}

void CD3DOpenXRRenderer::Shutdown()
{
	if (m_initialized)
	{
		for (auto& e : m_stereo->m_pEyeDisplayContexts) m_stereo->RecreateDisplayContext(e, "", Clr_Empty, {});
		for (auto& e : m_stereo->m_pVrQuadLayerDisplayContexts) m_stereo->RecreateDisplayContext(e, "", Clr_Transparent, {});
	}
	m_initialized = false;
	m_device->ShutdownGraphics();
	for (auto& eye : m_eyes) eye = nullptr;
	for (auto& quad : m_quads) quad = nullptr;
}

void CD3DOpenXRRenderer::PrepareFrame(uint64 frameId)
{
	if (m_initialized) m_device->BeginFrame(frameId);
}

void CD3DOpenXRRenderer::SubmitFrame()
{
	if (!m_initialized) return;
	std::array<CryVR::SOpenXRQuad, RenderLayer::eQuadLayers_Total> quads;
	uint32 count = 0;
	for (uint32 i = 0; i < m_quads.size(); ++i)
	{
		auto& layer = m_properties[i];
		if (layer.IsActive())
		{
			quads[count++] = {m_quads[i]->GetDevTexture()->Get2DTexture(), layer.GetPose(),
			                  layer.GetType() == RenderLayer::eLayer_Quad_HeadLocked, i};
			layer.SetActive(false);
		}
	}
	m_device->SubmitFrame(m_eyes[0]->GetDevTexture()->Get2DTexture(), m_eyes[1]->GetDevTexture()->Get2DTexture(), quads.data(), count);
}
#endif

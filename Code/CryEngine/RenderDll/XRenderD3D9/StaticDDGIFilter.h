// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110

// Editor-only filter for static DDGI cubemaps. Copy a face while the capture context
// still owns its depth buffer. Only filtered texels cross the PCIe bus.
class CStaticDDGIFilter
{
public:
	using Consumer = std::function<bool(size_t, const Vec4*)>;
	bool Init(const std::vector<Vec4>& rays, const std::vector<Vec4>& directions);
	void SetBatch(const float* invSpacing, Consumer consumer)
	{
		m_invSpacing = invSpacing;
		m_consume = std::move(consumer);
	}
	void CopyFace(size_t index, int side, ID3D11Texture2D* color, ID3D11Texture2D* depth, float farPlane);
	bool Drain();

private:
	struct SRead
	{
		_smart_ptr<ID3D11Buffer> data;
		size_t                   probe = 0;
		bool                     pending = false;
	};
	void Read(SRead& slot);

	SRead m_readback[4];
	_smart_ptr<ID3D11ComputeShader> m_shader;
	_smart_ptr<ID3D11Texture2D> m_faces[2];
	_smart_ptr<ID3D11ShaderResourceView> m_inputs[4];
	_smart_ptr<ID3D11Buffer> m_output, m_constants;
	_smart_ptr<ID3D11UnorderedAccessView> m_view;
	UINT m_count = 0;
	const float* m_invSpacing = nullptr;
	Consumer m_consume;
	bool m_failed = false;
};

#endif

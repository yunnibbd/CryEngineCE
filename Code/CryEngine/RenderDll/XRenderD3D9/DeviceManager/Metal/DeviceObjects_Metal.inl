// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

class CDeviceTimestampGroup : public CDeviceTimestampGroup_Base<CDeviceTimestampGroup>
{
public:
	void Init();
	void BeginMeasurement();
	void EndMeasurement();
	uint32 IssueTimestamp(CDeviceCommandList* pCommandList = nullptr);
	bool ResolveTimestamps();
	uint64 GetTime(uint32 timestamp);
	float GetTimeMS(uint32 first, uint32 last);

private:
	NS::SharedPtr<MTL::CounterSampleBuffer> m_pSamples;
	NS::SharedPtr<MTL::CommandBuffer> m_pLastCommand;
	std::array<MTL::CounterResultTimestamp, kMaxTimestamps> m_result;
	uint64 m_clockStart = 0;
	MTL::Timestamp m_gpuStart = 0;
	double m_tickToMS = 0.0;
	uint32 m_count = 0;
	bool m_sampleAtBlit = false;
	bool m_recording = false;
	bool m_resolved = false;
};

class CDeviceRenderPass final : public CDeviceRenderPass_Base
{
private:
	bool UpdateImpl(const CDeviceRenderPassDesc& passDesc) override;

public:
	std::array<ID3D11RenderTargetView*, CDeviceRenderPassDesc::MaxRendertargetCount> m_RenderTargetViews = {};
	std::array<MTL::PixelFormat, CDeviceRenderPassDesc::MaxRendertargetCount> m_RenderTargetFormats = {};
	int m_RenderTargetCount = 0;
	ID3D11DepthStencilView* m_pDepthStencilView = nullptr;
	MTL::PixelFormat m_DepthStencilFormat = MTL::PixelFormatInvalid;
	NS::UInteger m_SampleCount = 1;
};

inline CDeviceCommandListRef CDeviceObjectFactory::GetCoreCommandList() const
{
	return *m_pCoreCommandList;
}

inline D3DResource* CDeviceObjectFactory::GetNullResource(D3D11_RESOURCE_DIMENSION type)
{
	auto* pResource = m_NullResources[type];
	if (pResource)
		pResource->AddRef();
	return pResource;
}

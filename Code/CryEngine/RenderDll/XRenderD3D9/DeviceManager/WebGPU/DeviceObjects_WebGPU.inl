// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

class CDeviceTimestampGroup : public CDeviceTimestampGroup_Base<CDeviceTimestampGroup>
{
public:
	void Init();
	void BeginMeasurement();
	void EndMeasurement();
	uint32 IssueTimestamp(CDeviceCommandList* pCommandList);
	bool ResolveTimestamps();
	uint64 GetTime(uint32 timestamp);
	float GetTimeMS(uint32 first, uint32 last);
};

class CDeviceRenderPass final : public CDeviceRenderPass_Base
{
private:
	virtual bool UpdateImpl(const CDeviceRenderPassDesc& passDesc) override;

public:
	std::array<ID3D11RenderTargetView*, CDeviceRenderPassDesc::MaxRendertargetCount> m_RenderTargetViews;
	int                                                                              m_RenderTargetCount;
	ID3D11DepthStencilView*                                                          m_pDepthStencilView;
};

inline CDeviceCommandListRef CDeviceObjectFactory::GetCoreCommandList() const
{
	return *m_pCoreCommandList;
}

inline D3DResource* CDeviceObjectFactory::GetNullResource(D3D11_RESOURCE_DIMENSION type)
{
	auto* resource = m_NullResources[type];
	if (resource)
		resource->AddRef();
	return resource;
}

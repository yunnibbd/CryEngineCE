// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "TiledShading.h"

#include "D3DPostProcess.h"
#include "D3D_SVO.h"

#include "GraphicsPipeline/TiledLightVolumes.h"
#include "GraphicsPipeline/ScreenSpaceObscurance.h"
#include "GraphicsPipeline/OmniCamera.h"
#include "GraphicsPipeline/ClipVolumes.h"

#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
// Opt-in timing for GI comparisons. This measures the whole tiled dispatch, including
// direct lighting, not the separate SVOGI passes. Never wait for a pending query.
struct CTiledShadingStage::SDispatchTiming
{
	struct SFrame
	{
		_smart_ptr<ID3D11Query> range, start, stop;
		LARGE_INTEGER cpu = {};
		uint32 volumes = 0;
		bool pending = false;
	};
	SFrame frames[12];
	size_t cursor = 0;
	FILE* file = nullptr;
	bool recording = false;

	~SDispatchTiming()
	{
		if (file)
			fclose(file);
	}

	void Begin(uint32 volumes)
	{
		auto* ctx = gcpRendD3D->GetDeviceContext();
		SFrame& frame = frames[cursor];
		if (frame.pending)
		{
			D3D11_QUERY_DATA_TIMESTAMP_DISJOINT range;
			UINT64 start, stop;
			const UINT flags = D3D11_ASYNC_GETDATA_DONOTFLUSH;
			if (ctx->GetData(frame.range, &range, sizeof(range), flags) != S_OK
			    || ctx->GetData(frame.start, &start, sizeof(start), flags) != S_OK
			    || ctx->GetData(frame.stop, &stop, sizeof(stop), flags) != S_OK)
				return;
			if (!range.Disjoint && range.Frequency && stop > start)
				fprintf(file, "%lld,%u,%.6f\n", frame.cpu.QuadPart, frame.volumes, 1000.0 * double(stop - start) / double(range.Frequency));
			frame.pending = false;
		}
		if (!frame.range)
		{
			auto create = [] (D3D11_QUERY type, _smart_ptr<ID3D11Query>& dest)
			{
				D3D11_QUERY_DESC desc = { type, 0 };
				ID3D11Query* query = nullptr;
				gcpRendD3D->GetDevice()->CreateQuery(&desc, &query);
				dest.Assign_NoAddRef(query);
				return query != nullptr;
			};
			if (!create(D3D11_QUERY_TIMESTAMP, frame.start) || !create(D3D11_QUERY_TIMESTAMP, frame.stop)
			    || !create(D3D11_QUERY_TIMESTAMP_DISJOINT, frame.range))
				return;
		}
		if (!file)
		{
			CryPathString path;
			gEnv->pCryPak->AdjustFileName("%USER%/ddgi-tiled-gpu.csv", path, ICryPak::FLAGS_FOR_WRITING);
			file = _wfopen(CryStringUtils::UTF8ToWStr(path.c_str()).c_str(), L"wb");
			if (!file)
				return;
			fprintf(file, "qpc,volumes,tiled_ms\n");
		}
		frame.volumes = volumes;
		QueryPerformanceCounter(&frame.cpu);
		ctx->Begin(frame.range);
		ctx->End(frame.start);
		recording = true;
	}

	void End()
	{
		if (!recording)
			return;
		SFrame& frame = frames[cursor];
		auto* ctx = gcpRendD3D->GetDeviceContext();
		ctx->End(frame.stop);
		ctx->End(frame.range);
		frame.pending = true;
		recording = false;
		cursor = (cursor + 1) % CRY_ARRAY_COUNT(frames);
	}
};
#endif

CTiledShadingStage::CTiledShadingStage(CGraphicsPipeline& graphicsPipeline)
	: CGraphicsPipelineStage(graphicsPipeline)
	, m_passCullingShading(&graphicsPipeline, CComputeRenderPass::eFlags_ReflectConstantBuffersFromShader)
#if defined(CRY_RENDERER_PATH_TRACING)
	, m_passPathTracingNearest(&graphicsPipeline, CComputeRenderPass::eFlags_ReflectConstantBuffersFromShader)
#endif
	, m_passCopyDepth(&graphicsPipeline)
{
}

CTiledShadingStage::~CTiledShadingStage()
{
}

void CTiledShadingStage::Init()
{
#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
	if (!gEnv->IsEditor() && gEnv->pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "ddgiGPUStats"))
		m_dispatchTiming.reset(new SDispatchTiming());
#endif
	m_pPerViewConstantBuffer = gcpRendD3D->m_DevBufMan.CreateConstantBuffer(sizeof(HLSL_PerViewGlobalConstantBuffer));
	if (m_pPerViewConstantBuffer) m_pPerViewConstantBuffer->SetDebugName("TiledShadingStage Per-View CB");
}

void CTiledShadingStage::Execute()
{
	ExecuteInternal(nullptr);
}

#if defined(CRY_RENDERER_PATH_TRACING)
bool CTiledShadingStage::ExecutePathTracingNearest(CTexture* nearestDepth)
{
	return nearestDepth && ExecuteInternal(nearestDepth);
}
#endif

bool CTiledShadingStage::ExecuteInternal(CTexture* nearestDepth)
{
#if defined(CRY_RENDERER_PATH_TRACING)
	auto& pass=nearestDepth ? m_passPathTracingNearest : m_passCullingShading;
#else
	auto& pass=m_passCullingShading;
#endif
	FUNCTION_PROFILER_RENDERER();
	PROFILE_LABEL_SCOPE("TILED_SHADING");

	auto* clipVolumes = m_graphicsPipeline.GetStage<CClipVolumesStage>();
	auto* tiledLights = m_graphicsPipeline.GetStage<CTiledLightVolumesStage>();
	auto* ssObscurance = m_graphicsPipeline.GetStage<CScreenSpaceObscuranceStage>();

#if (CRY_RENDERER_DIRECT3D >= 110) && (CRY_RENDERER_DIRECT3D < 120)
	// on dx11, some input resources might still be bound as render targets.
	// dx11 will then just ignore the bind call
	ClearDeviceOutputState();
#endif

	int screenWidth = GetViewport().width;
	int screenHeight = GetViewport().height;
	int gridWidth = screenWidth;
	int gridHeight = screenHeight;

	if (m_graphicsPipeline.GetVrProjectionManager()->IsMultiResEnabledStatic())
		m_graphicsPipeline.GetVrProjectionManager()->GetProjectionSize(screenWidth, screenHeight, gridWidth, gridHeight);

	bool bSeparateCullingPass = tiledLights->IsSeparateVolumeListGen();

	if (CRenderer::CV_r_DeferredShadingTiled == eDeferredMode_Disabled || CRenderer::CV_r_GraphicsPipelineMobile)
		return false;

	uint64 rtFlags = 0;
#if defined(CRY_RENDERER_PATH_TRACING)
	if (nearestDepth)
	{
		rtFlags |= g_HWSR_MaskBit[HWSR_SAMPLE5];
		pass.SetTexture(13,nearestDepth);
	}
#endif
	if (CRenderer::CV_r_DeferredShadingTiled > 1)   // Tiled deferred
		rtFlags |= g_HWSR_MaskBit[HWSR_SAMPLE0];
	if (CRenderer::CV_r_DeferredShadingTiledDebug == 2)  // Light coverage visualization
		rtFlags |= g_HWSR_MaskBit[HWSR_SAMPLE2];
	if (bSeparateCullingPass)
		rtFlags |= g_HWSR_MaskBit[HWSR_SAMPLE1];
	if (CRenderer::CV_r_SSReflections)
		rtFlags |= g_HWSR_MaskBit[HWSR_SAMPLE3];
	if (CRenderer::CV_r_DeferredShadingSSS)
		rtFlags |= g_HWSR_MaskBit[HWSR_SAMPLE4];

#if defined(FEATURE_SVO_GI)
	if (CSvoRenderer::GetInstance()->IsActive())
	{
		bool bSpecularTargetIsReady = false;
		int nModeGI = CSvoRenderer::GetInstance()->GetIntegratioMode(bSpecularTargetIsReady);

		if (nModeGI == 0 && CSvoRenderer::GetInstance()->GetUseLightProbes())
		{
			// AO modulates diffuse and specular
			rtFlags |= g_HWSR_MaskBit[HWSR_CUBEMAP0];
		}
		else
		{
			// GI replaces diffuse
			rtFlags |= g_HWSR_MaskBit[HWSR_DECAL_TEXGEN_2D];

			// GI replaces specular
			if (bSpecularTargetIsReady)
				rtFlags |= g_HWSR_MaskBit[HWSR_CUBEMAP0];
		}
	}
#endif

	rtFlags |= m_graphicsPipeline.GetVrProjectionManager()->GetRTFlags();

	CTexture* texClipVolumeIndex = m_graphicsPipelineResources.m_pTexClipVolumes;
	CTexture* pTexCaustics = tiledLights->IsCausticsVisible() ? m_graphicsPipelineResources.m_pTexSceneTargetR11G11B10F[1] : CRendererResources::s_ptexBlack;
	CTexture* pTexAOColorBleed = ssObscurance->IsColorBleeding() ? m_graphicsPipelineResources.m_pTexAOColorBleed : CRendererResources::s_ptexBlack;
	CTexture* pTexBentNormals = ssObscurance->IsObscuring() ? m_graphicsPipelineResources.m_pTexSceneNormalsBent : CRendererResources::s_ptexMedian;

	CTexture* pTexGiDiff = CRendererResources::s_ptexBlack;
	CTexture* pTexGiSpec = CRendererResources::s_ptexBlack;

#if defined(FEATURE_SVO_GI)
	if (CSvoRenderer::GetInstance()->IsActive())
	{
		if (CSvoRenderer::GetInstance()->GetDiffuseFinRT())
			pTexGiDiff = (CTexture*)CSvoRenderer::GetInstance()->GetDiffuseFinRT();
		if (CSvoRenderer::GetInstance()->GetSpecularFinRT())
			pTexGiSpec = (CTexture*)CSvoRenderer::GetInstance()->GetSpecularFinRT();
	}
#endif

#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
	const bool cubemap = (m_graphicsPipeline.GetRenderFlags() & SHDF_CUBEMAPGEN) != 0;
	const auto& probeAtlas = gcpRendD3D->GetStaticDDGI().GetProbeAtlas(cubemap);
	const CStaticDDGI::SProbeVolume* visibleVolumes[CStaticDDGI::MaxVolumes];
	uint32 visibleCount = 0;
	if (probeAtlas.texture)
	{
		if (probeAtlas.volumeCount == 1)
			visibleVolumes[visibleCount++] = &probeAtlas.volumes[0];
		else
		{
			const auto& camera = m_pRenderView->GetCamera(CCamera::eEye_Left);
			const bool stereo = m_pRenderView->GetViewInfoCount() > 1;
			for (uint32 i = 0; i < probeAtlas.volumeCount; ++i)
			{
				const auto& volume = probeAtlas.volumes[i];
				if (camera.IsAABBVisible_F(volume.bounds)
				    || (stereo && m_pRenderView->GetCamera(CCamera::eEye_Right).IsAABBVisible_F(volume.bounds)))
					visibleVolumes[visibleCount++] = &volume;
			}
		}
	}
	const bool useStaticDDGI = visibleCount != 0;
	uint32 rotatedVolumes = 0;
	uint32 relocatedVolumes = 0;
	for (uint32 i = 0; i < visibleCount; ++i)
	{
		const auto& volume = *visibleVolumes[i];
		if (volume.rotation.v.GetLengthSquared() > 0.f)
			rotatedVolumes |= 1u << i;
		if (volume.hasRelocatedProbes)
			relocatedVolumes |= 1u << i;
	}
	const bool customPlacement = (rotatedVolumes | relocatedVolumes) != 0;
	const bool useSingleGrid = !customPlacement && visibleCount == 1 && visibleVolumes[0]->gridSizeAndOffset.w == 0.f;
	const bool useVolumePair = !customPlacement && visibleCount == 2;
	if (useStaticDDGI)
		pTexGiDiff = probeAtlas.texture.get();
	// The visible volumes can change the shader technique without replacing the atlas.
	const bool shadingDirty = pass.IsDirty(rtFlags, pTexCaustics->GetID(), pTexGiDiff->GetID(), pTexGiSpec->GetID(),
	                                                       pTexAOColorBleed->GetID(), useSingleGrid, useVolumePair, customPlacement);
#else
	const bool shadingDirty = pass.IsDirty(rtFlags, pTexCaustics->GetID(), pTexGiDiff->GetID(), pTexGiSpec->GetID(), pTexAOColorBleed->GetID());
#endif

	if (shadingDirty)
	{
		static CCryNameTSCRC techTiledShading("TiledDeferredShading");
#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
		static CCryNameTSCRC techStaticDDGI("TiledStaticDDGI");
		static CCryNameTSCRC techStaticDDGIPair("TiledStaticDDGIPair");
		static CCryNameTSCRC techStaticDDGIVolumes("TiledStaticDDGIVolumes");
		static CCryNameTSCRC techStaticDDGIPlacement("TiledStaticDDGIProbePlacement");
		const CCryNameTSCRC* technique = &techTiledShading;
		if (customPlacement)
			technique = &techStaticDDGIPlacement;
		else if (useStaticDDGI)
			technique = useSingleGrid ? &techStaticDDGI : (useVolumePair ? &techStaticDDGIPair : &techStaticDDGIVolumes);
		pass.SetTechnique(CShaderMan::s_shDeferredShading, *technique, rtFlags);
#else
		pass.SetTechnique(CShaderMan::s_shDeferredShading, techTiledShading, rtFlags);
#endif

		pass.SetOutputUAV(0, tiledLights->GetTiledTranspLightMaskBuffer());
		pass.SetOutputUAV(1, m_graphicsPipelineResources.m_pTexHDRTarget);
		pass.SetOutputUAV(2, m_graphicsPipelineResources.m_pTexSceneTargetR11G11B10F[0]);

		pass.SetSampler(15, EDefaultSamplerStates::TrilinearClamp);

		pass.SetTexture(0, m_graphicsPipelineResources.m_pTexLinearDepth);
		pass.SetTexture(1, m_graphicsPipelineResources.m_pTexSceneNormalsMap);
		pass.SetTexture(2, m_graphicsPipelineResources.m_pTexSceneSpecular);
		pass.SetTexture(3, m_graphicsPipelineResources.m_pTexSceneDiffuse);
		pass.SetTexture(4, m_graphicsPipelineResources.m_pTexShadowMask);
		pass.SetTexture(5, pTexBentNormals);
		pass.SetTexture(6, m_graphicsPipelineResources.m_pTexHDRTargetMaskedScaled[0][0]);
		pass.SetTexture(7, CRendererResources::s_ptexEnvironmentBRDF);
		pass.SetTexture(8, texClipVolumeIndex);
		pass.SetTexture(9, pTexAOColorBleed);
		pass.SetTexture(10, pTexGiDiff);
		pass.SetTexture(11, pTexGiSpec);
		pass.SetTexture(12, pTexCaustics);
		
		pass.SetBuffer(16, bSeparateCullingPass ? tiledLights->GetTiledOpaqueLightMaskBuffer() : tiledLights->GetLightCullInfoBuffer());
		pass.SetBuffer(17, tiledLights->GetLightShadeInfoBuffer());
		pass.SetBuffer(18, clipVolumes->GetClipVolumeInfoBuffer());
		pass.SetTexture(19, tiledLights->GetSpecularProbeAtlas());
		pass.SetTexture(20, tiledLights->GetDiffuseProbeAtlas());
		pass.SetTexture(21, tiledLights->GetProjectedLightAtlas());

		pass.SetTexture(48, CRendererResources::s_ptexLTC1);
		pass.SetTexture(49, CRendererResources::s_ptexLTC2);

		m_pTexGiDiff = pTexGiDiff;
		m_pTexGiSpec = pTexGiSpec;
	}

	SRenderViewport viewport(0, 0, screenWidth, screenHeight);
	SRenderViewInfo viewInfo[2];
	size_t viewInfoCount = m_graphicsPipeline.GenerateViewInfo(viewInfo);
	m_graphicsPipeline.GeneratePerViewConstantBuffer(viewInfo, viewInfoCount, m_pPerViewConstantBuffer, &viewport);
	pass.SetInlineConstantBuffer(eConstantBufferShaderSlot_PerView, m_pPerViewConstantBuffer);

	pass.BeginConstantUpdate();
	{
		const auto& projMatrix = viewInfo[0].projMatrix;
		static CCryNameR projParamsName("ProjParams");
		Vec4 projParams(projMatrix.m00, projMatrix.m11, projMatrix.m20, projMatrix.m21);
		pass.SetConstant(projParamsName, projParams);

		static CCryNameR screenSizeName("ScreenSize");
		float fScreenWidth = (float)screenWidth;
		float fScreenHeight = (float)screenHeight;
		Vec4 screenSize(fScreenWidth, fScreenHeight, 1.0f / fScreenWidth, 1.0f / fScreenHeight);
		pass.SetConstant(screenSizeName, screenSize);

		static CCryNameR worldViewPosName("WorldViewPos");
		Vec4 worldViewPosParam(viewInfo[0].cameraOrigin, 0);
		pass.SetConstant(worldViewPosName, worldViewPosParam);

		SD3DPostEffectsUtils::UpdateFrustumCorners(m_graphicsPipeline);
		static CCryNameR frustumTLName("FrustumTL");
		Vec4 frustumTL(SD3DPostEffectsUtils::m_vLT.x, SD3DPostEffectsUtils::m_vLT.y, SD3DPostEffectsUtils::m_vLT.z, 0);
		pass.SetConstant(frustumTLName, frustumTL);
		static CCryNameR frustumTRName("FrustumTR");
		Vec4 frustumTR(SD3DPostEffectsUtils::m_vRT.x, SD3DPostEffectsUtils::m_vRT.y, SD3DPostEffectsUtils::m_vRT.z, 0);
		pass.SetConstant(frustumTRName, frustumTR);
		static CCryNameR frustumBLName("FrustumBL");
		Vec4 frustumBL(SD3DPostEffectsUtils::m_vLB.x, SD3DPostEffectsUtils::m_vLB.y, SD3DPostEffectsUtils::m_vLB.z, 0);
		pass.SetConstant(frustumBLName, frustumBL);

		static CCryNameR sunDirName("SunDir");
		static CCryNameR sunColorName("SunColor");

		pass.SetConstant(sunDirName, Vec4(m_pRenderView->GetSunLightDirection(), TiledShading_SunDistance));
		pass.SetConstant(sunColorName, m_pRenderView->GetSunLightColor());

		static CCryNameR ssdoParamsName("SSDOParams");
		Vec4 ssdoParams(CRenderer::CV_r_ssdoAmountDirect, CRenderer::CV_r_ssdoAmountAmbient, CRenderer::CV_r_ssdoAmountReflection, 0);
#if defined(FEATURE_SVO_GI)
		if (CSvoRenderer::GetInstance()->IsActive())
			ssdoParams *= CSvoRenderer::GetInstance()->GetSsaoAmount();
#endif
		Vec4 ssdoNullParams(0, 0, 0, 0);
		pass.SetConstant(ssdoParamsName, CRenderer::CV_r_ssdo ? ssdoParams : ssdoNullParams);

#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
		if (useStaticDDGI)
		{
			static const CCryNameR invAtlasSizeName("StaticDDGIInvAtlasSize");
			static const CCryNameR samplingName("StaticDDGISampling");
			pass.SetConstant(invAtlasSizeName, probeAtlas.inverseTextureSize);
			pass.SetConstant(samplingName, probeAtlas.sampling);
			const Vec3 cameraOrigin = viewInfo[0].cameraOrigin;
			if (!useSingleGrid)
			{
				static const CCryNameR originsName("StaticDDGIVolumeOrigins");
				static const CCryNameR gridSizesName("StaticDDGIVolumeGridSizes");
				static const CCryNameR paramsName("StaticDDGIVolumeParams");
				Vec4 origins[CStaticDDGI::MaxVolumes];
				Vec4 gridSizes[CStaticDDGI::MaxVolumes];
				Vec4 rotations[CStaticDDGI::MaxVolumes];
				for (uint32 i = 0; i < visibleCount; ++i)
				{
					const auto& volume = *visibleVolumes[i];
					const Vec4& origin = volume.originAndInvSpacing;
					origins[i] = Vec4(cameraOrigin - Vec3(origin.x, origin.y, origin.z), origin.w);
					gridSizes[i] = volume.gridSizeAndOffset;
					if (customPlacement)
						rotations[i] = Vec4(volume.rotation.v, volume.rotation.w);
					if (volume.hasRelocatedProbes)
					{
						// Only the DDGI placement technique decodes this. Three bytes fit
						// exactly in a float and keep the shared lighting constants unchanged.
						static_assert(StaticDDGI::MaxAxis <= 255, "Probe coordinates must fit one byte");
						for (int axis = 0; axis < 3; ++axis)
							gridSizes[i][axis] = float(uint32(gridSizes[i][axis]) | (uint32(volume.relocationMin[axis]) << 8)
							                           | (uint32(volume.relocationMax[axis]) << 16));
					}
				}
				pass.SetConstantArray(originsName, origins, visibleCount);
				pass.SetConstantArray(gridSizesName, gridSizes, visibleCount);
				pass.SetConstant(paramsName, Vec4(float(visibleCount), float(rotatedVolumes), float(relocatedVolumes), 0.f));
				if (customPlacement)
				{
					static const CCryNameR rotationsName("StaticDDGIVolumeRotations");
					pass.SetConstantArray(rotationsName, rotations, visibleCount);
				}
			}
			else
			{
				static const CCryNameR gridOriginName("StaticDDGIOrigin");
				static const CCryNameR gridSizeName("StaticDDGIGridSize");
				const auto& volume = *visibleVolumes[0];
				const Vec4& origin = volume.originAndInvSpacing;
				pass.SetConstant(gridOriginName, Vec4(cameraOrigin - Vec3(origin.x, origin.y, origin.z), origin.w));
				pass.SetConstant(gridSizeName, volume.gridSizeAndOffset);
			}
		}
#endif
	}

	if (m_graphicsPipeline.GetVrProjectionManager()->IsMultiResEnabledStatic())
	{
		auto constantBuffer = m_graphicsPipeline.GetVrProjectionManager()->GetProjectionConstantBuffer(screenWidth, screenHeight);
		pass.SetInlineConstantBuffer(eConstantBufferShaderSlot_VrProjection, constantBuffer);
	}

	pass.SetDispatchSize(
		tiledLights->GetDispatchSizeX(),
		tiledLights->GetDispatchSizeY(),
		1);

	{
		PROFILE_LABEL_SCOPE("SHADING");
		// Prepare buffers and textures which have been used in the z-pass and post-processes for use in the compute queue
		// Reduce resource state switching by requesting the most inclusive resource state
		pass.PrepareResourcesForUse(GetDeviceObjectFactory().GetCoreCommandList());

		{
			const bool bAsynchronousCompute = CRenderer::CV_r_D3D12AsynchronousCompute & BIT((eStage_TiledShading - eStage_FIRST_ASYNC_COMPUTE)) ? true : false;
			SScopedComputeCommandList computeCommandList(bAsynchronousCompute);

#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
			if (m_dispatchTiming && !cubemap && !m_pRenderView->IsRecursive())
				m_dispatchTiming->Begin(visibleCount);
#endif
			pass.Execute(computeCommandList, EShaderStage_All);
#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
			if (m_dispatchTiming)
				m_dispatchTiming->End();
#endif

#if CRY_PLATFORM_DURANGO && (CRY_RENDERER_DIRECT3D >= 110) && (CRY_RENDERER_DIRECT3D < 120)
			// This is needed because of a bug in Durango D3D driver
			ID3DXboxPerformanceContext* const pPerformanceContext = GetDeviceObjectFactory().GetCoreCommandList().GetGraphicsInterface()->GetDX11CommandList()->GetD3D11PerformanceContext();
			pPerformanceContext->InsertWaitUntilIdle(0);
			pPerformanceContext->FlushGpuCacheRange(D3D11_FLUSH_TEXTURE_L2_WRITEBACK, 0, D3D11_FLUSH_GPU_CACHE_RANGE_ALL);
#endif
		}
	}

	const bool ready=pass.HasCompiledDispatch();
	if (!nearestDepth || ready)
		tiledLights->NotifyCausticsInvisible();  // Reset flag
	return ready;
}

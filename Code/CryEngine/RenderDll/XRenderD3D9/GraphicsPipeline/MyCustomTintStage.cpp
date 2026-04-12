#include "StdAfx.h"
#include "MyCustomTintStage.h"

void CMyCustomTintStage::Execute(const ColorF& tintColor)
{
	return;
	CTexture* pSrc = m_graphicsPipelineResources.m_pTexDisplayTargetDst;
	CTexture* pTmp = m_graphicsPipelineResources.m_pTexDisplayTargetSrc;
	CTexture* pDst = m_graphicsPipelineResources.m_pTexDisplayTargetDst;

	if (!pSrc || !pTmp || !pDst)
		return;

	if (pSrc == pTmp)
		return;

	// 先把当前 LDR 结果拷到临时 RT，避免读写同一张纹理
	m_copyPass.Execute(pSrc, pTmp);

	static CCryNameTSCRC techName("TextureToTextureTinted");
	static CCryNameR     paramTint("texToTexParams2");

	if (m_pass.IsDirty(pTmp->GetTextureID(), pDst->GetTextureID()))
	{
		m_pass.SetPrimitiveFlags(CRenderPrimitive::eFlags_ReflectShaderConstants_PS);
		m_pass.SetPrimitiveType(CRenderPrimitive::ePrim_ProceduralTriangle);
		m_pass.SetTechnique(CShaderMan::s_shPostEffects, techName, 0);
		m_pass.SetRenderTarget(0, pDst);
		m_pass.SetState(GS_NODEPTHTEST);
		m_pass.SetTexture(0, pTmp);
		m_pass.SetSampler(0, EDefaultSamplerStates::PointClamp);
		m_pass.SetRequirePerViewConstantBuffer(true);
	}

	m_pass.BeginConstantUpdate();
	m_pass.SetConstant(paramTint, Vec4(tintColor.r, tintColor.g, tintColor.b, tintColor.a), eHWSC_Pixel);

	m_pass.Execute();
}
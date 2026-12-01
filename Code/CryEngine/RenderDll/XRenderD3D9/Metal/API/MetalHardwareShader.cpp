// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

bool CHWShader_D3D::mfActivateMetal(SHWSInstance* pInstance, CShader* pShader, uint32 flags)
{
	if (pInstance->m_Handle.m_pShader)
		return pInstance->m_Handle.m_pShader->GetHandle() != nullptr;
	if (pInstance->m_Handle.m_bStatus == 1)
		return false;

	const auto& id = pInstance->m_Ident;
	string key;
	key.Format("%s/%s/(rt%" PRIx64 ")(md%x)(mdv%x)(gl%" PRIx64 ")(pss%" PRIx64 ")",
		pShader->GetName(), m_EntryFunc.c_str(), id.m_RTMask, id.m_MDMask, id.m_MDVMask, id.m_GLMask, id.m_pipelineState.opaque);
	if (id.m_LightMask)
		key.append(string().Format("(lt%x)", id.m_LightMask));
	const auto* pProgram = NCryMetal::CShaderLibrary::GetInstance().FindVariant(key.c_str());
	if (!pProgram || !pProgram->function || !pProgram->pInterfaceData)
	{
		string request;
		string name = GetName();
		name = name.substr(0, name.find('('));
		SShaderCombIdent requestId(m_nMaskGenFX, id);
		gRenDev->m_cEF.mfInsertNewCombination(requestId, m_eSHClass, name.c_str(), 0, &request, false);
		CryLogAlways("Missing cooked Metal shader %s: %s", key.c_str(), request.c_str());
#if !defined(_RELEASE)
		if (gEnv->pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "metalshaderdump"))
		{
			TArray<char> source;
			std::vector<SCGBind> bindings;
			if (mfGenerateScript(pShader, pInstance, bindings, flags, source))
			{
				const string path = string("%USER%/MetalCG/") + key + ".hlsl";
				auto* pPak = gEnv->pCryPak;
				if (FILE* output = pPak->FOpen(path.c_str(), "wb"))
				{
					pPak->FWrite(source.Data(), 1, strlen(source.Data()), output);
					pPak->FClose(output);
				}
			}
		}
#endif
		pInstance->m_Handle.SetNonCompilable();
		return false;
	}

	Spirv::CShaderReflection reflection;
	const auto& interfaceData = *pProgram->pInterfaceData;
	if (!reflection.Read(interfaceData.data(), interfaceData.size()))
		return false;
	pInstance->m_eClass = m_eSHClass;
	mfCreateBinds(pInstance->m_pBindVars, &reflection, interfaceData.size());
	mfGatherFXParameters(pInstance, pInstance->m_pBindVars, this, 0, pShader);
	if (m_eSHClass == eHWSC_Vertex)
	{
		NCryMetal::CBlob signature(interfaceData.size());
		memcpy(signature.GetBufferPointer(), interfaceData.data(), interfaceData.size());
		mfVertexFormat(pInstance, this, &signature, &reflection);
		auto* pSignature = new char[interfaceData.size()];
		memcpy(pSignature, interfaceData.data(), interfaceData.size());
		pInstance->m_Shader.m_pShaderData = pSignature;
		pInstance->m_Shader.m_nDataSize = interfaceData.size();
		if (!(flags & HWSF_PRECACHE) && !pInstance->m_bFallback)
			mfUpdateFXVertexFormat(pInstance, pShader);
	}
	pInstance->m_Handle = SD3DShaderHandle(new NCryMetal::CShader(*pProgram), m_eSHClass, 0);
	return true;
}

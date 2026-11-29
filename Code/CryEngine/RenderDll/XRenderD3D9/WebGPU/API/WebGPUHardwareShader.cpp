#include "StdAfx.h"

bool CHWShader_D3D::mfActivateWebGPU(SHWSInstance* instance, CShader* pShader, uint32 flags)
{
	if (instance->m_Handle.m_pShader)
		return instance->m_Handle.m_pShader->GetHandle() != nullptr;
	if (instance->m_Handle.m_bStatus == 1)
		return false;

	auto& library = WebGPU::CShaderLibrary::GetInstance();
	const auto& id = instance->m_Ident;
	string key;
	key.Format("%s/%s/(rt%" PRIx64 ")(md%x)(mdv%x)(gl%" PRIx64 ")(pss%" PRIx64 ")",
		pShader->GetName(), m_EntryFunc.c_str(), id.m_RTMask, id.m_MDMask, id.m_MDVMask, id.m_GLMask, id.m_pipelineState.opaque);
	if (id.m_LightMask)
		key.append(string().Format("(lt%x)", id.m_LightMask));
	const auto* program = library.FindVariant(key.c_str());
	if (!program || !program->shader || program->interfaceData.empty())
	{
		// Emit ShaderCacheGen's request format so a missing runtime permutation can be cooked exactly.
		string request;
		string name = GetName();
		name = name.substr(0, name.find('('));
		SShaderCombIdent requestId(m_nMaskGenFX, id);
		gRenDev->m_cEF.mfInsertNewCombination(requestId, m_eSHClass, name.c_str(), 0, &request, false);
		CryLogAlways("Missing cooked WebGPU shader %s: %s", key.c_str(), request.c_str());
		instance->m_Handle.SetNonCompilable();
		return false;
	}

	WebGPU::CShaderReflection reflection;
	const size_t bytes = program->interfaceData.size();
	if (!reflection.Read(program->interfaceData.data(), bytes))
		return false;
	instance->m_eClass = m_eSHClass;
	mfCreateBinds(instance->m_pBindVars, &reflection, bytes);
	mfGatherFXParameters(instance, instance->m_pBindVars, this, 0, pShader);
	if (m_eSHClass == eHWSC_Vertex)
	{
		WebGPU::CBlob blob(bytes);
		memcpy(blob.GetBufferPointer(), program->interfaceData.data(), bytes);
		mfVertexFormat(instance, this, &blob, &reflection);
		auto* signature = new char[bytes];
		memcpy(signature, program->interfaceData.data(), bytes);
		instance->m_Shader.m_pShaderData = signature;
		instance->m_Shader.m_nDataSize = bytes;
		if (!(flags & HWSF_PRECACHE) && !instance->m_bFallback)
			mfUpdateFXVertexFormat(instance, pShader);
	}
	const size_t codeSize = program->source.size();
	instance->m_Handle = SD3DShaderHandle(new WebGPU::CShader(*program), m_eSHClass, codeSize);
	(m_eSHClass == eHWSC_Pixel ? s_nDevicePSDataSize : s_nDeviceVSDataSize) += codeSize;
	return true;
}

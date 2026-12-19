// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "CCryVKShaderReflection.hpp"
#include "../../../../../../../Code/Tools/HLSLCrossCompiler/src/reflect.inl"

#include <sstream>
#include <fstream>
#include <atomic>
#if CRY_PLATFORM_LINUX
	#include <cerrno>
	#include <fcntl.h>
	#include <spawn.h>
	#include <sys/wait.h>
	#include <unistd.h>
#endif

HRESULT D3D10CreateBlob(size_t NumBytes, ID3DBlob** ppBuffer)
{
	*ppBuffer = new CCryVKBlob(NumBytes);
	return S_OK;
}

HRESULT D3DDisassemble(const void* pShader, size_t BytecodeLength, uint32 nFlags, ID3DBlob** ppComments, ID3DBlob** ppDisassembly)
{
	return S_OK;
}

void DumpWarning(const char* str)
{
	CryLogAlways("[Vk Compiler] Warning: %s", str);
	fwrite(str, sizeof(char), strlen(str), stderr);
}

void DumpError(const char* str)
{
	CRY_ASSERT(false, "[Vk Compiler] ERROR: %s", str);
	CryLogAlways("[Vk Compiler] ERROR: %s", str);
	fwrite(str, sizeof(char), strlen(str), stderr);
}
 
// ProjectManager changes the working directory to the project. Win32 does
// not resolve CryPak's %ENGINE% alias, so anchor the tools to the engine.
static bool RunLocalShaderCompiler(const char* relativePath, const char* parameters)
{
#ifdef WIN32
	const std::string file = std::string(gEnv->pSystem->GetRootFolder()) +
		"\\Tools\\RemoteShaderCompiler\\Compiler\\SPIRV\\" + relativePath;
	const std::string directory = file.substr(0, file.find_last_of("\\/"));
	const std::string command = "\"" + file + "\" " + parameters;
	auto app = CryStringUtils::UTF8ToWStr(file.c_str());
	auto cwd = CryStringUtils::UTF8ToWStr(directory.c_str());
	std::wstring args;
	CryStringUtils::UTF8ToWStr(command.c_str(), args);

	SECURITY_ATTRIBUTES security = { sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };
	HANDLE outRead = nullptr, outWrite = nullptr;
	if (!CreatePipe(&outRead, &outWrite, &security, 0))
	{
		DumpError("Failed to create local shader compiler output pipe");
		return false;
	}
	SetHandleInformation(outRead, HANDLE_FLAG_INHERIT, 0);
	STARTUPINFOW startup = {};
	startup.cb = sizeof(startup);
	startup.hStdOutput = startup.hStdError = outWrite;
	startup.dwFlags = STARTF_USESTDHANDLES;
	PROCESS_INFORMATION process = {};
	const BOOL started = CreateProcessW(app.c_str(), &args[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
	                                    nullptr, cwd.c_str(), &startup, &process);
	const DWORD error = started ? ERROR_SUCCESS : GetLastError();
	CloseHandle(outWrite);
	if (!started)
	{
		CloseHandle(outRead);
		DumpError(("Cannot launch " + file + " (Win32 " + std::to_string(error) + ")").c_str());
		return false;
	}

	// Drain as the child runs. Several compiler processes may inherit the
	// write handle, so do not wait for EOF from unrelated compiles.
	std::string output;
	DWORD wait;
	do
	{
		wait = WaitForSingleObject(process.hProcess, 10);
		DWORD available = 0, bytes = 0;
		char chunk[4096];
		while (PeekNamedPipe(outRead, nullptr, 0, nullptr, &available, nullptr) && available &&
		       ReadFile(outRead, chunk, (std::min)(available, DWORD(sizeof(chunk))), &bytes, nullptr) && bytes)
			output.append(chunk, bytes);
	} while (wait == WAIT_TIMEOUT);

	DWORD exitCode = 0;
	const bool success = wait == WAIT_OBJECT_0 && GetExitCodeProcess(process.hProcess, &exitCode) && exitCode == 0;
	CloseHandle(process.hThread);
	CloseHandle(process.hProcess);
	CloseHandle(outRead);
	if (!success)
	{
		DumpError((file + " exited with " + std::to_string(exitCode) + ": " + output).c_str());
		return false;
	}
	if (!output.empty())
		DumpWarning(output.c_str());
	return true;
#else
	CryFatalError("Cannot run the local shader compiler on this platform.");
	return false;
#endif
}

#if CRY_PLATFORM_LINUX
// The desktop Linux Vulkan renderer uses the same DXC permutation settings
// as Windows. Execute the native compiler without a command shell, and drain
// diagnostics while it runs so concurrent compilation cannot block on a pipe.
static bool RunLinuxShaderCompiler(const char* bundled, const char* systemName, std::vector<std::string> arguments)
{
	std::string executable = std::string(gEnv->pSystem->GetRootFolder()) +
		"/Tools/RemoteShaderCompiler/Compiler/SPIRV/" + bundled;
	if (::access(executable.c_str(), X_OK) != 0)
		executable = systemName;
	arguments.insert(arguments.begin(), executable);
	std::vector<char*> argv;
	for (auto& argument : arguments)
		argv.push_back(argument.data());
	argv.push_back(nullptr);

	int output[2];
	if (::pipe2(output, O_CLOEXEC) != 0)
	{
		DumpError("Failed to create native shader compiler output pipe");
		return false;
	}
	posix_spawn_file_actions_t actions;
	int result = posix_spawn_file_actions_init(&actions);
	pid_t child = -1;
	if (!result)
	{
		result = posix_spawn_file_actions_adddup2(&actions, output[1], STDOUT_FILENO);
		if (!result) result = posix_spawn_file_actions_adddup2(&actions, output[1], STDERR_FILENO);
		if (!result) result = posix_spawn_file_actions_addclose(&actions, output[0]);
		if (!result) result = posix_spawn_file_actions_addclose(&actions, output[1]);
		if (!result) result = posix_spawnp(&child, executable.c_str(), &actions, nullptr, argv.data(), environ);
		posix_spawn_file_actions_destroy(&actions);
	}
	::close(output[1]);
	if (result)
	{
		::close(output[0]);
		DumpError(("Cannot launch " + executable + ": " + std::to_string(result)).c_str());
		return false;
	}
	std::string diagnostics;
	char chunk[4096];
	for (;;)
	{
		const ssize_t bytes = ::read(output[0], chunk, sizeof(chunk));
		if (bytes > 0) diagnostics.append(chunk, size_t(bytes));
		else if (bytes == 0 || errno != EINTR) break;
	}
	::close(output[0]);
	int status = 0;
	pid_t waited;
	do { waited = ::waitpid(child, &status, 0); } while (waited < 0 && errno == EINTR);
	if (waited != child || !WIFEXITED(status) || WEXITSTATUS(status) != 0)
	{
		DumpError((executable + " failed (status " + std::to_string(status) + "): " + diagnostics).c_str());
		return false;
	}
	if (!diagnostics.empty()) DumpWarning(diagnostics.c_str());
	return true;
}
#endif

static const char* GetGLSLANGTargetName(const char* pDxTarget)
{
	if (strncmp(pDxTarget, "vs", 2) == 0)
	{
		return "vert";
	}
	else if (strncmp(pDxTarget, "ps", 2) == 0)
	{
		return "frag";
	}
	else if (strncmp(pDxTarget, "gs", 2) == 0)
	{
		return "geom";
	}
	else if (strncmp(pDxTarget, "ds", 2) == 0)
	{
		return "tesc";
	}
	else if (strncmp(pDxTarget, "hs", 2) == 0)
	{
		return "tese";
	}
	else if (strncmp(pDxTarget, "cs", 2) == 0)
	{
		return "comp";
	}

	return "invalid";
}

#define INPUT_HLSL_FORMAT                    ".in"
#define OUTPUT_SPIRV_FORMAT                  ".out"
#define OUTPUT_HUMAN_READABLE_SPIRV_FORMAT   ".h_spv"
HRESULT D3DCompile(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData, _In_ SIZE_T SrcDataSize, _In_opt_ LPCSTR pSourceName, CONST D3D_SHADER_MACRO* pDefines,
                   _In_opt_ ID3DInclude* pInclude, _In_opt_ LPCSTR pEntrypoint, _In_ LPCSTR pTarget, _In_ UINT Flags1, _In_ UINT Flags2, _Out_ ID3DBlob** ppCode,
                   _Always_(_Outptr_opt_result_maybenull_) ID3DBlob** ppErrorMsgs)
{
	if (!ppCode || !pSrcData || !SrcDataSize || !pEntrypoint || !pTarget)
		return E_INVALIDARG;
	*ppCode = nullptr;
	if (ppErrorMsgs)
		*ppErrorMsgs = nullptr;
	static const char* const szTmpShaderPath = "%USER%/shaders/temp/";
	if (!CryDirectoryExists(szTmpShaderPath))
	{
		gEnv->pCryPak->MakeDir(szTmpShaderPath);
	}
	CryPathString shaderPathWithoutFormat;
	gEnv->pCryPak->AdjustFileName(szTmpShaderPath, shaderPathWithoutFormat, ICryPak::FLAGS_FOR_WRITING);
#if (CRY_PLATFORM_WINDOWS && CRY_RENDERER_VULKAN >= 11) || CRY_PLATFORM_LINUX
	// Every shader permutation has its own compiler input and output. The
	// entry-point name alone is shared by multiple asynchronous compilations.
	static std::atomic<uint64> nextJob{0};
	CryFixedStringT<80> filename;
	#if CRY_PLATFORM_LINUX
	filename.Format("vk_%u_%" PRIu64, unsigned(::getpid()), nextJob.fetch_add(1));
	#else
	filename.Format("vk_%u_%" PRIu64, unsigned(GetCurrentProcessId()), nextJob.fetch_add(1));
	#endif
	shaderPathWithoutFormat += filename.c_str();
	struct TemporaryShaderFiles
	{
		CryPathString path;
		~TemporaryShaderFiles()
		{
			if (CRenderer::CV_r_shadersdebug)
				return;
			#if CRY_PLATFORM_LINUX
			std::remove((path + INPUT_HLSL_FORMAT).c_str());
			std::remove((path + OUTPUT_SPIRV_FORMAT).c_str());
			std::remove((path + OUTPUT_HUMAN_READABLE_SPIRV_FORMAT).c_str());
			#else
			DeleteFileW(CryStringUtils::UTF8ToWStr((path + INPUT_HLSL_FORMAT).c_str()).c_str());
			DeleteFileW(CryStringUtils::UTF8ToWStr((path + OUTPUT_SPIRV_FORMAT).c_str()).c_str());
			DeleteFileW(CryStringUtils::UTF8ToWStr((path + OUTPUT_HUMAN_READABLE_SPIRV_FORMAT).c_str()).c_str());
			#endif
		}
	} temporary{shaderPathWithoutFormat};
#else
	shaderPathWithoutFormat += pSourceName;
	shaderPathWithoutFormat += '_';
	shaderPathWithoutFormat += pEntrypoint;
#endif

	std::ofstream shaderFile;
#if (CRY_PLATFORM_WINDOWS && CRY_RENDERER_VULKAN >= 11) || CRY_PLATFORM_LINUX
	shaderFile.open(shaderPathWithoutFormat + INPUT_HLSL_FORMAT, std::ios::binary);
#else
	shaderFile.open(shaderPathWithoutFormat + INPUT_HLSL_FORMAT);
#endif
	if (!shaderFile.good())
	{
		CRY_ASSERT(shaderFile.good(), ("Cannot create " + shaderPathWithoutFormat + INPUT_HLSL_FORMAT + " shader file.").c_str());
		return E_FAIL;
	}

	shaderFile.write((const char*)pSrcData, SrcDataSize);
	shaderFile.close();

	std::string vkShaderCompiler(CRendererCVars::CV_r_VkShaderCompiler->GetString());
	if (vkShaderCompiler == STR_VK_SHADER_COMPILER_HLSLCC)
	{
		char params[1001];
		cry_sprintf(params, "%s %s \"%s%s\" \"%s%s\"",
			pEntrypoint,
			pTarget,
			shaderPathWithoutFormat.c_str(), OUTPUT_SPIRV_FORMAT,
			shaderPathWithoutFormat.c_str(), INPUT_HLSL_FORMAT
			);

		if (!RunLocalShaderCompiler("V002\\HLSL2SPIRV.exe", params))
			return E_FAIL;
	}
	else if (vkShaderCompiler == STR_VK_SHADER_COMPILER_DXC)
	{
		const bool needsInvertingY = strncmp(pTarget, "vs", 2) == 0 || strncmp(pTarget, "ds", 2) == 0 || strncmp(pTarget, "gs", 2) == 0;

	#if CRY_PLATFORM_LINUX
		std::string profile = pTarget;
		if (profile.size() == 6 && profile[2] == '_' && profile[3] == '5')
			profile = profile.substr(0, 3) + "6_0";
		std::vector<std::string> args = { CRenderer::CV_r_shadersdebug == 3 ? "-Od" : "-O3",
			"-HV", "2018", "-Zpr", "-spirv", "-no-warnings", "-E", pEntrypoint, "-T", profile,
			"-Fo", (shaderPathWithoutFormat + OUTPUT_SPIRV_FORMAT).c_str() };
		if (needsInvertingY) args.push_back("-fvk-invert-y");
		if (CRenderer::CV_r_shadersdebug)
		{
			args.push_back("-Fc");
			args.push_back((shaderPathWithoutFormat + OUTPUT_HUMAN_READABLE_SPIRV_FORMAT).c_str());
		}
		args.push_back((shaderPathWithoutFormat + INPUT_HLSL_FORMAT).c_str());
		if (!RunLinuxShaderCompiler("V006/dxc/linux_x64/bin/dxc", "dxc", std::move(args)))
			return E_FAIL;
	#elif CRY_PLATFORM_WINDOWS && CRY_RENDERER_VULKAN >= 11
		string profile = pTarget;
		// DXC promotes the legacy profiles anyway. Specify the intended
		// profile and legacy CryFX language version explicitly.
		if (profile.size() == 6 && profile[2] == '_' && profile[3] == '5')
			profile = profile.substr(0, 3) + "6_0";
		CryFixedStringT<4096> params;
		params.Format(" %s %s -HV 2018 -Zpr -spirv -no-warnings -E %s -T %s -Fo \"%s%s\"",
			needsInvertingY ? "-fvk-invert-y" : "",
			CRenderer::CV_r_shadersdebug == 3 ? "-Od" : "-O3",
			pEntrypoint,
			profile.c_str(),
			shaderPathWithoutFormat.c_str(), OUTPUT_SPIRV_FORMAT);

		// Assembly listings are only needed when debugging a shader.
		CryFixedStringT<2048> argument;
		if (CRenderer::CV_r_shadersdebug)
		{
			argument.Format(" -Fc \"%s%s\"", shaderPathWithoutFormat.c_str(), OUTPUT_HUMAN_READABLE_SPIRV_FORMAT);
			params += argument.c_str();
		}
		argument.Format(" \"%s%s\"", shaderPathWithoutFormat.c_str(), INPUT_HLSL_FORMAT);
		params += argument.c_str();
		if (!RunLocalShaderCompiler("V006\\dxc\\dxc.exe", params.c_str()))
			return E_FAIL;
#else
		char params[1001];
		cry_sprintf(params, " %s %s -Zpr -spirv -no-warnings -E %s -T %s -Fo \"%s%s\" -Fc \"%s%s\" \"%s%s\"",
			needsInvertingY ? "-fvk-invert-y" : "",
			CRenderer::CV_r_shadersdebug == 3 ? "-Od" : "-O3", pEntrypoint,pTarget,
			shaderPathWithoutFormat.c_str(), OUTPUT_SPIRV_FORMAT,
			shaderPathWithoutFormat.c_str(), OUTPUT_HUMAN_READABLE_SPIRV_FORMAT,
			shaderPathWithoutFormat.c_str(), INPUT_HLSL_FORMAT);
		if (!RunLocalShaderCompiler("V006\\dxc\\dxc.exe", params))
			return E_FAIL;
#endif
	}
	else if (vkShaderCompiler == STR_VK_SHADER_COMPILER_GLSLANG)
	{
		std::string targetEnv = "vulkan1.0";
		
		const bool needsInvertingY = strncmp(pTarget, "vs", 2) == 0 || strncmp(pTarget, "ds", 2) == 0 || strncmp(pTarget, "gs", 2) == 0;

		char params[1001];
		cry_sprintf(params, " -D -fhlsl_functionality1 \"%s%s\" -o \"%s%s\" --target-env %s -S %s -e %s -V100 %s",
			shaderPathWithoutFormat.c_str(), INPUT_HLSL_FORMAT,
			shaderPathWithoutFormat.c_str(), OUTPUT_SPIRV_FORMAT,
			targetEnv.c_str(),
			GetGLSLANGTargetName(pTarget),
			pEntrypoint,
			needsInvertingY ? "--invert-y" : "");

		if (!RunLocalShaderCompiler("V003\\glslang\\glslangValidator.exe", params))
			return E_FAIL;
	}

	std::ifstream spirvShaderFile(shaderPathWithoutFormat + OUTPUT_SPIRV_FORMAT, std::ios::binary);
	if (!spirvShaderFile.good())
	{
		CRY_ASSERT(false, (shaderPathWithoutFormat + OUTPUT_SPIRV_FORMAT + " cannot be opened").c_str());
		return E_FAIL;
	}

	std::string spirvSrcStr(
		(std::istreambuf_iterator<char>(spirvShaderFile)),
		std::istreambuf_iterator<char>()
	);

	uint32 magic = 0;
	if (spirvSrcStr.size() < 5 * sizeof(uint32) || spirvSrcStr.size() % sizeof(uint32) != 0)
		return E_FAIL;
	memcpy(&magic, spirvSrcStr.data(), sizeof(magic));
	if (magic != spv::MagicNumber)
		return E_FAIL;
	D3DCreateBlob(spirvSrcStr.size(), ppCode);
	memcpy((*ppCode)->GetBufferPointer(), spirvSrcStr.c_str(), spirvSrcStr.size());

	return S_OK;
}

HRESULT D3DReflect(const void* pShaderBytecode, size_t BytecodeLength, UINT pInterface, void** ppReflector)
{
	*ppReflector = nullptr;
	if (!pShaderBytecode || BytecodeLength < 5 * sizeof(uint32) || BytecodeLength % sizeof(uint32) != 0)
		return E_FAIL;
	uint32 magic;
	memcpy(&magic, pShaderBytecode, sizeof(magic));
	if (magic != spv::MagicNumber)
		return E_FAIL;
	*ppReflector = new CCryVKShaderReflection(pShaderBytecode, BytecodeLength);
	return S_OK;
}

//////////////////////////////////////////////////////////////////////

CCryVKBlob::CCryVKBlob(size_t numBytes)
{
	m_pData = new uint8[numBytes];
	m_size = numBytes;
}

CCryVKBlob::~CCryVKBlob()
{
	delete[] m_pData;
}

//////////////////////////////////////////////////////////////////////

CCryVKShaderReflection::CCryVKShaderReflection(const void* pShaderBytecode, size_t BytecodeLength)
{
	CRY_ASSERT(pShaderBytecode && BytecodeLength > 0 && BytecodeLength % 4 == 0);

	const uint32* pByteCodeStart = reinterpret_cast<const uint32*>(pShaderBytecode);
	const uint32* pByteCodeEnd = pByteCodeStart + BytecodeLength / 4;

	std::string vkShaderCompiler(CRendererCVars::CV_r_VkShaderCompiler->GetString());
	m_pCompiler = stl::make_unique<spirv_cross::Compiler>(std::vector<uint32>(pByteCodeStart, pByteCodeEnd));
	m_shaderResources = m_pCompiler->get_shader_resources();

	// prepare input data
	if (m_pCompiler->get_execution_model() == spv::ExecutionModelVertex)
	{
		for (auto& input : m_shaderResources.stage_inputs)
		{
			uint32_t location = m_pCompiler->get_decoration(input.id, spv::DecorationLocation);

			SInputParameter inputParam;
			inputParam.semanticIndex = 0;

			if (vkShaderCompiler == STR_VK_SHADER_COMPILER_HLSLCC)
			{
				if (sscanf(input.name.c_str(), "dcl_Input%d_%[a-zA-Z]%d", &inputParam.attributeLocation, inputParam.semanticName, &inputParam.semanticIndex) == 3)
				{
					UnformatVariableName(inputParam.semanticName);
					m_shaderInputs.push_back(inputParam);
				}
			}
			else if (vkShaderCompiler == STR_VK_SHADER_COMPILER_DXC)
			{
				if(sscanf(input.name.c_str(), "in_var_%[a-zA-Z]%d", inputParam.semanticName, &inputParam.semanticIndex) >= 1)
				{
					inputParam.attributeLocation = location;
					m_shaderInputs.push_back(inputParam);
				}
			}
			else if (vkShaderCompiler == STR_VK_SHADER_COMPILER_GLSLANG)
			{
				std::string semanticsName = m_pCompiler->get_decoration_string(input.id, spv::DecorationHlslSemanticGOOGLE);
				if (sscanf(semanticsName.c_str(), "%[a-zA-Z]%d", inputParam.semanticName, &inputParam.semanticIndex) >= 1)
				{
					inputParam.attributeLocation = location;
					m_shaderInputs.push_back(inputParam);
				}
			}
		}
	}

	// NOTE: just for completeness. most of this stuff is untested!!
	for (auto pResourceList : { &m_shaderResources.sampled_images, &m_shaderResources.separate_images, &m_shaderResources.separate_samplers })
	{
		for (UINT localListIndex = 0; localListIndex < pResourceList->size(); ++localListIndex)
		{
			spirv_cross::Resource& resource = pResourceList->at(localListIndex);
			const spirv_cross::SPIRType& resourceType = m_pCompiler->get_type(resource.type_id);

			struct isEqual
			{
				const char* p;
				isEqual(const char* s) : p(s) {}
				bool operator() ( const SResourceBinding& b) {
					return !strcmp(b.semanticName, p); }
			};

			// semanticType:
			// "ConstantBuffer";
			// "Texture";
			// "Sampler";
			// "Unordered";
			// "Buffer";
			SResourceBinding resourceBindingT;
			SResourceBinding resourceBindingS;

			resourceBindingT.semanticType = D3D10_SIT_TEXTURE;
			resourceBindingS.semanticType = D3D10_SIT_SAMPLER;

			if (CRendererCVars::CV_r_VkShaderCompiler && strcmp(CRendererCVars::CV_r_VkShaderCompiler->GetString(), STR_VK_SHADER_COMPILER_HLSLCC))
			{
				char semanticTypeT[128];
				char semanticTypeS[128];

				if (sscanf_s(resource.name.c_str(), "dcl_%[a-zA-Z]%d_%[a-zA-Z]_%[a-zA-Z]%d_%[a-zA-Z]",
					semanticTypeT, sizeof(semanticTypeT), &resourceBindingT.bindPoint, resourceBindingT.semanticName, sizeof(resourceBindingT.semanticName),
					semanticTypeS, sizeof(semanticTypeS), &resourceBindingS.bindPoint, resourceBindingS.semanticName, sizeof(resourceBindingS.semanticName)) == 6)
				{
					UnformatVariableName(resourceBindingT.semanticName);
					UnformatVariableName(resourceBindingS.semanticName);

					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBindingT.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBindingT);
					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBindingS.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBindingS);
				}

				else if (sscanf_s(resource.name.c_str(), "dcl_%[a-zA-Z]%d_%[a-zA-Z]",
					semanticTypeT, sizeof(semanticTypeT), &resourceBindingT.bindPoint, resourceBindingT.semanticName, sizeof(resourceBindingT.semanticName)) == 3)
				{
					UnformatVariableName(resourceBindingT.semanticName);

					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBindingT.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBindingT);
				}
				else
				{
					SResourceBinding resourceBinding;
					resourceBinding.bindPoint = 0;
					strcpy(resourceBinding.semanticName, resource.name.c_str());
					switch (resourceType.basetype)
					{
					case spirv_cross::SPIRType::SampledImage:
					case spirv_cross::SPIRType::Sampler:
						resourceBinding.semanticType = D3D10_SIT_SAMPLER;
						break;
					case spirv_cross::SPIRType::Image:
						resourceBinding.semanticType = D3D10_SIT_TEXTURE;
						break;
					default:
						VK_NOT_IMPLEMENTED;
					}

					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBinding.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBinding);
				}
			}
			else
			{

				auto type = m_pCompiler->get_type(resource.type_id);
				auto binding = m_pCompiler->get_decoration(resource.id, spv::DecorationBinding);

				resourceBindingT.bindPoint = binding;
				resourceBindingS.bindPoint = binding;

				strcpy(resourceBindingT.semanticName, resource.name.c_str());
				strcpy(resourceBindingS.semanticName, resource.name.c_str());

				if (type.basetype == spirv_cross::SPIRType::BaseType::SampledImage)
				{
					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBindingT.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBindingT);
					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBindingS.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBindingS);
				}
				else if (type.basetype == spirv_cross::SPIRType::BaseType::Image)
				{
					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBindingT.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBindingT);
				}
				else if (type.basetype == spirv_cross::SPIRType::BaseType::Sampler)
				{
					if (std::find_if(m_shaderBindings.begin(), m_shaderBindings.end(), isEqual(resourceBindingS.semanticName)) == m_shaderBindings.end())
						m_shaderBindings.push_back(resourceBindingS);
				}
			}
		}
	}

	m_constantBuffers.resize(m_shaderResources.uniform_buffers.size());
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflection::GetDesc(D3D11_SHADER_DESC* pDesc)
{
	ZeroStruct(*pDesc);
	pDesc->ConstantBuffers = m_shaderResources.uniform_buffers.size();
	pDesc->InputParameters = m_shaderInputs.size();
	pDesc->BoundResources =  m_shaderBindings.size();

	return S_OK;
}

ID3D11ShaderReflectionConstantBuffer* STDMETHODCALLTYPE CCryVKShaderReflection::GetConstantBufferByIndex(UINT Index)
{
	CRY_ASSERT(Index < m_shaderResources.uniform_buffers.size());
	if (!m_constantBuffers[Index])
	{
		m_constantBuffers[Index].reset(new CCryVKShaderReflectionConstantBuffer(this, m_shaderResources.uniform_buffers[Index]));
	}
	return m_constantBuffers[Index].get();
}

ID3D11ShaderReflectionConstantBuffer* STDMETHODCALLTYPE CCryVKShaderReflection::GetConstantBufferByName(LPCSTR Name)
{
	VK_NOT_IMPLEMENTED
	return nullptr;
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflection::GetResourceBindingDesc(UINT ResourceIndex, D3D11_SHADER_INPUT_BIND_DESC* pDesc)
{
	CRY_ASSERT(ResourceIndex < m_shaderBindings.size());
	const auto& input = m_shaderBindings[ResourceIndex];

	ZeroStruct(*pDesc);
	pDesc->Name = input.semanticName;
	pDesc->Type = (D3D_SHADER_INPUT_TYPE)input.semanticType;
	pDesc->Dimension = D3D10_SRV_DIMENSION_UNKNOWN;
	pDesc->BindCount = 1;
	pDesc->BindPoint = input.bindPoint;

	return S_OK;
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflection::GetInputParameterDesc(UINT ParameterIndex, D3D11_SIGNATURE_PARAMETER_DESC* pDesc)
{
	CRY_ASSERT(ParameterIndex < m_shaderInputs.size());
	const auto& input = m_shaderInputs[ParameterIndex];

	ZeroStruct(*pDesc);
	pDesc->SemanticName = input.semanticName;
	pDesc->SemanticIndex = input.semanticIndex;
	pDesc->ReadWriteMask = 0xFF;
	pDesc->AttributeLocation = input.attributeLocation;

	return S_OK;
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflection::GetOutputParameterDesc(UINT ParameterIndex, D3D11_SIGNATURE_PARAMETER_DESC* pDesc)
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflection::GetPatchConstantParameterDesc(UINT ParameterIndex, D3D11_SIGNATURE_PARAMETER_DESC* pDesc)
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}

ID3D11ShaderReflectionVariable* STDMETHODCALLTYPE CCryVKShaderReflection::GetVariableByName(LPCSTR Name)
{
	VK_NOT_IMPLEMENTED
	return nullptr;
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflection::GetResourceBindingDescByName(LPCSTR Name, D3D11_SHADER_INPUT_BIND_DESC* pDesc)
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}

UINT STDMETHODCALLTYPE CCryVKShaderReflection::GetMovInstructionCount()
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}
UINT STDMETHODCALLTYPE CCryVKShaderReflection::GetMovcInstructionCount()
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}
UINT STDMETHODCALLTYPE CCryVKShaderReflection::GetConversionInstructionCount()
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}
UINT STDMETHODCALLTYPE CCryVKShaderReflection::GetBitwiseInstructionCount()
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}
D3D_PRIMITIVE STDMETHODCALLTYPE CCryVKShaderReflection::GetGSInputPrimitive()
{
	VK_NOT_IMPLEMENTED
	return D3D_PRIMITIVE_UNDEFINED;
}
BOOL STDMETHODCALLTYPE CCryVKShaderReflection::IsSampleFrequencyShader()
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}
UINT STDMETHODCALLTYPE CCryVKShaderReflection::GetNumInterfaceSlots()
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}
HRESULT STDMETHODCALLTYPE CCryVKShaderReflection::GetMinFeatureLevel(D3D_FEATURE_LEVEL* pLevel)
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}

//////////////////////////////////////////////////////////////////////

CCryVKShaderReflectionVariable::CCryVKShaderReflectionVariable(CCryVKShaderReflection* pShaderReflection, const spirv_cross::Resource& constantBuffer, uint32 memberIndex, bool bInUse)
	: m_pShaderReflection(pShaderReflection)
	, m_constantBuffer(constantBuffer)
	, m_memberIndex(memberIndex)
	, m_bInUse(bInUse)
{
	spirv_cross::Compiler& compiler = *pShaderReflection->m_pCompiler;

	const std::string& variableName = compiler.get_member_name(constantBuffer.base_type_id, memberIndex);

	if (CRendererCVars::CV_r_VkShaderCompiler && strcmp(CRendererCVars::CV_r_VkShaderCompiler->GetString(), STR_VK_SHADER_COMPILER_HLSLCC) == 0)
	{
		strncpy(m_name, variableName.c_str() + 1 /* skip ShaderTypePrefix() */, sizeof(m_name) - 1);
		UnformatVariableName(m_name);
	}
	else
	{
		strncpy(m_name, variableName.c_str(), sizeof(m_name) - 1);
	}
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflectionVariable::GetDesc(D3D11_SHADER_VARIABLE_DESC* pDesc)
{
	spirv_cross::Compiler& compiler = *m_pShaderReflection->m_pCompiler;
	const spirv_cross::SPIRType& structType = compiler.get_type(m_constantBuffer.type_id);

	ZeroStruct(*pDesc);
	pDesc->Name = m_name;
	pDesc->StartOffset = compiler.get_member_decoration(m_constantBuffer.base_type_id, m_memberIndex, spv::DecorationOffset);
	pDesc->Size = compiler.get_declared_struct_member_size(structType, m_memberIndex);
	pDesc->uFlags = m_bInUse ? D3D10_SVF_USED : 0;

	return S_OK;
}

ID3D11ShaderReflectionType* STDMETHODCALLTYPE CCryVKShaderReflectionVariable::GetType()
{
	if (!m_pType)
	{
		spirv_cross::Compiler& compiler = *m_pShaderReflection->m_pCompiler;
		const spirv_cross::SPIRType& structType = compiler.get_type(m_constantBuffer.type_id);

		CRY_ASSERT(m_memberIndex < structType.member_types.size());
		uint32_t memberTypeId = structType.member_types[m_memberIndex];

		m_pType.reset(new CCryVKShaderReflectionType(m_pShaderReflection, memberTypeId));
	}
	return m_pType.get();
}

ID3D11ShaderReflectionConstantBuffer* STDMETHODCALLTYPE CCryVKShaderReflectionVariable::GetBuffer()
{
	VK_NOT_IMPLEMENTED
	return nullptr;
}

UINT STDMETHODCALLTYPE CCryVKShaderReflectionVariable::GetInterfaceSlot(UINT uArrayIndex)
{
	VK_NOT_IMPLEMENTED
	return S_OK;
}

//////////////////////////////////////////////////////////////////////

CCryVKShaderReflectionType::CCryVKShaderReflectionType(CCryVKShaderReflection* pShaderReflection, uint32_t typeId)
{
	spirv_cross::Compiler& compiler = *pShaderReflection->m_pCompiler;
	const auto& memberType = compiler.get_type(typeId);

	ZeroStruct(m_Desc);

	switch (memberType.basetype)
	{
	case spirv_cross::SPIRType::Boolean:
	case spirv_cross::SPIRType::Char:
	case spirv_cross::SPIRType::Int:
	case spirv_cross::SPIRType::UInt:
	case spirv_cross::SPIRType::Int64:
	case spirv_cross::SPIRType::UInt64:
	case spirv_cross::SPIRType::Float:
	case spirv_cross::SPIRType::Double:
		m_Desc.Class = memberType.vecsize > 1 ? D3D10_SVC_VECTOR : D3D10_SVC_SCALAR;
		break;
	default:
		m_Desc.Class = D3D10_SVC_OBJECT;
		break;
	}
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflectionType::GetDesc(D3D11_SHADER_TYPE_DESC* pDesc)
{
	*pDesc = m_Desc;
	return S_OK;
}

//////////////////////////////////////////////////////////////////////

CCryVKShaderReflectionConstantBuffer::CCryVKShaderReflectionConstantBuffer(CCryVKShaderReflection* pShaderReflection, const spirv_cross::Resource& resource)
	: m_pShaderReflection(std::move(pShaderReflection))
	, m_resource(resource)
{
	spirv_cross::Compiler& compiler = *m_pShaderReflection->m_pCompiler;

	m_usedVariables = compiler.get_active_buffer_ranges(m_resource.id);

	std::string name = !m_resource.name.empty() ? m_resource.name : compiler.get_fallback_name(m_resource.base_type_id);
	int bindPoint = compiler.get_decoration(m_resource.id, spv::DecorationBinding);
	//int space = compiler.get_decoration(m_resource.id, spv::DecorationSpecId);

	
	std::string vkShaderCompiler(CRendererCVars::CV_r_VkShaderCompiler->GetString());

	if (vkShaderCompiler == STR_VK_SHADER_COMPILER_HLSLCC)
	{
		if (sscanf_s(name.c_str(), "dcl_ConstantBuffer%d_%[a-zA-Z]", &bindPoint, m_name, sizeof(m_name)) == 2)
		{
			UnformatVariableName(m_name);
		}
	}
	else if (vkShaderCompiler == STR_VK_SHADER_COMPILER_DXC)
	{
		if (sscanf_s(name.c_str(), "type_%[a-zA-Z_]", m_name, sizeof(m_name)) != 1)
		{
			CRY_ASSERT(false, "Constant buffer name format is not covered.");
		}
	}
	else if (vkShaderCompiler == STR_VK_SHADER_COMPILER_GLSLANG)
	{
		cry_strcpy(m_name, name.c_str());
	}

	const spirv_cross::SPIRType& structType = compiler.get_type(m_resource.type_id);
	m_variables.resize(structType.member_types.size());
}

HRESULT STDMETHODCALLTYPE CCryVKShaderReflectionConstantBuffer::GetDesc(D3D11_SHADER_BUFFER_DESC* pDesc)
{
	spirv_cross::Compiler& compiler = *m_pShaderReflection->m_pCompiler;
	const spirv_cross::SPIRType& structType = compiler.get_type(m_resource.type_id);

	ZeroStruct(*pDesc);
	pDesc->Name = m_name;
	pDesc->Type = D3D_CT_CBUFFER;
	pDesc->Variables = structType.member_types.size();
	if (pDesc->Variables > 0)
	{
		pDesc->Size = compiler.get_declared_struct_size(structType);
	}

	return S_OK;
}

ID3D11ShaderReflectionVariable* STDMETHODCALLTYPE CCryVKShaderReflectionConstantBuffer::GetVariableByIndex(UINT Index)
{
	if (!m_variables[Index])
	{
		CRY_ASSERT(Index < (*m_pShaderReflection->m_pCompiler).get_type(m_resource.type_id).member_types.size());

		bool bInUse = false;
		for (auto& range : m_usedVariables)
		{
			if (range.index == Index)
			{
				bInUse = true;
				break;
			}
		}

		m_variables[Index].reset(new CCryVKShaderReflectionVariable(m_pShaderReflection, m_resource, Index, bInUse));
	}

	return m_variables[Index].get();
}

ID3D11ShaderReflectionVariable* STDMETHODCALLTYPE CCryVKShaderReflectionConstantBuffer::GetVariableByName(LPCSTR Name)
{
	VK_NOT_IMPLEMENTED
	return nullptr;
}

// Copyright 2015-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "CryDX12.hpp"

HRESULT WINAPI DX12CreateDXGIFactory1(REFIID riid, void** ppFactory)
{
	*ppFactory = CCryDX12GIFactory::Create();
	return *ppFactory ? 0 : -1;
}

HRESULT WINAPI DX12CreateDevice(
  IDXGIAdapter* pAdapter,
  D3D_DRIVER_TYPE DriverType,
  HMODULE Software,
  UINT Flags,
  CONST D3D_FEATURE_LEVEL* pFeatureLevels,
  UINT FeatureLevels,
  UINT SDKVersion,
  ID3D11Device** ppDevice,
  D3D_FEATURE_LEVEL* pFeatureLevel,
  ID3D11DeviceContext** ppImmediateContext)
{
	*ppDevice = CCryDX12Device::Create(reinterpret_cast<CCryDX12GIAdapter*>(pAdapter), pFeatureLevel);

	if (!*ppDevice)
	{
		return -1;
	}

	(*ppDevice)->GetImmediateContext(ppImmediateContext);

	if (!*ppImmediateContext)
	{
		return -1;
	}

	return 0;
}

//---------------------------------------------------------------------------------------------------------------------
#if USE_DXC
#include <wrl/client.h>

#define DXC_FAILED(hr) (((HRESULT)(hr)) < 0)
#define IFR(x) { HRESULT __hr = (x); if (DXC_FAILED(__hr)) return __hr; }
#define IFT(x) { HRESULT __hr = (x); if (DXC_FAILED(__hr)) return E_FAIL; }

#include "dxc/HLSL/DxilContainer.h"
#include "dxc/dxcapi.h"

#include <d3dcompiler.h>
#include <vector>
#include <string>

using Microsoft::WRL::ComPtr;

namespace
{
HRESULT AnsiToWide(LPCSTR szSource, std::wstring& result)
{
	if (szSource == nullptr)
		return E_INVALIDARG;

	const int characterCount = MultiByteToWideChar(CP_ACP, 0, szSource, -1, nullptr, 0);
	if (characterCount == 0)
		return HRESULT_FROM_WIN32(GetLastError());

	result.resize(static_cast<size_t>(characterCount));
	if (MultiByteToWideChar(CP_ACP, 0, szSource, -1, &result[0], characterCount) == 0)
		return HRESULT_FROM_WIN32(GetLastError());

	result.resize(static_cast<size_t>(characterCount - 1));
	return S_OK;
}
}

HRESULT CreateLibrary(IDxcLibrary **pLibrary) {
	return DxcCreateInstance(CLSID_DxcLibrary, __uuidof(IDxcLibrary),
		(void **)pLibrary);
}

HRESULT CreateCompiler(IDxcCompiler **ppCompiler) {
	return DxcCreateInstance(CLSID_DxcCompiler, __uuidof(IDxcCompiler),
		(void **)ppCompiler);
}

HRESULT CreateContainerReflection(IDxcContainerReflection **ppReflection) {
	return DxcCreateInstance(CLSID_DxcContainerReflection,
		__uuidof(IDxcContainerReflection),
		(void **)ppReflection);
}

HRESULT CompileFromBlob(IDxcBlobEncoding *pSource, LPCWSTR pSourceName,
	const D3D_SHADER_MACRO *pDefines, IDxcIncludeHandler *pInclude,
	LPCSTR pEntrypoint, LPCSTR pTarget, UINT Flags1,
	UINT Flags2, ID3DBlob **ppCode,
	ID3DBlob **ppErrorMsgs) {
	ComPtr<IDxcCompiler> compiler;
	ComPtr<IDxcOperationResult> operationResult;
	HRESULT hr;

	// Upconvert legacy targets
	char Target[7] = "?s_6_0";
	Target[6] = 0;
	if (pTarget[3] < '6') {
		Target[0] = pTarget[0];
		pTarget = Target;
	}

	try {
		std::wstring entrypointW;
		std::wstring targetProfileW;
		IFR(AnsiToWide(pEntrypoint, entrypointW));
		IFR(AnsiToWide(pTarget, targetProfileW));
		std::vector<std::wstring> defineValues;
		std::vector<DxcDefine> defines;
		if (pDefines) {
			CONST D3D_SHADER_MACRO *pCursor = pDefines;

			// Convert to UTF-16.
			while (pCursor->Name) {
				defineValues.emplace_back();
				IFR(AnsiToWide(pCursor->Name, defineValues.back()));
				if (pCursor->Definition) {
					defineValues.emplace_back();
					IFR(AnsiToWide(pCursor->Definition, defineValues.back()));
				} else {
					defineValues.push_back(std::wstring());
				}
				++pCursor;
			}

			// Build up array.
			pCursor = pDefines;
			size_t i = 0;
			while (pCursor->Name) {
				defines.push_back(
					DxcDefine{ defineValues[i++].c_str(), defineValues[i++].c_str() });
				++pCursor;
			}
		}

		std::vector<LPCWSTR> arguments;
		// /Gec, /Ges Not implemented:
		//if(Flags1 & D3DCOMPILE_ENABLE_BACKWARDS_COMPATIBILITY) arguments.push_back(L"/Gec");
		//if(Flags1 & D3DCOMPILE_ENABLE_STRICTNESS) arguments.push_back(L"/Ges");
		if (Flags1 & D3DCOMPILE_IEEE_STRICTNESS) arguments.push_back(L"/Gis");
		if (Flags1 & D3DCOMPILE_OPTIMIZATION_LEVEL2)
		{
			switch (Flags1 & D3DCOMPILE_OPTIMIZATION_LEVEL2)
			{
			case D3DCOMPILE_OPTIMIZATION_LEVEL0: arguments.push_back(L"/O0"); break;
			case D3DCOMPILE_OPTIMIZATION_LEVEL2: arguments.push_back(L"/O2"); break;
			case D3DCOMPILE_OPTIMIZATION_LEVEL3: arguments.push_back(L"/O3"); break;
			}
		}
		// Currently, /Od turns off too many optimization passes, causing incorrect DXIL to be generated.
		// Re-enable once /Od is implemented properly:
		//if(Flags1 & D3DCOMPILE_SKIP_OPTIMIZATION) arguments.push_back(L"/Od");
		if (Flags1 & D3DCOMPILE_DEBUG) arguments.push_back(L"/Zi");
		if (Flags1 & D3DCOMPILE_PACK_MATRIX_ROW_MAJOR) arguments.push_back(L"/Zpr");
		if (Flags1 & D3DCOMPILE_PACK_MATRIX_COLUMN_MAJOR) arguments.push_back(L"/Zpc");
		if (Flags1 & D3DCOMPILE_AVOID_FLOW_CONTROL) arguments.push_back(L"/Gfa");
		if (Flags1 & D3DCOMPILE_PREFER_FLOW_CONTROL) arguments.push_back(L"/Gfp");
		// We don't implement this:
		//if(Flags1 & D3DCOMPILE_PARTIAL_PRECISION) arguments.push_back(L"/Gpp");
		if (Flags1 & D3DCOMPILE_RESOURCES_MAY_ALIAS) arguments.push_back(L"/res_may_alias");

		IFR(CreateCompiler(compiler.GetAddressOf()));
		IFR(compiler->Compile(pSource, pSourceName, entrypointW.c_str(), targetProfileW.c_str(),
			arguments.data(), (UINT)arguments.size(),
			defines.data(), (UINT)defines.size(), pInclude,
			operationResult.GetAddressOf()));
	}
	catch (const std::bad_alloc &) {
		return E_OUTOFMEMORY;
	}

	operationResult->GetStatus(&hr);
	if (SUCCEEDED(hr)) {
		return operationResult->GetResult((IDxcBlob **)ppCode);
	}
	else {
		if (ppErrorMsgs)
			operationResult->GetErrorBuffer((IDxcBlobEncoding **)ppErrorMsgs);
		return hr;
	}
}

HRESULT WINAPI BridgeD3DCompile(LPCVOID pSrcData, SIZE_T SrcDataSize,
	LPCSTR pSourceName,
	const D3D_SHADER_MACRO *pDefines,
	ID3DInclude *pInclude, LPCSTR pEntrypoint,
	LPCSTR pTarget, UINT Flags1, UINT Flags2,
	ID3DBlob **ppCode, ID3DBlob **ppErrorMsgs) {
	ComPtr<IDxcLibrary> library;
	ComPtr<IDxcBlobEncoding> source;
	ComPtr<IDxcIncludeHandler> includeHandler;

	*ppCode = nullptr;
	if (ppErrorMsgs != nullptr)
		*ppErrorMsgs = nullptr;

	IFR(CreateLibrary(library.GetAddressOf()));
	IFR(library->CreateBlobWithEncodingFromPinned((LPBYTE)pSrcData, (UINT32)SrcDataSize,
		CP_ACP, source.GetAddressOf()));

	// Until we actually wrap the include handler, fail if there's a user-supplied handler.
	if (D3D_COMPILE_STANDARD_FILE_INCLUDE == pInclude) {
		IFT(library->CreateIncludeHandler(includeHandler.GetAddressOf()));
	}
	else if (pInclude) {
		return E_INVALIDARG;
	}

	try {
		std::wstring fileName;
		LPCWSTR pFileName = nullptr;
		if (pSourceName != nullptr) {
			IFR(AnsiToWide(pSourceName, fileName));
			pFileName = fileName.c_str();
		}
		return CompileFromBlob(source.Get(), pFileName, pDefines, includeHandler.Get(), pEntrypoint,
			pTarget, Flags1, Flags2, ppCode, ppErrorMsgs);
	}
	catch (const std::bad_alloc &) {
		return E_OUTOFMEMORY;
	}
}

HRESULT WINAPI BridgeD3DCompile2(
	LPCVOID pSrcData, SIZE_T SrcDataSize, LPCSTR pSourceName,
	const D3D_SHADER_MACRO *pDefines, ID3DInclude *pInclude, LPCSTR pEntrypoint,
	LPCSTR pTarget, UINT Flags1, UINT Flags2, UINT SecondaryDataFlags,
	LPCVOID pSecondaryData, SIZE_T SecondaryDataSize, ID3DBlob **ppCode,
	ID3DBlob **ppErrorMsgs) {
	if (SecondaryDataFlags == 0 || pSecondaryData == nullptr) {
		return BridgeD3DCompile(pSrcData, SrcDataSize, pSourceName, pDefines,
			pInclude, pEntrypoint, pTarget, Flags1, Flags2,
			ppCode, ppErrorMsgs);
	}
	return E_NOTIMPL;
}

HRESULT WINAPI BridgeD3DCompileFromFile(
	LPCWSTR pFileName, const D3D_SHADER_MACRO *pDefines, ID3DInclude *pInclude,
	LPCSTR pEntrypoint, LPCSTR pTarget, UINT Flags1, UINT Flags2,
	ID3DBlob **ppCode, ID3DBlob **ppErrorMsgs) {
	ComPtr<IDxcLibrary> library;
	ComPtr<IDxcBlobEncoding> source;
	ComPtr<IDxcIncludeHandler> includeHandler;
	HRESULT hr;

	*ppCode = nullptr;
	if (ppErrorMsgs != nullptr)
		*ppErrorMsgs = nullptr;

	hr = CreateLibrary(library.GetAddressOf());
	if (FAILED(hr))
		return hr;
	hr = library->CreateBlobFromFile(pFileName, nullptr, source.GetAddressOf());
	if (FAILED(hr))
		return hr;

	// Until we actually wrap the include handler, fail if there's a user-supplied handler.
	if (D3D_COMPILE_STANDARD_FILE_INCLUDE == pInclude) {
		IFT(library->CreateIncludeHandler(includeHandler.GetAddressOf()));
	}
	else if (pInclude) {
		return E_INVALIDARG;
	}

	return CompileFromBlob(source.Get(), pFileName, pDefines, includeHandler.Get(), pEntrypoint,
		pTarget, Flags1, Flags2, ppCode, ppErrorMsgs);
}

HRESULT WINAPI BridgeD3DDisassemble(
	_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
	_In_ SIZE_T SrcDataSize,
	_In_ UINT Flags,
	_In_opt_ LPCSTR szComments,
	_Out_ ID3DBlob** ppDisassembly) {
	ComPtr<IDxcLibrary> library;
	ComPtr<IDxcCompiler> compiler;
	ComPtr<IDxcBlobEncoding> source;
	ComPtr<IDxcBlobEncoding> disassemblyText;

	*ppDisassembly = nullptr;

	UNREFERENCED_PARAMETER(szComments);
	UNREFERENCED_PARAMETER(Flags);

	IFR(CreateLibrary(library.GetAddressOf()));
	IFR(library->CreateBlobWithEncodingFromPinned((LPBYTE)pSrcData, (UINT32)SrcDataSize,
		CP_ACP, source.GetAddressOf()));
	IFR(CreateCompiler(compiler.GetAddressOf()));
	IFR(compiler->Disassemble(source.Get(), disassemblyText.GetAddressOf()));
	IFR(disassemblyText->QueryInterface(__uuidof(ID3DBlob), reinterpret_cast<void**>(ppDisassembly)));

	return S_OK;
}

HRESULT WINAPI BridgeD3DReflect(
	_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
	_In_ SIZE_T SrcDataSize,
	_In_ REFIID pInterface,
	_Out_ void** ppReflector) {
	ComPtr<IDxcLibrary> library;
	ComPtr<IDxcBlobEncoding> source;
	ComPtr<IDxcContainerReflection> reflection;
	UINT shaderIdx;

	*ppReflector = nullptr;

	IFR(CreateLibrary(library.GetAddressOf()));
	IFR(library->CreateBlobWithEncodingOnHeapCopy((LPBYTE)pSrcData, (UINT32)SrcDataSize,
		CP_ACP, source.GetAddressOf()));
	IFR(CreateContainerReflection(reflection.GetAddressOf()));
	IFR(reflection->Load(source.Get()));
	IFR(reflection->FindFirstPartKind(hlsl::DFCC_DXIL, &shaderIdx));
	IFR(reflection->GetPartReflection(shaderIdx, pInterface,
		(void **)ppReflector));
	return S_OK;
}

HRESULT WINAPI
BridgeReadFileToBlob(_In_ LPCWSTR pFileName,
	_Out_ ID3DBlob** ppContents) {
	if (!ppContents)
		return E_INVALIDARG;
	*ppContents = nullptr;

	ComPtr<IDxcLibrary> library;
	IFR(CreateLibrary(library.GetAddressOf()));
	IFR(library->CreateBlobFromFile(pFileName, CP_ACP, (IDxcBlobEncoding **)ppContents));

	return S_OK;
}

HRESULT WINAPI D3DReflectDXILorDXBC(
	_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
	_In_ SIZE_T SrcDataSize,
	_In_ REFIID pInterface,
	_Out_ void** ppReflector)
{
	if (CRenderer::ShaderTargetFlag & SF_D3D12)
		return BridgeD3DReflect(pSrcData, SrcDataSize, IID_ID3D12ShaderReflection, ppReflector);

	return D3DReflect(pSrcData, SrcDataSize, IID_ID3D11ShaderReflection, ppReflector);
}
#else
HRESULT WINAPI D3DReflectDXILorDXBC(
	_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
	_In_ SIZE_T SrcDataSize,
	_In_ REFIID pInterface,
	_Out_ void** ppReflector)
{
	return D3DReflect(pSrcData, SrcDataSize, IID_ID3D11ShaderReflection, ppReflector);
}
#endif

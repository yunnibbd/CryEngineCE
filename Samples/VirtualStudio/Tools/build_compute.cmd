@echo off
setlocal
pushd "%~dp0..\..\.."
set "OUT=%CD%\solutions_cmake\virtualstudio-content6\compile"
set "SRC=%CD%\Samples\VirtualStudio\Code"
if not exist "%OUT%" mkdir "%OUT%"
pushd "%OUT%"
if not defined VSCMD_VER for /f "tokens=*" %%v in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSROOT=%%v"
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
set "COMPILE=/nologo /O2 /MD /std:c++17 /EHsc /permissive-"
cl %COMPILE% /DSTUDIO_KERNEL_TEST "%SRC%\StudioCompute.cpp" /link d3d11.lib d3dcompiler.lib /out:StudioCheck.exe
if errorlevel 1 exit /b 1
StudioCheck.exe
if errorlevel 1 exit /b 1
cl %COMPILE% /LD "%SRC%\StudioCompute.cpp" /link d3d11.lib d3dcompiler.lib /out:StudioCompute.dll
set "status=%ERRORLEVEL%"
popd
popd
exit /b %status%

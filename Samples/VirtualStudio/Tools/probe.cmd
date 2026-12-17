@echo off
setlocal
set "SOURCE=%~dp0.."
for %%i in ("%SOURCE%\..\..") do set "ROOT=%%~fi"
set "OUT=%ROOT%\solutions_cmake\virtualstudio-qa"
if not exist "%OUT%\Assets\objects\studio\body.skin" exit /b 2
if not defined VSCMD_VER (
    for /f "tokens=*" %%v in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSROOT=%%v"
)
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
pushd "%OUT%"
python "%SOURCE%\Tests\morph_sample.py" Assets\objects\studio sparse.bin
if errorlevel 1 goto :fail
cl /nologo /EHsc /O2 /std:c++17 /W4 "%SOURCE%\Tests\MorphProbe.cpp" /link d3d11.lib d3dcompiler.lib
if errorlevel 1 goto :fail
MorphProbe.exe "%ROOT%\Engine\Shaders\HWScripts\CryFX\ComputeSkinning.cfx" sparse.bin
if errorlevel 1 goto :fail
popd
exit /b 0
:fail
popd
exit /b 1

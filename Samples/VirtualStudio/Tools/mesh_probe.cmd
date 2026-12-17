@echo off
setlocal
rem Compile an isolated Profile plug-in against this checkout's Windows headers.
set "SOURCE=%~dp0.."
for %%i in ("%SOURCE%\..\..") do set "ROOT=%%~fi"
set "OUT=%ROOT%\solutions_cmake\virtualstudio-qa"
if not defined VSCMD_VER (
    if not exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" exit /b 1
    for /f "tokens=*" %%v in ('"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath') do set "VSROOT=%%v"
)
if not defined VSCMD_VER call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 1
if not exist "%OUT%\bin\win_x64" mkdir "%OUT%\bin\win_x64"
set "PROBE=MeshProbe"
if /I "%~1"=="--build-crossings" set "PROBE=MeshCrossings"
set "CONFIG="
if /I "%~1"=="--build-replay" (
    set "PROBE=MeshReplay"
    set CONFIG=/I"%SOURCE%\Code"
)
if /I "%~1"=="--build-replay5" (
    set "PROBE=MeshReplay"
    set CONFIG=/DSTUDIO_BASELINE /I"%ROOT%\solutions_cmake\virtualstudio-content6\v5\Code"
)
pushd "%OUT%"
cl /nologo %CONFIG% /MD /std:c++17 /permissive- /EHsc /O2 /GR- /bigobj /DNOT_USE_CRY_MEMORY_MANAGER /DNDEBUG /D_PROFILE /D_WINDOWS /DWIN32 /DCRYENGINE_DEFINE /DENABLE_DEVELOPER_CONSOLE_IN_RELEASE /DSUPPORT_UNSIGNED_PAKS /DUSE_GEOM_CACHES=1 /DUQS_SCHEMATYC_SUPPORT=1 /DMEMREPLAY_USES_DETOURS=1 /I"%ROOT%\Code\CryEngine\CryCommon" /I"%ROOT%\Code\CryEngine\CryCommon\3rdParty" /I"%ROOT%\Code\SDKs\boost" /I"%ROOT%\Code\CryEngine\CrySchematyc\Core\Interface" "%SOURCE%\Tests\%PROBE%.cpp" /link /OUT:%PROBE%.exe user32.lib advapi32.lib shell32.lib ntdll.lib
if not errorlevel 1 if "%PROBE%"=="MeshProbe" MeshProbe.exe
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%

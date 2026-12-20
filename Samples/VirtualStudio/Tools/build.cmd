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
if not exist "%OUT%\Assets\levels\example\level.pak" xcopy /Y /Q /I /E "%ROOT%\Templates\cpp\Blank\Assets" "%OUT%\Assets" >nul
if errorlevel 1 exit /b 1
copy /Y "%SOURCE%\VirtualStudio.cryproject" "%OUT%\" >nul
rem Use the engine's standalone still library, with no live NRD dependency.
rem A minimal VC-only installation can still build the original CPU path.
set "PT=%ROOT%\Code\CryEngine\RenderDll\PathTracing"
set "TRACE_INPUT=%PT%\PathTracer.cpp"
set "CMAKE="
for %%i in (cmake.exe) do set "CMAKE=%%~$PATH:i"
if not exist "%CMAKE%" set "CMAKE=%VSINSTALLDIR%Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if exist "%CMAKE%" (
    "%CMAKE%" -S "%PT%" -B "%OUT%\stills" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release -DOPTION_RENDER_PATH_TRACING_NRD=OFF -DBUILD_TESTING=OFF
    if errorlevel 1 exit /b 1
    "%CMAKE%" --build "%OUT%\stills" --target CryRenderPathTracing
    if errorlevel 1 exit /b 1
    set "TRACE_INPUT=%OUT%\stills\CryRenderPathTracing.lib"
) else (
    echo CMake not found. Building CPU-only stills.
)
rem Build and install the engine's optional precision cloth solver for the studio.
rem An existing CMake cache retains the selected generator and local checkout.
if exist "%CMAKE%" (
    call :BuildClothIPC
    if errorlevel 1 exit /b 1
) else (
    echo CMake not found. The imported garment physics DLL requires CMake 3.24 or newer.
    exit /b 1
)
pushd "%OUT%"
cl /nologo /MD /std:c++17 /permissive- /EHsc /O2 /GR- /LD /bigobj /DNDEBUG /D_PROFILE /D_WINDOWS /DWIN32 /DCRYENGINE_DEFINE /DENABLE_DEVELOPER_CONSOLE_IN_RELEASE /DSUPPORT_UNSIGNED_PAKS /DUSE_GEOM_CACHES=1 /DUQS_SCHEMATYC_SUPPORT=1 /DMEMREPLAY_USES_DETOURS=1 /I"%ROOT%\Code\CryEngine\CryCommon" /I"%ROOT%\Code\CryEngine\CryCommon\3rdParty" /I"%ROOT%\Code\SDKs\boost" /I"%ROOT%\Code\CryEngine\CrySchematyc\Core\Interface" "%SOURCE%\Code\Studio.cpp" "%TRACE_INPUT%" /link dxgi.lib /OUT:bin\win_x64\VirtualStudio.dll user32.lib advapi32.lib shell32.lib ntdll.lib
set "RESULT=%ERRORLEVEL%"
popd
exit /b %RESULT%

:BuildClothIPC
set "CLOTH_IPC_BUILD=%OUT%\cloth-ipc"
set "CLOTH_IPC_CACHE=%OUT%\ipc-dependencies"
set "CLOTH_IPC_OPTIONS="
if defined CRY_CLOTH_IPC_SOURCE_DIR set CLOTH_IPC_OPTIONS=-DCRY_CLOTH_IPC_SOURCE_DIR="%CRY_CLOTH_IPC_SOURCE_DIR%"
if defined CRY_CLOTH_PBD_SOURCE_DIR set CLOTH_IPC_OPTIONS=%CLOTH_IPC_OPTIONS% -DCRY_CLOTH_PBD_SOURCE_DIR="%CRY_CLOTH_PBD_SOURCE_DIR%"
if defined CRY_CLOTH_ENABLE_NVCLOTH set CLOTH_IPC_OPTIONS=%CLOTH_IPC_OPTIONS% -DCRY_CLOTH_ENABLE_NVCLOTH=%CRY_CLOTH_ENABLE_NVCLOTH%
if defined CRY_CLOTH_NVCLOTH_SOURCE_DIR set CLOTH_IPC_OPTIONS=%CLOTH_IPC_OPTIONS% -DCRY_CLOTH_NVCLOTH_SOURCE_DIR="%CRY_CLOTH_NVCLOTH_SOURCE_DIR%"
if exist "%CLOTH_IPC_BUILD%\CMakeCache.txt" (
    "%CMAKE%" -S "%ROOT%\Code\CryEngine\CryAnimation\ClothIPC" -B "%CLOTH_IPC_BUILD%" -DCMAKE_BUILD_TYPE=Release -DCPM_SOURCE_CACHE="%CLOTH_IPC_CACHE%" %CLOTH_IPC_OPTIONS%
) else (
    "%CMAKE%" -S "%ROOT%\Code\CryEngine\CryAnimation\ClothIPC" -B "%CLOTH_IPC_BUILD%" -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release -DCPM_SOURCE_CACHE="%CLOTH_IPC_CACHE%" %CLOTH_IPC_OPTIONS%
)
if errorlevel 1 exit /b 1
"%CMAKE%" --build "%CLOTH_IPC_BUILD%" --target CryClothIPC --parallel 6
if errorlevel 1 exit /b 1
"%CMAKE%" --install "%CLOTH_IPC_BUILD%" --config Release --prefix "%OUT%\bin\win_x64" --component CryClothRuntime
if errorlevel 1 exit /b 1
exit /b 0

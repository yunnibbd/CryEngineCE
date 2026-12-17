@echo off
setlocal
for %%i in ("%~dp0..\..\..") do set "ROOT=%%~fi"
set "QA=%ROOT%\solutions_cmake\virtualstudio-qa"
set "BIN=%ROOT%\bin\virtualstudio_qa"
if not exist "%QA%\Assets\objects\studio\jumper.cdf" goto :missing
if not exist "%QA%\bin\win_x64\VirtualStudio.dll" goto :missing
if not exist "%BIN%\GameLauncher.exe" goto :missing
start "VirtualStudio" /D "%ROOT%" "%BIN%\GameLauncher.exe" -project "%QA%\VirtualStudio.cryproject" -devmode -windowed -logfile vs-interactive.log
exit /b 0
:missing
echo Missing local sample files. See Samples\VirtualStudio\README.md for setup.
exit /b 2

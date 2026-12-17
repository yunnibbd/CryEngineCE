@echo off
setlocal
set "PYTHONDONTWRITEBYTECODE=1"
set "VS9_SET=atelier"
pushd "%~dp0"
set "PYTHONPATH=%~dp0..\..\..\solutions_cmake\virtualstudio-qa\packages;%~dp0..\..\..\solutions_cmake\virtualstudio-content4\packages;%PYTHONPATH%"
python.exe atelier.py
if errorlevel 1 exit /b 1
start "VirtualStudio - Atelier" /D "%~dp0" pythonw.exe "%~dp0studio.py"
popd

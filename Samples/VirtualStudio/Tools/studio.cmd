@echo off
setlocal
set PYTHONDONTWRITEBYTECODE=1
start "VirtualStudio" /D "%~dp0" pythonw.exe "%~dp0studio.py"

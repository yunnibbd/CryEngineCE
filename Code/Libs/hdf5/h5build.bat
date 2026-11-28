@echo off
setlocal
set "root=%~dp0..\..\.."
set "build=%~1"
if not defined build set "build=%root%\solutions_cmake\rc-generators"

cmake -S "%root%\Code\Tools\RC" -B "%build%" -A x64
if errorlevel 1 exit /b %errorlevel%
cmake --build "%build%" --config Release --target regenerate_hdf5_headers
if errorlevel 1 exit /b %errorlevel%
cmake --build "%build%" --config Release --target regenerate_hdf5_tables
exit /b %errorlevel%

# Build the standard Win64 animation module and stage the desktop application.
param([string]$BuildTree='solutions_cmake/win64_vs2026',[switch]$Audit,[switch]$StageOnly)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..\..\..").Path
$build=Join-Path $root $BuildTree
$stage=Join-Path $root 'solutions_cmake\virtualstudio-content7'
$desktop=Join-Path $root 'bin\virtualstudio_qa'
$vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$cmake=& $vswhere -latest -products '*' -find 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' | Select-Object -First 1
if (!$cmake) {$cmake=(Get-Command cmake.exe -ErrorAction SilentlyContinue).Source}
if (!$cmake -or !(Test-Path -LiteralPath "$build\CMakeCache.txt")) {throw 'Configure Win64 and install CMake first'}
if (!(Test-Path -LiteralPath "$desktop\GameLauncher.exe")) { throw 'Missing private desktop launcher' }
& "$PSScriptRoot\build_compute.cmd"
if ($LASTEXITCODE) {throw 'Surface compute shader validation failed'}
& $cmake --build $build --config Profile --target CryAnimation -- /m:3 /verbosity:minimal
if ($LASTEXITCODE) {throw 'CryAnimation build failed'}
if($StageOnly){return}
$standardBin=Join-Path $root 'bin\win_x64'
$runtime=@(Get-ChildItem -LiteralPath $standardBin -File -Filter 'Cry*.dll')+@(Get-Item -LiteralPath "$standardBin\GameLauncher.exe")
$oldCL=$env:CL
try {
    if($Audit){$env:CL="$oldCL /DCRY_STUDIO_SURFACE_TEST=1"}
    & "$PSScriptRoot\build.cmd"
    if ($LASTEXITCODE) {throw 'VirtualStudio build failed'}
} finally {
    $env:CL=$oldCL
}
if($Audit){
    $target="$stage\record-bin"
    if(!(Test-Path -LiteralPath $target)){Copy-Item -LiteralPath $desktop -Destination $target -Recurse}
    Copy-Item -LiteralPath $runtime.FullName -Destination $target -Force
    Copy-Item -LiteralPath "$stage\compile\StudioCompute.dll" -Destination $target -Force
    return
}
Copy-Item -LiteralPath $runtime.FullName -Destination $desktop -Force
Copy-Item -LiteralPath "$stage\compile\StudioCompute.dll" -Destination "$desktop\StudioCompute.dll" -Force

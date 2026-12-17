# Stage the optional Win64 CryAnimation module without replacing the engine's bin/win_x64.
param([string]$BuildTree='solutions_cmake/win64_vs2026')
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..\..\..").Path
$project=Join-Path $root "$BuildTree\Code\CryEngine\CryAnimation\CryAnimation.vcxproj"
$stage=Join-Path $root 'solutions_cmake\virtualstudio-content5'
$desktop=Join-Path $root 'bin\virtualstudio_qa'
$code=(Resolve-Path "$PSScriptRoot\..\Code").Path
$vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild=& $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild -or !(Test-Path -LiteralPath $project)) {throw 'Configure Win64 and install MSBuild first'}
if (!(Test-Path -LiteralPath "$desktop\GameLauncher.exe")) { throw 'Missing private desktop launcher' }
$oldCL=$env:CL
$oldLink=$env:_LINK_
try {
    $env:CL="/DCRY_STUDIO_POSTSKIN=1 /I`"$code`""
    $env:_LINK_="/IMPLIB:`"$stage\compiled\CryAnimation.lib`" /PDB:`"$stage\compiled\CryAnimation.pdb`""
    & $msbuild $project /nologo /v:minimal /t:Build /p:Configuration=Profile /p:Platform=x64 /p:BuildProjectReferences=false "/p:OutDir=$stage/compiled/" "/p:IntDir=$stage/v5obj/" /p:UseMultiToolTask=true /m:3
    if ($LASTEXITCODE) {throw 'Private CryAnimation build failed'}
} finally {
    $env:CL=$oldCL
    $env:_LINK_=$oldLink
}
& "$PSScriptRoot\build.cmd"
if ($LASTEXITCODE) {throw 'VirtualStudio build failed'}
Copy-Item -LiteralPath "$stage\compiled\CryAnimation.dll" -Destination "$desktop\CryAnimation.dll" -Force

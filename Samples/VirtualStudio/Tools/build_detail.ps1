# Stage the optional Win64 CryAnimation module without replacing the engine's bin/win_x64.
param([string]$BuildTree='solutions_cmake/win64_vs2026',[switch]$Audit,[switch]$StageOnly)
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot\..\..\..").Path
$project=Join-Path $root "$BuildTree\Code\CryEngine\CryAnimation\CryAnimation.vcxproj"
$stage=Join-Path $root 'solutions_cmake\virtualstudio-content6'
$desktop=Join-Path $root 'bin\virtualstudio_qa'
$code=(Resolve-Path "$PSScriptRoot\..\Code").Path
$vswhere=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$msbuild=& $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild -or !(Test-Path -LiteralPath $project)) {throw 'Configure Win64 and install MSBuild first'}
if (!(Test-Path -LiteralPath "$desktop\GameLauncher.exe")) { throw 'Missing private desktop launcher' }
& "$PSScriptRoot\build_compute.cmd"
if ($LASTEXITCODE) {throw 'Private hardware shader validation failed'}
$oldCL=$env:CL
$oldLink=$env:_LINK_
try {
    $sub=if($Audit){'audit'}else{'compile'}
    $obj=if($Audit){'auditobj'}else{'v6obj'}
    New-Item -ItemType Directory -Path "$stage\$sub" -Force|Out-Null
    $env:CL="/DCRY_STUDIO_POSTSKIN=1 /I`"$code`""
    if($Audit){$env:CL+=' /DCRY_STUDIO_SURFACE_TEST=1'}
    $env:_LINK_="/IMPLIB:`"$stage\$sub\CryAnimation.lib`" /PDB:`"$stage\$sub\CryAnimation.pdb`""
    & $msbuild $project /nologo /v:minimal /t:Build /p:Configuration=Profile /p:Platform=x64 /p:BuildProjectReferences=false "/p:OutDir=$stage/$sub/" "/p:StudioIntDir=$stage/$obj" "/p:ForceImportBeforeCppTargets=$PSScriptRoot/StudioIntermediate.targets" /p:UseMultiToolTask=true /m:3
    if ($LASTEXITCODE) {throw 'Private CryAnimation build failed'}
} finally {
    $env:CL=$oldCL
    $env:_LINK_=$oldLink
}
if($StageOnly){return}
if($Audit){
    $target="$stage\record-bin"
    if(!(Test-Path -LiteralPath $target)){Copy-Item -LiteralPath $desktop -Destination $target -Recurse}
    Copy-Item -LiteralPath "$stage\audit\CryAnimation.dll","$stage\compile\StudioCompute.dll" -Destination $target -Force
    return
}
& "$PSScriptRoot\build.cmd"
if ($LASTEXITCODE) {throw 'VirtualStudio build failed'}
Copy-Item -LiteralPath "$stage\$sub\CryAnimation.dll" -Destination "$desktop\CryAnimation.dll" -Force
Copy-Item -LiteralPath "$stage\compile\StudioCompute.dll" -Destination "$desktop\StudioCompute.dll" -Force

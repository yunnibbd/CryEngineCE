param(
    [ValidateRange(1,20)][int]$Repeats = 5,
    [ValidateRange(1,20)][int]$FirstPair = 1,
    [string]$BaselineBin = 'bin/win_x64',
    [string]$CandidateBin = 'bin/virtualstudio_qa'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../../..").Path
$qa = "$root/solutions_cmake/virtualstudio-qa"
$run = Get-Date -Format 'yyyyMMdd-HHmmss'
$report = "$qa/verification/$run"
[void](New-Item -ItemType Directory -Path $report)
Write-Output $report
$(foreach ($folder in @($BaselineBin,$CandidateBin)) {
    foreach ($file in @('GameLauncher.exe','CryAnimation.dll','CryRenderD3D11.dll')) {
        Get-FileHash -LiteralPath "$root/$folder/$file" | Select-Object Path,Hash
    }
}) | ConvertTo-Json | Set-Content -Encoding utf8 "$report/binaries.json"

function Invoke-StudioRun([string]$name, [string]$bin, [string[]]$switches) {
    $target = "$report/$name"
    [void](New-Item -ItemType Directory -Path $target)
    $file = "vs-$run-$name.log"
    $argsList = @('-project',('"{0}/VirtualStudio.cryproject"' -f $qa),'-devmode','-windowed','-logfile',$file,'-studioTest') + $switches
    $start = [DateTime]::UtcNow
    $p = Start-Process -FilePath "$root/$bin/GameLauncher.exe" -ArgumentList $argsList -WorkingDirectory $root -PassThru -WindowStyle Hidden
    if (!$p.WaitForExit(100000)) { throw "$name timed out, inspect $file and process $($p.Id)" }
    $p.Refresh()
    Copy-Item -LiteralPath "$root/$file" -Destination "$target/studio.log"
    $trace = Get-Content -LiteralPath "$target/studio.log"
    if ($p.ExitCode -ne 0 -or !($trace -match 'System:Quit') -or ($trace -match 'Assertion Failed|\[Studio\] FAILED to bind') -or
        @($trace -match '\[StudioTiming\]').Count -ne 240 -or @($trace -match 'capture=\w+ saved=1').Count -ne 12) {
        throw "Run $name failed, exit $($p.ExitCode), see $target/studio.log"
    }
    $prefix = 'studio_'
    if ($switches -contains '-studioPose') { $prefix += 'pose_' }
    if ($switches -contains '-studioCPU') { $prefix += 'cpu_' } else { $prefix += 'gpu_' }
    foreach ($step in 'side','back','pair','edit','outfit','undo','face','rest','reset','far','return','other') {
        $shot = Get-Item -LiteralPath "$qa/$prefix$step.jpg"
        if ($shot.LastWriteTimeUtc -lt $start -or !$shot.Length) { throw "Missing new $step frame" }
        Copy-Item -LiteralPath $shot.FullName -Destination "$target/$step.jpg"
    }
    Write-Output "OK $name"
}

if ($FirstPair -eq 1) {
    Invoke-StudioRun poseGPU $CandidateBin @('-studioPose')
    Invoke-StudioRun poseCPU $CandidateBin @('-studioPose','-studioCPU')
    Invoke-StudioRun manualCPU $CandidateBin @('-studioCPU')
}
for ($n=$FirstPair; $n -lt $FirstPair + $Repeats; ++$n) {
    Invoke-StudioRun "baseline$n" $BaselineBin @()
    Invoke-StudioRun "candidate$n" $CandidateBin @()
}

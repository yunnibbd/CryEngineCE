param(
	[string]$Configuration = "Profile",
	[string]$BuildRoot = "solutions_cmake/fairygui_ci"
)

$ErrorActionPreference = "Stop"
$RepositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "../..")).Path
$CMake = Join-Path $RepositoryRoot "Tools/CMake/Win32/bin/cmake.exe"
$CTest = Join-Path $RepositoryRoot "Tools/CMake/Win32/bin/ctest.exe"

function Invoke-Checked {
	param([string]$Executable, [string[]]$Arguments)
	# Route child-process output directly to the host. PowerShell otherwise adds every
	# stdout line to the function return pipeline, which corrupts callers that expect
	# Configure-Axis to return only its build directory.
	& $Executable @Arguments | Out-Host
	$ExitCode = $LASTEXITCODE
	if ($ExitCode -ne 0) {
		throw "Command failed ($ExitCode): $Executable $($Arguments -join ' ')"
	}
}

function Configure-Axis {
	param([string]$Name, [string[]]$Options)
	$Directory = Join-Path $RepositoryRoot "$BuildRoot/$Name"
	$Arguments = @("-S", $RepositoryRoot, "-B", $Directory,
		"-G", "Visual Studio 17 2022", "-A", "x64") + $Options
	Invoke-Checked $CMake $Arguments
	return $Directory
}

function Assert-SolutionExcludesFairyGUI {
	param([string]$Directory, [string]$Axis)
	$Solution = Get-ChildItem -LiteralPath $Directory -Filter "*.sln" | Select-Object -First 1
	if ($null -eq $Solution) {
		throw "$Axis did not generate a Visual Studio solution"
	}
	if (Select-String -LiteralPath $Solution.FullName -Pattern "FairyGUI" -Quiet) {
		throw "$Axis unexpectedly contains FairyGUI targets"
	}
}

Push-Location $RepositoryRoot
try {
	$Strict = Configure-Axis "strict" @(
		"-DOPTION_FAIRYGUI=ON",
		"-DOPTION_FAIRYGUI_TESTS=ON",
		"-DOPTION_FAIRYGUI_TOOLS=ON",
		"-DOPTION_SCALEFORM=OFF",
		"-DPLUGIN_SCALEFORM_SCHEMATYC=OFF",
		"-DOPTION_UNITY_BUILD=OFF",
		"-DOPTION_PCH=OFF",
		"-DOPTION_SANDBOX=OFF"
	)
	foreach ($Target in @("FairyGUIUnitTest", "FairyGUIPackageValidator",
		"FairyGUIScreenshotComparator", "CryFairyGUI",
		"CryRenderD3D11", "CryRenderD3D12", "CryRenderVulkan")) {
		Invoke-Checked $CMake @("--build", $Strict, "--config", $Configuration,
			"--target", $Target, "--parallel")
	}
	Invoke-Checked $CTest @("--test-dir", $Strict, "-C", $Configuration,
		"-L", "fairygui", "--output-on-failure")
	if ($Configuration -ne "Debug") {
		Invoke-Checked $CMake @("--build", $Strict, "--config", "Debug",
			"--target", "FairyGUIUnitTest", "--parallel")
		Invoke-Checked $CTest @("--test-dir", $Strict, "-C", "Debug",
			"-L", "fairygui", "--output-on-failure")
	}

	$Compat = Configure-Axis "compat" @(
		"-DOPTION_FAIRYGUI=ON",
		"-DOPTION_FAIRYGUI_TESTS=ON",
		"-DOPTION_FAIRYGUI_TOOLS=OFF",
		"-DOPTION_SCALEFORM=ON",
		"-DOPTION_UNITY_BUILD=ON",
		"-DOPTION_PCH=ON",
		"-DOPTION_SANDBOX=OFF"
	)
	foreach ($Target in @("FairyGUIUnitTest", "CryFairyGUI",
		"CryRenderD3D11", "CryRenderD3D12", "CryRenderVulkan")) {
		Invoke-Checked $CMake @("--build", $Compat, "--config", $Configuration,
			"--target", $Target, "--parallel")
	}
	Invoke-Checked $CTest @("--test-dir", $Compat, "-C", $Configuration,
		"-L", "fairygui", "--output-on-failure")

	$Static = Configure-Axis "static" @(
		"-DOPTION_FAIRYGUI=ON",
		"-DOPTION_FAIRYGUI_TESTS=OFF",
		"-DOPTION_FAIRYGUI_TOOLS=OFF",
		"-DOPTION_STATIC_LINKING=ON",
		"-DOPTION_SANDBOX=OFF"
	)
	Invoke-Checked $CMake @("--build", $Static, "--config", $Configuration,
		"--target", "CryFairyGUI", "--parallel")

	$Dedicated = Configure-Axis "dedicated" @(
		"-DOPTION_FAIRYGUI=ON",
		"-DOPTION_FAIRYGUI_TESTS=OFF",
		"-DOPTION_FAIRYGUI_TOOLS=OFF",
		"-DOPTION_DEDICATED_SERVER=ON",
		"-DOPTION_SANDBOX=OFF"
	)
	Assert-SolutionExcludesFairyGUI $Dedicated "Dedicated Server"

	$Disabled = Configure-Axis "disabled" @(
		"-DOPTION_FAIRYGUI=OFF",
		"-DOPTION_FAIRYGUI_TESTS=OFF",
		"-DOPTION_FAIRYGUI_TOOLS=OFF",
		"-DOPTION_SANDBOX=OFF"
	)
	Assert-SolutionExcludesFairyGUI $Disabled "FairyGUI OFF"

	Write-Host "FairyGUI Windows validation matrix passed." -ForegroundColor Green
}
finally {
	Pop-Location
}

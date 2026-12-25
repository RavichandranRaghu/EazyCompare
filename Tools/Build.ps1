# Builds everything on a new computer with one command: helper programs, the program and its File Explorer menus.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Use: powershell -ExecutionPolicy Bypass -File Tools\Build.ps1 [-Platform x64|arm64|x86] [-Test] [-Package]
#   -Test     runs the unit tests afterwards
#   -Package  makes the installer and the portable ZIP afterwards
# The steps are the same as in .github/workflows/main.yml.
param([ValidateSet('x64', 'arm64', 'x86')][string]$Platform = 'x64', [switch]$Test, [switch]$Package)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuild = if (Test-Path $vswhere) { & $vswhere -products * -version '[17,18)' -latest -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1 }
$missing = @()
if (-not $msbuild) { $missing += 'Visual Studio 2022 or its Build Tools' }
if (-not (Get-Command git -ErrorAction Ignore)) { $missing += 'Git' }
if (-not (@($env:ProgramFiles, ${env:ProgramFiles(x86)}) | Where-Object { Test-Path "$_\7-Zip\7z.exe" })) { $missing += '7-Zip' }
if ($Package -and -not (@("$env:LOCALAPPDATA\Programs", ${env:ProgramFiles(x86)}, $env:ProgramFiles) | Where-Object { Test-Path "$_\Inno Setup 6\ISCC.exe" })) { $missing += 'Inno Setup 6' }
if ($missing) { throw "Install this first, see Docs\BUILDING.md: $($missing -join ', ')" }

$oldPath = $env:PATH
Push-Location $root
try {
	# The build starts scripts of this folder by their name only
	$env:PATH = "$root;$env:PATH"
	# Only the libraries themselves. What is inside them is not needed, and some of it asks for an SSH key of GitHub.
	if (git submodule status | Where-Object { $_ -match '^-' }) {
		git -c core.longpaths=true submodule update --init --depth 1 --jobs 4
		if ($LASTEXITCODE -ne 0) { throw 'Git could not get the libraries' }
	}
	$folder = @{ x64 = 'x64'; arm64 = 'ARM64'; x86 = 'x86' }[$Platform]
	if (-not (Test-Path "Build\$folder\Release\Merge7z\Merge7z.dll")) { cmd /c DownloadDeps.cmd }
	if (-not (Test-Path "Build\$folder\Release\Merge7z\Merge7z.dll")) { throw 'DownloadDeps.cmd did not get the helper programs' }

	$options = '/t:Build', '/p:Configuration=Release', '/m', '/v:m', '/nologo'
	function Build([string]$project, [string[]]$more) {
		Write-Host "Building $project"
		& $msbuild $project $options $more
		if ($LASTEXITCODE -ne 0) { throw "$project was not built" }
	}
	Build 'EazyCompare.sln' "/p:Platform=$folder"
	Build 'ShellExtension\ShellExtension\ShellExtension.vcxproj' "/p:Platform=$(if ($Platform -eq 'x86') { 'Win32' } else { $folder })"
	# There is no 32-bit Windows 11
	if ($Platform -ne 'x86') { Build 'ShellExtension\EazyCompareContextMenu\EazyCompareContextMenu.vcxproj' "/p:Platform=$folder", "/p:SolutionDir=$root\ShellExtension\" }
	Copy-Item 'ColorSchemes\*.ini' "Build\$folder\Release\ColorSchemes"
	Write-Host "Made $root\Build\$folder\Release\EazyCompare.exe"

	if ($Test) {
		if ($Platform -eq 'arm64' -and $env:PROCESSOR_ARCHITECTURE -ne 'ARM64') { throw 'The ARM64 tests run only on an ARM computer' }
		Push-Location 'Testing\GoogleTest\UnitTests'
		try { .\UnitTests.exe --gtest_brief=1; if ($LASTEXITCODE -ne 0) { throw 'Some tests failed' } } finally { Pop-Location }
	}
	if ($Package) { & "$root\Installer\EazyCompare\MakePackage.ps1" -Platform $Platform }
} finally {
	Pop-Location
	$env:PATH = $oldPath
}

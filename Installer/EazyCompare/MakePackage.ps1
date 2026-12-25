# Makes the portable ZIP and the installer of Eazy Compare from a finished Release build.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Use: powershell -ExecutionPolicy Bypass -File Installer\EazyCompare\MakePackage.ps1 [-Platform x64|arm64|x86]
param([ValidateSet('x64', 'arm64', 'x86')][string]$Platform = 'x64')

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$release = "$root\Build\$Platform\Release"
$output = "$root\Build\EazyCompare"
$package = "$output\EazyCompare"
$exe = "$release\EazyCompare.exe"
if (-not (Test-Path $exe)) { throw "Build the program first: $exe" }
$version = (Get-Item $exe).VersionInfo.ProductVersion.Trim()

if (Test-Path $package) { Remove-Item $package -Recurse -Force }
New-Item -ItemType Directory -Force $package | Out-Null
Copy-Item $exe, "$release\EazyCompare.VisualElementsManifest.xml" $package
foreach ($folder in 'Commands', 'Filters', 'Languages', 'LogoImages', 'Merge7z', 'MergePlugins', 'TreeSitterGrammars', 'WinIMerge', 'WinWebDiff', 'darkmodelib', 'frhed') {
	if (Test-Path "$release\$folder") { Copy-Item "$release\$folder" $package -Recurse } else { Write-Warning "Not found: $folder" }
}
$menu = "$release\$(@{ x64 = 'ShellExtensionx64'; arm64 = 'ShellExtensionARM64'; x86 = 'ShellExtensionU' }[$Platform]).dll"
if (-not (Test-Path $menu)) { throw "Build the File Explorer menu first: $menu" }
Copy-Item $menu "$package\EazyCompareMenu.dll"
# For the first right-click menu of Windows 11, see ShellExtension\Windows11Menu.ps1. There is no 32-bit Windows 11.
if ($Platform -ne 'x86') { Copy-Item "$release\EazyCompareContextMenu.dll" $package }
Copy-Item "$root\ColorSchemes" $package -Recurse
Get-ChildItem $package -Recurse -Include *.pdb, *.map, *.lib, *.exp | Remove-Item
Copy-Item ('LICENSE', 'NOTICE', 'ATTRIBUTION', 'README', 'CONTRIBUTING', 'CODE_OF_CONDUCT', 'SECURITY', 'SUPPORT', 'ROADMAP' | ForEach-Object { "$root\$_.md" }) $package
# GNU patch is distributed under the GPL v3, which must go with it
Copy-Item "$root\Externals\patch\src\COPYING" "$package\Commands\msys2\COPYING-patch.txt"
# Texts of the licences of the parts inside the program and of the GNU programs
$licences = New-Item -ItemType Directory "$package\Licences"
Copy-Item "$root\Docs\Licences\*.txt" $licences
foreach ($part in @{ Boost = "boost\LICENSE_1_0.txt"; POCO = "poco\LICENSE"; "Tree-sitter" = "tree-sitter\LICENSE"; WIL = "wil\LICENSE"; LibXDiff = "xdiff\COPYING"; StackWalker = "StackWalker\LICENSE" }.GetEnumerator()) { Copy-Item "$root\Externals\$($part.Value)" "$licences\$($part.Key).txt" }
New-Item -ItemType Directory "$package\Docs\Images", "$package\Docs\Users" | Out-Null
Copy-Item "$root\Docs\USER-GUIDE.md", "$root\Docs\CHANGES.md", "$root\Docs\BUILDING.md", "$root\Docs\DEVELOPMENT.md", "$root\Docs\VERSIONS.md", "$root\Docs\ORIGINAL-WORK.md", "$root\Docs\WinMerge-README.md" "$package\Docs"
Copy-Item "$root\Docs\Images\*" "$package\Docs\Images"
New-Item -ItemType Directory "$package\Artwork" | Out-Null
Copy-Item "$root\Artwork\logo.svg" "$package\Artwork"
Copy-Item "$root\Docs\Users\Contributors.txt" "$package\Docs\Users"
# With this file the program keeps its settings in its own folder
Set-Content "$package\EazyCompare.ini" '[EazyCompare]' -Encoding Ascii

$zip = "$output\EazyCompare-$version-$Platform-Portable.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path $package -DestinationPath $zip
Write-Host "Made $zip"

$iscc = @("$env:LOCALAPPDATA\Programs", ${env:ProgramFiles(x86)}, $env:ProgramFiles) | ForEach-Object { "$_\Inno Setup 6\ISCC.exe" } | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { Write-Warning 'Inno Setup 6 was not found, so no installer was made.'; exit 0 }
& $iscc /Qp "/DAppVersion=$version" "/DPlatform=$Platform" "/DPackageDir=$package" "/DOutputDir=$output" "$PSScriptRoot\EazyCompare.iss"
if ($LASTEXITCODE -ne 0) { throw 'The installer could not be made.' }
$sums = Get-ChildItem $output -File | Where-Object { $_.Extension -in ".zip", ".exe" } | ForEach-Object { '{0}  {1}' -f (Get-FileHash $_.FullName).Hash.ToLower(), $_.Name }
Set-Content "$output\SHA256.txt" $sums -Encoding Ascii
Write-Host "Made the installer in $output"

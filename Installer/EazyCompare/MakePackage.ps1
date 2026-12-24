# Makes the portable ZIP and the installer of Eazy Compare from a finished x64 Release build.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Use: powershell -ExecutionPolicy Bypass -File Installer\EazyCompare\MakePackage.ps1

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$release = "$root\Build\x64\Release"
$output = "$root\Build\EazyCompare"
$package = "$output\EazyCompare"
$exe = "$release\EazyCompare.exe"
if (-not (Test-Path $exe)) { throw "Build the program first: $exe" }
$version = (Get-Item $exe).VersionInfo.FileVersionRaw.ToString()

if (Test-Path $package) { Remove-Item $package -Recurse -Force }
New-Item -ItemType Directory -Force $package | Out-Null
Copy-Item $exe, "$release\EazyCompare.VisualElementsManifest.xml" $package
foreach ($folder in 'Commands', 'Filters', 'Languages', 'LogoImages', 'Merge7z', 'MergePlugins', 'TreeSitterGrammars', 'WinIMerge', 'WinWebDiff', 'darkmodelib', 'frhed') {
	if (Test-Path "$release\$folder") { Copy-Item "$release\$folder" $package -Recurse } else { Write-Warning "Not found: $folder" }
}
$menu = "$release\ShellExtensionx64.dll"
if (-not (Test-Path $menu)) { throw "Build the File Explorer menu first: $menu" }
Copy-Item $menu "$package\EazyCompareMenu.dll"
Copy-Item "$root\ColorSchemes" $package -Recurse
Get-ChildItem $package -Recurse -Include *.pdb, *.map, *.lib, *.exp | Remove-Item
Copy-Item ('LICENSE', 'NOTICE', 'ATTRIBUTION', 'README', 'CONTRIBUTING', 'CODE_OF_CONDUCT', 'SECURITY', 'SUPPORT', 'ROADMAP' | ForEach-Object { "$root\$_.md" }) $package
# GNU patch is distributed under the GPL v3, which must go with it
Copy-Item "$root\Externals\patch\src\COPYING" "$package\Commands\msys2\COPYING-patch.txt"
New-Item -ItemType Directory "$package\Docs\Images", "$package\Docs\Users" | Out-Null
Copy-Item "$root\Docs\USER-GUIDE.md", "$root\Docs\CHANGES.md", "$root\Docs\BUILDING.md", "$root\Docs\WinMerge-README.md" "$package\Docs"
Copy-Item "$root\Docs\Images\*" "$package\Docs\Images"
Copy-Item "$root\Docs\Users\Contributors.txt" "$package\Docs\Users"
# With this file the program keeps its settings in its own folder
Set-Content "$package\EazyCompare.ini" '[EazyCompare]' -Encoding Ascii

$zip = "$output\EazyCompare-$version-x64-Portable.zip"
if (Test-Path $zip) { Remove-Item $zip }
Compress-Archive -Path $package -DestinationPath $zip
Write-Host "Made $zip"

$iscc = @("$env:LOCALAPPDATA\Programs", ${env:ProgramFiles(x86)}, $env:ProgramFiles) | ForEach-Object { "$_\Inno Setup 6\ISCC.exe" } | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { Write-Warning 'Inno Setup 6 was not found, so no installer was made.'; exit 0 }
& $iscc /Qp "/DAppVersion=$version" "/DPackageDir=$package" "/DOutputDir=$output" "$PSScriptRoot\EazyCompare.iss"
if ($LASTEXITCODE -ne 0) { throw 'The installer could not be made.' }
$sums = Get-ChildItem $output -File | Where-Object { $_.Extension -in ".zip", ".exe" } | ForEach-Object { '{0}  {1}' -f (Get-FileHash $_.FullName).Hash.ToLower(), $_.Name }
Set-Content "$output\SHA256.txt" $sums -Encoding Ascii
Write-Host "Made the installer in $output"

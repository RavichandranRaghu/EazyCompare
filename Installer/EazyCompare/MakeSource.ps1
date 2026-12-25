# Collects the source code that belongs to a release, as the GPL and LGPL ask for.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Use: pwsh Installer/EazyCompare/MakeSource.ps1 [-Output <folder>]
# The submodules must be there: git submodule update --init --recursive
#
# It makes two files:
#   EazyCompare-<version>-Source.zip      this repository with all libraries, and the source of Merge7z
#   EazyCompare-<version>-GNU-Source.zip  GNU patch, the MSYS2 runtime and the GCC runtime, as MSYS2 publishes them
param([string]$Output = "$PSScriptRoot/../../Build/EazyCompare", [string]$Root = "$PSScriptRoot/../..")

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$Root = (Resolve-Path $Root).Path
$Output = (New-Item -ItemType Directory -Force $Output).FullName
$numbers = [regex]::Match((Get-Content "$Root/Version.h" -Raw), '(?m)^#define\s+STRPRODUCTVER\s+"(\d+\.\d+\.\d+(?:-beta\.\d+)?)"').Groups[1].Value
if (-not $numbers) { throw 'No version number in Version.h' }
$name = "EazyCompare-$numbers"
$work = Join-Path ([IO.Path]::GetTempPath()) "eazy-source-$PID"
$source = "$work/$name-source"
$gnu = "$work/$name-gnu-source"
New-Item -ItemType Directory $source, $gnu | Out-Null

# The files of one repository at its current commit, without its history. Links to other files are left out,
# because Windows cannot unpack them; the files they point to are there.
function Copy-Repository([string]$repository, [string]$target) {
	New-Item -ItemType Directory -Force $target | Out-Null
	$links = @(git -C $repository ls-files -s | Where-Object { $_ -match '^120000 ' } | ForEach-Object { ($_ -split "`t", 2)[1] })
	foreach ($link in $links) { Write-Host "Left out, a link: $target/$link -> $(git -C $repository show "HEAD:$link")" }
	git -C $repository archive --format=tar -o "$work/part.tar" HEAD '--' '.' @($links | ForEach-Object { ":(exclude,literal)$_" })
	tar -xf "$work/part.tar" -C $target
	Remove-Item "$work/part.tar"
}

try {
	Copy-Repository $Root $source
	foreach ($line in git -C $Root submodule status --recursive) {
		if ($line -notmatch '^(.)([0-9a-f]+) (.+?)( \(.*\))?$') { throw "Not understood: $line" }
		$state, $path = $Matches[1], $Matches[3]
		# Sample files of the syntax parsers, no source code
		if ($path -match '/examples/') { continue }
		if ($state -ne ' ') { throw "The submodule $path is missing or at another commit" }
		Copy-Repository "$Root/$path" "$source/$path"
	}

	# Merge7z is not a submodule. The commit is the one of the version in DownloadDeps.cmd.
	$merge7z = @{ Version = 'v2606.0'; Commit = '9da8bf728307647646e77a75305e5697c43f92ab' }
	if ((Get-Content "$Root/DownloadDeps.cmd" -Raw) -notmatch [regex]::Escape("/merge7z/releases/download/$($merge7z.Version)/")) { throw 'DownloadDeps.cmd has another version of Merge7z' }
	git clone -q --depth 1 --branch $merge7z.Version --recurse-submodules --shallow-submodules https://github.com/WinMerge/merge7z.git "$work/merge7z"
	if ((git -C "$work/merge7z" rev-parse HEAD) -ne $merge7z.Commit) { throw 'The source of Merge7z has changed' }
	Copy-Repository "$work/merge7z" "$source/Externals/merge7z"
	Copy-Repository "$work/merge7z/7zip" "$source/Externals/merge7z/7zip"

	# The source packages of the programs that DownloadDeps.cmd takes from MSYS2
	$packages = @(
		@{ Program = 'patch-2.7.6-3'; File = 'patch-2.7.6-3.src.tar.zst'; Hash = 'df9a99ee825845b761911f2d1f29024468cb7a7811d1717fe8fa8d08348314e1' }
		@{ Program = 'msys2-runtime-3.3.6-16'; File = 'msys2-runtime-3.3-3.3.6-16.src.tar.zst'; Hash = '5640368741dc1a951f2f88db71ffede66704a2e7e00e9d59ae783c182528f5d7' }
		@{ Program = 'gcc-libs-13.3.0-1'; File = 'gcc-13.3.0-1.src.tar.zst'; Hash = '72f93b87a75e8c46d6e5a4f448e335e16837cb57beeb6666b5d677941eb96523' }
	)
	foreach ($package in $packages) {
		if ((Get-Content "$Root/DownloadDeps.cmd" -Raw) -notmatch [regex]::Escape("/$($package.Program)-i686.pkg.tar.zst")) { throw "DownloadDeps.cmd does not have $($package.Program)" }
		$file = "$gnu/$($package.File)"
		Invoke-WebRequest "https://repo.msys2.org/msys/sources/$($package.File)" -OutFile $file -MaximumRetryCount 4 -RetryIntervalSec 10
		if ((Get-FileHash $file).Hash -ne $package.Hash) { throw "$($package.File) is damaged or has changed" }
	}
	Set-Content "$gnu/README.txt" @"
Source code of the GNU programs that Eazy Compare $numbers ships in Commands\msys2:

patch.exe          GNU patch 2.7.6            GPL-3.0-or-later
msys-2.0.dll       MSYS2 runtime 3.3.6        LGPL-3.0-or-later
msys-gcc_s-1.dll   GCC runtime 13.3.0         GPL-3.0-or-later with the GCC runtime exception

The files are unchanged source packages of MSYS2, https://www.msys2.org/. Each has the original source,
the changes of MSYS2 and the file PKGBUILD, which says how it is built. 7-Zip or tar can open them.
"@

	foreach ($part in @{ Folder = $source; File = "$name-Source.zip" }, @{ Folder = $gnu; File = "$name-GNU-Source.zip" }) {
		$zip = "$Output/$($part.File)"
		if (Test-Path $zip) { Remove-Item $zip }
		[IO.Compression.ZipFile]::CreateFromDirectory($part.Folder, $zip, 'Optimal', $true)
		"Made $zip ($([math]::Round((Get-Item $zip).Length / 1MB)) MB)"
	}
} finally {
	Remove-Item $work -Recurse -Force
}

# Checks the repository rules in CONTRIBUTING.md that a program can check.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Use: pwsh Testing/CheckRepoRules.ps1   (needs the full Git history)

$ErrorActionPreference = 'Stop'
Set-Location (Resolve-Path "$PSScriptRoot/..")
$winmerge = '0836245a2f4103069d158de8c4e02b6ece6e95b6'  # the WinMerge 2.16.60.2 commit this project started from
$problems = [System.Collections.Generic.List[string]]::new()

function Get-ChangedFile([string[]]$patterns) {
	$files = git -c core.quotepath=off diff --name-only --no-renames --diff-filter=AM $winmerge -- $patterns
	if ($LASTEXITCODE -ne 0) { throw 'Git could not compare with the WinMerge version. Is the full history there?' }
	$files
}

# Rule 16: changed and new source files carry a notice
$sources = @(Get-ChangedFile 'Src/*.cpp', 'Src/*.h', 'Src/*.rc', 'ShellExtension/*.cpp', 'ShellExtension/*.h', 'ShellExtension/*.rc', 'Externals/crystaledit/*.cpp', 'Externals/crystaledit/*.h')
foreach ($file in $sources) {
	if ((Get-Content -LiteralPath $file -TotalCount 6) -join "`n" -notmatch 'Eazy Compare') {
		$problems.Add("${file}: no Eazy Compare notice in the first lines (rule 16)")
	}
}

# Rule 14: every new or changed picture, theme, font and sound is listed in ATTRIBUTION.md
$listed = [regex]::Matches((Get-Content ATTRIBUTION.md -Raw), '`([^`]+)`') | ForEach-Object { $_.Groups[1].Value }
$assets = @(Get-ChangedFile '*.png', '*.ico', '*.bmp', '*.svg', '*.gif', '*.jpg', '*.jpeg', '*.webp', '*.cur', '*.ttf', '*.otf', '*.woff', '*.woff2', '*.wav', '*.mp3', '*.mp4', '*.pdf', 'ColorSchemes/Eazy*.ini')
foreach ($file in $assets) {
	if (-not ($listed | Where-Object { $file -like $_ })) { $problems.Add("${file}: not listed in ATTRIBUTION.md (rule 14)") }
}

# Rule 15: every library in Externals is in NOTICE.md
$notice = (Get-Content NOTICE.md -Raw) -replace '-'
$libraries = @(git ls-files -- Externals | ForEach-Object { ($_ -split '/')[1] } | Sort-Object -Unique | Where-Object { $_ -notlike '*.txt' })
foreach ($library in $libraries) {
	if ($notice -notmatch [regex]::Escape(($library -replace '-'))) { $problems.Add("Externals/${library}: not listed in NOTICE.md (rule 15)") }
}

# Docs/VERSIONS.md: settings and command-line options of the last finished version stay until the first number goes up
$version = [semver][regex]::Match((Get-Content Version.h -Raw), 'STRPRODUCTVER\s+"([^"]+)"').Groups[1].Value
$finished = git tag -l 'eazy-v*' | ForEach-Object { [semver]($_ -replace '^eazy-v') } | Where-Object { -not $_.PreReleaseLabel -and $_.Major -eq $version.Major -and $_ -le $version } | Sort-Object | Select-Object -Last 1
if ($finished) {
	foreach ($part in @{ File = 'Src/OptionsDef.h'; Name = '_T\("([^"]+)"' }, @{ File = 'Src/MergeCmdLineInfo.cpp'; Name = 'param == _T\("([^"]*)"' }) {
		$old = (git show "eazy-v${finished}:$($part.File)") -join "`n"
		if ($LASTEXITCODE -ne 0) { throw "$($part.File) of $finished could not be read" }
		$now = [regex]::Matches((Get-Content $part.File -Raw), $part.Name) | ForEach-Object { $_.Groups[1].Value }
		foreach ($name in [regex]::Matches($old, $part.Name) | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique) {
			if ($name -cnotin $now) { $problems.Add("$($part.File): '$name' of version $finished is gone (Docs/VERSIONS.md)") }
		}
	}
	"Compared settings and command-line options with version $finished."
}

# Links from our documents to files in this repository
$links = 0
$documents = @(git ls-files -- ':(glob)*.md' ':(glob)Docs/*.md') | Where-Object { $_ -notin 'Docs/WinMerge-README.md', 'LICENSE.md' }
foreach ($document in $documents) {
	$text = Get-Content -LiteralPath $document -Raw
	foreach ($match in [regex]::Matches($text, '\]\(([^)\s]+)\)|(?:src|href)="([^"]+)"')) {
		$target = ($match.Groups[1].Value + $match.Groups[2].Value) -replace '#.*$'
		if (-not $target -or $target -match '^[a-z]+:') { continue }
		$links++
		$path = Join-Path $PWD (Split-Path $document) ([uri]::UnescapeDataString($target))
		if (-not (Test-Path -LiteralPath $path)) { $problems.Add("${document}: the link to $target does not work") }
	}
}

"Checked $($sources.Count) source files, $($assets.Count) pictures and themes, $($libraries.Count) libraries, and $links links in $(@($documents).Count) documents."
if ($problems.Count) { $problems | ForEach-Object { "PROBLEM  $_" }; exit 1 }
'No problems found.'

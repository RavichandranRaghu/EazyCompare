# Installs a published version and updates it to another published one, with the buttons that a user clicks.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# It changes the installed programs of this computer. It is made for the build computers of GitHub.
param([Parameter(Mandatory)][string]$From, [Parameter(Mandatory)][string]$To, [int]$Beta = 1)

$ErrorActionPreference = 'Stop'
$folder = "$env:LOCALAPPDATA\Programs\Eazy Compare"
$program = "$folder\EazyCompare.exe"
if (Test-Path $program) { throw 'Eazy Compare is already installed here. This test would change it.' }
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public static class Line {
	delegate bool Each(IntPtr h, IntPtr l);
	[DllImport("user32")] static extern bool EnumChildWindows(IntPtr h, Each e, IntPtr l);
	[DllImport("user32")] static extern bool IsWindowVisible(IntPtr h);
	[DllImport("user32")] static extern IntPtr GetParent(IntPtr h);
	[DllImport("user32")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
	[DllImport("user32", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
	static string Text(IntPtr h) { var s = new StringBuilder(500); GetWindowText(h, s, 500); return s.ToString(); }
	static List<IntPtr> All(IntPtr w) { var r = new List<IntPtr>(); EnumChildWindows(w, (h, l) => { if (IsWindowVisible(h)) r.Add(h); return true; }, IntPtr.Zero); return r; }
	// The button of the update line and its text
	public static string Read(IntPtr w) {
		foreach (var h in All(w)) { var t = Text(h); if (t == "Download" || t == "Restart" || t == "Try Again" || t == "Cancel") return t + ": " + Text(GetParent(h)); }
		return "";
	}
	public static void Click(IntPtr w, string button) { foreach (var h in All(w)) if (Text(h) == button) { PostMessage(h, 0xF5, IntPtr.Zero, IntPtr.Zero); return; } }
}
'@

$name = "EazyCompare-$From-x64-Setup.exe"
Invoke-WebRequest "https://github.com/$env:GITHUB_REPOSITORY/releases/download/eazy-v$From/$name" -OutFile $name
$setup = Start-Process ".\$name" -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/CURRENTUSER' -PassThru -Wait
if ($setup.ExitCode -ne 0) { throw "$From was not installed: $($setup.ExitCode)" }
$settings = 'HKCU:\Software\EazyCompare\Settings'
New-Item $settings -Force | Out-Null
Set-ItemProperty $settings UpdateBeta $Beta -Type DWord
Set-ItemProperty $settings UpdateDaily 0 -Type DWord
New-Item 'HKCU:\Software\EazyCompare\UpdateTest' -Force | Set-ItemProperty -Name Kept -Value 1

$process = Start-Process $program -PassThru
for ($i = 0; $i -lt 60 -and $process.MainWindowHandle -eq 0; $i++) { Start-Sleep 1; $process.Refresh() }
Start-Sleep 5
$process.Refresh()
$window = $process.MainWindowHandle
if ($window -eq 0) { throw "$From has no window" }
[void][Line]::PostMessage($window, 0x111, 39176, 0) # Help > Check for Updates
$end = (Get-Date).AddMinutes(15)
$last = ''
$restarted = $false
while (-not $restarted) {
	if ((Get-Date) -gt $end) { throw "No update within 15 minutes. The last line was: $last" }
	Start-Sleep 1
	$line = [Line]::Read($window)
	if ($line -and $line -ne $last) { "$(Get-Date -Format T)  $line"; $last = $line }
	switch -Wildcard ($line) {
		'Download: *' {
			if ($line -notlike "*$To*") { throw "Another version is offered: $line" }
			[Line]::Click($window, 'Download')
		}
		'Restart: *' {
			if ($line -notlike "*$To*") { throw "Another version was downloaded: $line" }
			[Line]::Click($window, 'Restart')
			$restarted = $true
		}
		# GitHub answers only 60 questions an hour for one address, and its build computers share theirs
		'Try Again: *' { Start-Sleep 60; [Line]::Click($window, 'Try Again') }
	}
}
if (-not $process.WaitForExit(60000)) { throw "$From did not close for the update" }
$end = (Get-Date).AddMinutes(3)
do {
	if ((Get-Date) -gt $end) { throw "The installed version is '$((Get-Item $program -ErrorAction Ignore).VersionInfo.ProductVersion)', not $To, or it did not open again" }
	Start-Sleep 2
	$new = Get-Process EazyCompare -ErrorAction Ignore | Select-Object -First 1
} until ($new -and (Get-Item $program).VersionInfo.ProductVersion.Trim() -eq $To)
Start-Sleep 5
if ($new.HasExited) { throw "$To closed itself after the update" }
if ((Get-ItemProperty 'HKCU:\Software\EazyCompare\UpdateTest').Kept -ne 1 -or (Get-ItemProperty $settings).UpdateBeta -ne $Beta) { throw 'The settings of the user are gone' }
$new | Stop-Process -Force
"$From was updated to $To, opened again and kept its settings"

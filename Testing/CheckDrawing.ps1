# Finds wrong drawing: old pixels that stay behind after scrolling, resizing or opening a bar.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Use after a build: pwsh Testing/CheckDrawing.ps1 [-Page home|text|search|panels|three|folder|table|picture] [-Theme light|dark]
# It opens Eazy Compare with its own settings, moves things, and compares the pixels in the window with a fresh drawing.
# The enlarged pictures of all pages are for you: look at colours, borders and cut text yourself, a comparison cannot see them.
# The picture page is not in the normal run, because its lower line shows where the mouse is and changes by itself.
# Do not type while it runs, a window of the test can get the keys.
param([string[]]$Page = @('home', 'text', 'search', 'panels', 'three', 'folder', 'table'), [string[]]$Theme = @('light', 'dark'),
	[string]$Exe = "$PSScriptRoot\..\Build\x64\Release\EazyCompare.exe")
$ErrorActionPreference = 'Stop'
if ($PSVersionTable.PSVersion.Major -lt 7) { throw 'Start this with PowerShell 7 (pwsh)' }
# pwsh -File gives a list as one text
$Page = $Page -split ','; $Theme = $Theme -split ','
foreach ($name in $Page) { if ($name -notin 'home', 'text', 'search', 'panels', 'three', 'folder', 'table', 'picture') { throw "There is no page $name" } }
foreach ($name in $Theme) { if ($name -notin 'light', 'dark') { throw "There is no theme $name" } }
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class Win {
	[StructLayout(LayoutKind.Sequential)] public struct Rect { public int L, T, R, B; }
	[DllImport("user32")] public static extern bool SetProcessDpiAwarenessContext(IntPtr v);
	[DllImport("user32")] public static extern bool GetClientRect(IntPtr h, out Rect r);
	[DllImport("user32")] public static extern IntPtr GetDC(IntPtr h);
	[DllImport("user32")] public static extern int ReleaseDC(IntPtr h, IntPtr dc);
	[DllImport("gdi32")] public static extern bool BitBlt(IntPtr d, int x, int y, int w, int h, IntPtr s, int sx, int sy, uint op);
	[DllImport("user32")] public static extern bool RedrawWindow(IntPtr h, IntPtr r, IntPtr g, uint f);
	[DllImport("user32")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int t, uint f);
	[DllImport("user32")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
	[DllImport("user32")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
	[DllImport("user32")] public static extern IntPtr SendMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
	// Number of different pixels and where they are. A thin difference is the blinking cursor, and a few pixels are only corners.
	public static string Compare(int[] a, int[] b, int w) {
		if (a.Length != b.Length) return "the size changed";
		int n = 0, l = int.MaxValue, t = int.MaxValue, r = 0, m = 0;
		for (int i = 0; i < a.Length; i++) if (((a[i] ^ b[i]) & 0xffffff) != 0) { n++; l = Math.Min(l, i % w); r = Math.Max(r, i % w); t = Math.Min(t, i / w); m = Math.Max(m, i / w); }
		return n < 10 || r - l < 3 ? "" : n + " old pixels between " + l + "," + t + " and " + r + "," + m;
	}
}
'@
[void][Win]::SetProcessDpiAwarenessContext([IntPtr]-4)
$Exe = (Resolve-Path $Exe).Path
$dir = Join-Path ([IO.Path]::GetTempPath()) 'EazyCompareDrawing'
Remove-Item $dir -Recurse -Force -ErrorAction Ignore
New-Item -ItemType Directory "$dir\Left", "$dir\Right" | Out-Null
foreach ($side in 'Left', 'Right') {
	$word = if ($side -eq 'Left') { 'old' } else { 'new' }
	0..199 | ForEach-Object { "line $_ $(if ($_ % 9 -eq 4) { $word } else { 'same' }) $('text ' * ($_ % 30))" } | Set-Content "$dir\$side\a.txt"
	0..199 | ForEach-Object { "$_,$(if ($_ % 9 -eq 4) { $word } else { 'same' }),$($_ * 3)" } | Set-Content "$dir\$side\b.csv"
	1..40 | ForEach-Object { Set-Content "$dir\$side\file$_.txt" "$(if ($_ % 5) { 'same' } else { $word })" }
}

function Get-Picture([IntPtr]$window) {
	# Only the inside of our own window, and without asking it to draw again. PrintWindow would hide the errors.
	$rect = [Win+Rect]::new()
	[void][Win]::GetClientRect($window, [ref]$rect)
	$bitmap = [Drawing.Bitmap]::new($rect.R, $rect.B)
	$graphics = [Drawing.Graphics]::FromImage($bitmap)
	$to = $graphics.GetHdc(); $from = [Win]::GetDC($window)
	[void][Win]::BitBlt($to, 0, 0, $rect.R, $rect.B, $from, 0, 0, 0xCC0020)
	[void][Win]::ReleaseDC($window, $from); $graphics.ReleaseHdc($to); $graphics.Dispose()
	$bitmap
}
function Get-Pixels($bitmap) {
	$data = $bitmap.LockBits([Drawing.Rectangle]::new(0, 0, $bitmap.Width, $bitmap.Height), 'ReadOnly', 'Format32bppRgb')
	$pixels = [int[]]::new($bitmap.Width * $bitmap.Height)
	[Runtime.InteropServices.Marshal]::Copy($data.Scan0, $pixels, 0, $pixels.Length)
	$bitmap.UnlockBits($data)
	, $pixels
}
function Save-Enlarged($bitmap, [string]$name) {
	$large = [Drawing.Bitmap]::new($bitmap.Width * 2, $bitmap.Height * 2)
	$graphics = [Drawing.Graphics]::FromImage($large)
	$graphics.InterpolationMode = 'NearestNeighbor'; $graphics.PixelOffsetMode = 'Half'
	$graphics.DrawImage($bitmap, 0, 0, $large.Width, $large.Height)
	$graphics.Dispose(); $large.Save("$dir\$name.png"); $large.Dispose()
}

$script:problems = 0
foreach ($look in $Theme) {
	foreach ($name in $Page) {
		$command = @{ search = 38979; panels = 39166 }[$name] # ID_EAZY_REPLACE, ID_EAZY_DIFF_LIST
		$files = @(switch ($name) {
			'home' { }
			'three' { "$dir\Left\a.txt", "$dir\Right\a.txt", "$dir\Left\a.txt" }
			'folder' { "$dir\Left", "$dir\Right" }
			'table' { '/t', 'Table', "$dir\Left\b.csv", "$dir\Right\b.csv" }
			'picture' { "$PSScriptRoot\..\Docs\Images\home.png", "$PSScriptRoot\..\Docs\Images\search.png" }
			default { "$dir\Left\a.txt", "$dir\Right\a.txt" }
		})
		$ini = "$dir\$look-$name.ini"
		Set-Content $ini '[EazyCompare]' -Encoding ascii
		$arguments = @('/inifile', "`"$ini`"") + @($files | ForEach-Object { if ($_ -match '^/|^\w+$') { $_ } else { "`"$_`"" } })
		# The first start only saves the dark theme: controls can look different when the program starts with it
		$starts = if ($look -eq 'dark') { 2 } else { 1 }
		for ($start = 1; $start -le $starts; $start++) {
			$process = Start-Process $Exe -ArgumentList $arguments -PassThru
			for ($i = 0; $i -lt 75 -and $process.MainWindowHandle -eq 0; $i++) { Start-Sleep -Milliseconds 200; $process.Refresh() }
			$window = $process.MainWindowHandle
			if ($window -eq 0) { throw "Eazy Compare did not start for $name" }
			Start-Sleep 2
			if ($start -lt $starts) {
				[void][Win]::PostMessage($window, 0x111, [IntPtr]39162, [IntPtr]0) # ID_EAZY_THEME_DARK
				Start-Sleep 1
				[void]$process.CloseMainWindow()
				if (-not $process.WaitForExit(8000)) { $process.Kill(); throw "Eazy Compare did not close for $name" }
			}
		}
		try {
			if ($command) { [void][Win]::PostMessage($window, 0x111, [IntPtr]$command, [IntPtr]0) }
			$steps = [ordered]@{
				start  = { }
				wide   = { foreach ($w in 900, 1100, 1300, 1420) { [void][Win]::SetWindowPos($window, 0, 60, 60, $w, 660, 0x14); Start-Sleep -Milliseconds 40 } }
				narrow = { foreach ($w in 1300, 1100, 900, 700) { [void][Win]::SetWindowPos($window, 0, 60, 60, $w, 560, 0x14); Start-Sleep -Milliseconds 40 } }
				scroll = { foreach ($d in -120, -50, -120, 40, 30) { Send-Wheel $d } }
				back   = { foreach ($d in 25, 60, 200) { Send-Wheel $d } }
				high   = { foreach ($h in 480, 640, 760) { [void][Win]::SetWindowPos($window, 0, 60, 60, 1200, $h, 0x14); Start-Sleep -Milliseconds 40 } }
			}
			function Send-Wheel([int]$delta) {
				$target = $window
				foreach ($id in 0xE900) { $client = [Win]::GetDlgItem($window, $id); $active = [Win]::SendMessage($client, 0x229, [IntPtr]0, [IntPtr]0); if ($active -ne 0) { $target = $active; $pane = [Win]::GetDlgItem($active, $id); if ($pane -ne 0) { $target = $pane } } }
				[void][Win]::PostMessage($target, 0x20A, [IntPtr]([long]$delta -shl 16), [IntPtr]0)
				Start-Sleep -Milliseconds 40
			}
			foreach ($step in $steps.Keys) {
				& $steps[$step]
				Start-Sleep 1
				$before = Get-Picture $window
				[void][Win]::RedrawWindow($window, 0, 0, 0x185) # invalidate, erase, all children, now
				Start-Sleep -Milliseconds 400
				$after = Get-Picture $window
				$result = [Win]::Compare((Get-Pixels $before), (Get-Pixels $after), $before.Width)
				if ($result) {
					$script:problems++
					"$look $name $step`: $result"
					Save-Enlarged $before "$look-$name-$step-WRONG"
					Save-Enlarged $after "$look-$name-$step-right"
				} elseif ($step -eq 'wide') { Save-Enlarged $before "$look-$name" }
				$before.Dispose(); $after.Dispose()
			}
		} finally { if (-not $process.HasExited) { $process.Kill() } }
	}
}
"Pictures to look at: $dir"
if ($script:problems) { "$($script:problems) problems found"; exit 1 }
'No old pixels found'

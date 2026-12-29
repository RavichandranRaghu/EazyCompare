# Uses the program as a person does: clicks a path, types another one, and compares folders. Then it checks what is shown.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Use after a build: pwsh Testing/CheckUse.ps1. It takes about half a minute.
# It opens Eazy Compare with its own settings. Do not type while it runs, a window of the test can get the keys.
param([string]$Exe = "$PSScriptRoot\..\Build\x64\Release\EazyCompare.exe")
$ErrorActionPreference = 'Stop'
if ($PSVersionTable.PSVersion.Major -lt 7) { throw 'Start this with PowerShell 7 (pwsh)' }
Add-Type -TypeDefinition @'
using System; using System.Collections.Generic; using System.Runtime.InteropServices; using System.Text;
public static class Ui {
	delegate bool Each(IntPtr h, IntPtr l);
	[DllImport("user32")] static extern bool EnumChildWindows(IntPtr h, Each e, IntPtr l);
	[DllImport("user32")] static extern bool EnumWindows(Each e, IntPtr l);
	[DllImport("user32")] static extern int GetWindowThreadProcessId(IntPtr h, out int p);
	[DllImport("user32")] static extern bool IsWindowVisible(IntPtr h);
	[DllImport("user32")] static extern int GetDlgCtrlID(IntPtr h);
	[DllImport("user32")] static extern int GetWindowLong(IntPtr h, int i);
	[DllImport("user32", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
	[DllImport("user32", CharSet = CharSet.Unicode)] static extern IntPtr SendMessageTimeout(IntPtr h, uint m, IntPtr w, StringBuilder l, uint f, uint t, out IntPtr r);
	[DllImport("user32", CharSet = CharSet.Unicode, EntryPoint = "SendMessageTimeoutW")] static extern IntPtr SendText(IntPtr h, uint m, IntPtr w, string l, uint f, uint t, out IntPtr r);
	[DllImport("user32")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
	[DllImport("user32")] public static extern IntPtr GetForegroundWindow();
	public static string Class(IntPtr h) { var s = new StringBuilder(99); GetClassName(h, s, 99); return s.ToString(); }
	public static string Text(IntPtr h) { var s = new StringBuilder(4000); IntPtr r; SendMessageTimeout(h, 13, (IntPtr)4000, s, 2, 3000, out r); return s.ToString(); }
	public static void Type(IntPtr h, string text) { IntPtr r; SendText(h, 12, IntPtr.Zero, text, 2, 3000, out r); }
	public static bool ReadOnly(IntPtr h) { return (GetWindowLong(h, -16) & 0x800) != 0; }
	// A visible control below a window. The ID 0 means any.
	public static IntPtr Find(IntPtr w, string name, int id) { IntPtr found = IntPtr.Zero; EnumChildWindows(w, (h, l) => { if (IsWindowVisible(h) && Class(h) == name && (id == 0 || GetDlgCtrlID(h) == id)) { found = h; return false; } return true; }, IntPtr.Zero); return found; }
	public static IntPtr Dialog(int process) { IntPtr found = IntPtr.Zero; EnumWindows((h, l) => { int p; GetWindowThreadProcessId(h, out p); if (p == process && IsWindowVisible(h) && Class(h) == "#32770") { found = h; return false; } return true; }, IntPtr.Zero); return found; }
	public static string AllText(IntPtr w) { var s = new StringBuilder(); if (w == IntPtr.Zero) return ""; EnumChildWindows(w, (h, l) => { s.Append(Text(h)).Append('\n'); return true; }, IntPtr.Zero); return s.ToString(); }
	// Texts of a list in another process
	[StructLayout(LayoutKind.Sequential)] struct Item { public uint mask; public int item, sub; public uint state, stateMask; public IntPtr text; public int max, image; public IntPtr param; public int indent, group; public uint columns; public IntPtr p1, p2; public int g; }
	[DllImport("kernel32")] static extern IntPtr OpenProcess(uint a, bool i, int p);
	[DllImport("kernel32")] static extern bool CloseHandle(IntPtr h);
	[DllImport("kernel32")] static extern IntPtr VirtualAllocEx(IntPtr p, IntPtr a, IntPtr n, uint t, uint f);
	[DllImport("kernel32")] static extern bool VirtualFreeEx(IntPtr p, IntPtr a, IntPtr n, uint t);
	[DllImport("kernel32")] static extern bool WriteProcessMemory(IntPtr p, IntPtr a, ref Item b, IntPtr n, out IntPtr r);
	[DllImport("kernel32")] static extern bool ReadProcessMemory(IntPtr p, IntPtr a, byte[] b, IntPtr n, out IntPtr r);
	[DllImport("user32", EntryPoint = "SendMessageW")] public static extern IntPtr Send(IntPtr h, uint m, IntPtr w, IntPtr l);
	public static List<string> Rows(IntPtr list, int process, int columns) {
		var rows = new List<string>(); IntPtr p = OpenProcess(0x38, false, process), n;
		IntPtr memory = VirtualAllocEx(p, IntPtr.Zero, (IntPtr)4096, 0x3000, 4);
		for (int i = 0, count = (int)Send(list, 0x1004, IntPtr.Zero, IntPtr.Zero); i < count; i++) {
			var row = new List<string>();
			for (int c = 0; c < columns; c++) {
				var item = new Item { mask = 1, item = i, sub = c, text = memory + 256, max = 500 }; var bytes = new byte[1000];
				WriteProcessMemory(p, memory, ref item, (IntPtr)Marshal.SizeOf(typeof(Item)), out n);
				Send(list, 0x1073, (IntPtr)i, memory);
				ReadProcessMemory(p, memory + 256, bytes, (IntPtr)1000, out n);
				row.Add(Encoding.Unicode.GetString(bytes).Split('\0')[0].Trim());
			}
			rows.Add(string.Join("|", row));
		}
		VirtualFreeEx(p, memory, IntPtr.Zero, 0x8000); CloseHandle(p); return rows;
	}
}
'@
$Exe = (Resolve-Path $Exe).Path
$dir = Join-Path ([IO.Path]::GetTempPath()) 'EazyCompareUse'
Remove-Item $dir -Recurse -Force -ErrorAction Ignore
New-Item -ItemType Directory "$dir\L\Both", "$dir\R\Both", "$dir\R\OnlyRight\Deep", "$dir\L\OnlyLeft" -Force | Out-Null
'one', 'two' | Set-Content "$dir\L\a.txt"; 'one', '2' | Set-Content "$dir\R\a.txt"; 'three' | Set-Content "$dir\R\b & c.txt"; 'x' | Set-Content "$dir\R\OnlyRight\inside.txt"
$script:wrong = 0; $script:front = [Ui]::GetForegroundWindow()
function Check([string]$what, [bool]$ok, [string]$found = '') {
	if ($ok) { "ok     $what" } else { $script:wrong++; "WRONG  $what $found$(if ($script:front -ne [Ui]::GetForegroundWindow()) { ' (another window came to the front)' })" }
}
# Wait until something is true, at most ten seconds
function Wait-For([scriptblock]$condition) { for ($i = 0; $i -lt 100; $i++) { if (& $condition) { return $true }; Start-Sleep -Milliseconds 100 }; $false }
function Start-Program([string[]]$files, [string]$settings = '') {
	$script:ini = "$dir\$([guid]::NewGuid()).ini"
	Set-Content $ini "[EazyCompare]`r`n$settings" -Encoding ascii
	$script:process = Start-Process $Exe -ArgumentList (@('/inifile') + (@($ini) + $files | ForEach-Object { "`"$_`"" })) -PassThru
	# The first window can be a temporary one. The comparison is ready when a path or the list is there.
	if (-not (Wait-For { $process.Refresh(); $script:window = $process.MainWindowHandle
			$window -ne 0 -and [Ui]::Class($window) -like 'EazyCompare*' -and ((Get-Box 0) -ne 0 -or [Ui]::Find($window, 'SysListView32', 0) -ne 0) })) { throw 'Eazy Compare did not open the comparison' }
	Start-Sleep 1
}
function Get-Box([int]$side) { [Ui]::Find($window, 'Edit', 1133 + $side) } # IDC_STATIC_TITLE_PANE0
function Send-Key([IntPtr]$to, [int]$key) { [void][Ui]::PostMessage($to, 0x100, $key, 1) }
function Open-Box([int]$side) {
	$box = Get-Box $side
	[void][Ui]::PostMessage($box, 0x201, 1, 0x80010); [void][Ui]::PostMessage($box, 0x202, 0, 0x80010)
	[void](Wait-For { -not [Ui]::ReadOnly($box) })
	$box
}
# When another window comes to the front, the program ends the editing of a path. Then the step is done again.
function Set-Side([int]$side, [string]$text) {
	for ($i = 0; $i -lt 5; $i++) {
		$script:front = [Ui]::GetForegroundWindow()
		$box = Open-Box $side; [Ui]::Type($box, $text); Send-Key $box 13
		Start-Sleep -Milliseconds 300
		if ($script:front -eq [Ui]::GetForegroundWindow() -or [Ui]::Dialog($process.Id) -ne 0) { return }
	}
}
function Test-Shown([int]$side, [string]$end) { Wait-For { $box = Get-Box $side; $box -ne 0 -and [Ui]::ReadOnly($box) -and [Ui]::Text($box).EndsWith($end) } }
function Close-Dialog { $dialog = [Ui]::Dialog($process.Id); if ($dialog -ne 0) { [void][Ui]::PostMessage($dialog, 0x111, 1, 0); [void](Wait-For { [Ui]::Dialog($process.Id) -eq 0 }) } }

try {
	Start-Program "$dir\L\a.txt", "$dir\R\a.txt"
	foreach ($side in 0, 1) {
		$box = Open-Box $side
		Check "One click on the path of side $side starts editing" (-not [Ui]::ReadOnly($box))
		Check "The full path of side $side is shown for editing" ([Ui]::Text($box) -eq "$dir\$('LR'[$side])\a.txt") ([Ui]::Text($box))
		Send-Key $box 27
		Check "Esc goes back on side $side" (Test-Shown $side 'a.txt')
	}
	Set-Side 1 "`"$dir\R\b & c.txt`""
	Check 'A path in quotes opens' (Test-Shown 1 'b & c.txt') ([Ui]::Text((Get-Box 1)))
	Set-Side 1 "  $dir\R\a.txt  "
	Check 'A path with spaces around it opens' (Test-Shown 1 '\R\a.txt')
	Set-Side 1 'b & c.txt'
	Check 'A name in the same folder opens' (Test-Shown 1 'b & c.txt')
	Set-Side 1 "$dir\R\missing.txt"
	Start-Sleep -Milliseconds 500
	Check 'A wrong path stays and can be corrected' (-not [Ui]::ReadOnly((Get-Box 1)) -and [Ui]::Text((Get-Box 1)).EndsWith('missing.txt'))
	Send-Key (Get-Box 1) 27
	Check 'The comparison is still open after a wrong path' (Test-Shown 1 'b & c.txt')
	$locked = [IO.File]::Open("$dir\R\a.txt", 'Open', 'Read', 'None')
	Set-Side 1 "$dir\R\a.txt"
	Check 'A locked file gives a message' (Wait-For { [Ui]::Dialog($process.Id) -ne 0 })
	Close-Dialog; $locked.Dispose()
	Check 'The comparison is still open after a locked file' (Test-Shown 1 'b & c.txt')
	Set-Side 1 "$dir\L\a.txt"
	Check 'The left file can be opened on the right side too' (Wait-For { [Ui]::AllText([Ui]::Dialog($process.Id)) -match 'Same file' })
	Close-Dialog
	Check 'Both sides show the same file' ((Test-Shown 0 '\L\a.txt') -and (Test-Shown 1 '\L\a.txt'))
	$process.Kill()

	Start-Program "$dir\L\a.txt", "$dir\L\a.txt"
	Check 'A file is compared with itself from the command line' (Wait-For { [Ui]::AllText([Ui]::Dialog($process.Id)) -match 'Same file' })
	Close-Dialog
	Check 'It is open on both sides' ((Test-Shown 0 '\L\a.txt') -and (Test-Shown 1 '\L\a.txt'))
	$process.Kill()

	# Clean-up commands also change lines that are not shown. They must not double the text.
	$lines = 'same  ', 'more  ', 'other  '
	Set-Content "$dir\L\hidden.txt" $lines; Set-Content "$dir\R\hidden.txt" ($lines[0..1] + 'different  ')
	Start-Program "$dir\L\hidden.txt", "$dir\R\hidden.txt" "Settings/DiffContextV2=0"
	foreach ($command in 38969, 0xE103) { [void][Ui]::PostMessage($window, 0x111, $command, 0); Start-Sleep -Milliseconds 700 } # ID_EAZY_TRIM_SPACES, ID_FILE_SAVE
	$found = (Get-Content "$dir\L\hidden.txt") -join '|'
	Check 'Trim Spaces with hidden lines' ($found -eq 'same|more|other') $found
	$process.Kill()

	# Left name, size, date, result, right name, size, date
	$old = "DirView/ColumnOrders=0 -1 |{0}"
	$expected = 'Both\|.*\|Both\|', '^\|\|\|[^|]+\|OnlyRight\|', '^OnlyLeft\|.*\|\|\|$', '^a\.txt\|.*\|a\.txt\|', '^\|\|\|[^|]+\|b & c\.txt\|'
	foreach ($case in @{ Name = 'new settings'; Settings = '' }, @{ Name = 'settings of an older version'; Settings = $old -f ' Name Lsize Lmtime StatusAbbr Rsize Rmtime' }) {
		Start-Program "$dir\L", "$dir\R" $case.Settings
		$list = [Ui]::Find($window, 'SysListView32', 0)
		[void](Wait-For { [int][Ui]::Send($list, 0x1004, 0, 0) -ge 5 })
		Start-Sleep -Milliseconds 700
		$rows = [Ui]::Rows($list, $process.Id, 7)
		foreach ($pattern in $expected) { Check "Folders with $($case.Name): $pattern" (@($rows -match $pattern).Count -eq 1) ($rows -join ' / ') }
		$process.Kill()
	}
	Start-Program "$dir\L", "$dir\R" ($old -f ' Name StatusAbbr')
	$list = [Ui]::Find($window, 'SysListView32', 0)
	[void](Wait-For { [int][Ui]::Send($list, 0x1004, 0, 0) -ge 5 })
	$rows = [Ui]::Rows($list, $process.Id, 2)
	Check 'Columns that the user chose stay' (@($rows -match '^OnlyRight\|.').Count -eq 1) ($rows -join ' / ')
} finally { if ($process -and -not $process.HasExited) { $process.Kill() } }
if ($script:wrong) { "$($script:wrong) problems found"; exit 1 }
'Everything works'

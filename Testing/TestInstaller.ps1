# Installs the finished installer, installs it again as an update does, and removes it. For the current user, then for all users.
# With -UpdateFrom, it first updates the program of that older installer.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# It changes the installed programs of this computer. It is made for the build computers of GitHub and needs an administrator.
param([Parameter(Mandatory)][string]$Setup, [string]$UpdateFrom)

$ErrorActionPreference = 'Stop'
$id = '{7B0C2B0E-5D0B-4C52-9E0A-3C6B7F2E51A4}_is1'
$uninstall = 'Software\Microsoft\Windows\CurrentVersion\Uninstall'

function Start-AndWait([string]$path, [string[]]$options) {
	$process = Start-Process $path -ArgumentList $options -PassThru
	if (-not $process.WaitForExit(180000)) { throw "Still running after 3 minutes: $path $options" }
	if ($process.ExitCode -ne 0) { throw "Exit code $($process.ExitCode): $path $options" }
}

if ((Test-Path "HKCU:\$uninstall\$id") -or (Test-Path "HKLM:\$uninstall\$id")) { throw 'Eazy Compare is already installed here. This test would remove it.' }
if ($UpdateFrom) {
	$folder = "$env:LOCALAPPDATA\Programs\Eazy Compare"
	Start-AndWait $UpdateFrom '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/CURRENTUSER'
	$before = (Get-Item "$folder\EazyCompare.exe").VersionInfo.ProductVersion.Trim()
	# Settings that the older program wrote must mean the same for the new one
	New-Item 'HKCU:\Software\EazyCompare\Settings' -Force | Out-Null
	Set-ItemProperty 'HKCU:\Software\EazyCompare\Settings' UpdateDaily 0 -Type DWord
	Set-ItemProperty 'HKCU:\Software\EazyCompare\Settings' UpdatePending ((Get-Item $Setup).VersionInfo.ProductVersion.Trim())
	Start-AndWait $Setup '/SILENT', '/SUPPRESSMSGBOXES', '/NORESTART', "/EAZYRESTART=`"$folder\EazyCompare.exe`""
	Start-Sleep 10
	$after = (Get-Item "$folder\EazyCompare.exe").VersionInfo.ProductVersion.Trim()
	if ($after -ne (Get-Item $Setup).VersionInfo.ProductVersion.Trim()) { throw "$before was not updated, the version is $after" }
	$program = @(Get-Process EazyCompare -ErrorAction Ignore)
	if ($program.Count -ne 1) { throw "The update from $before did not open the program again" }
	$program | Stop-Process -Force
	$values = Get-ItemProperty 'HKCU:\Software\EazyCompare\Settings'
	if ($values.UpdateDaily -ne 0) { throw 'A setting of the older version is gone' }
	if ($values.UpdatePending) { throw 'The new version did not notice that it was updated' }
	if (@(Get-Item "$folder\EazyCompareMenu*.dll").Count -ne 1) { throw 'The menu file of the older version is still there' }
	Start-Sleep 2
	Start-AndWait "$folder\unins000.exe" '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'
	Start-Sleep 5
	if (Test-Path "$folder\EazyCompare.exe") { throw "Not removed from $folder" }
	Remove-Item 'HKCU:\Software\EazyCompare\Settings' -Recurse
	"$before was updated to $after"
}
foreach ($mode in @{ Option = '/CURRENTUSER'; Root = 'HKCU:'; Folder = "$env:LOCALAPPDATA\Programs\Eazy Compare" }, @{ Option = '/ALLUSERS'; Root = 'HKLM:'; Folder = "$env:ProgramFiles\Eazy Compare" }) {
	$folder = $mode.Folder
	Start-AndWait $Setup '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', $mode.Option
	if (-not (Test-Path "$folder\EazyCompare.exe")) { throw "Not installed in $folder" }
	# A program file that is not the right one must be replaced
	Set-Content "$folder\README.md" 'old'
	Remove-Item "$folder\EazyCompareMenu-*.dll", "$folder\EazyCompare.exe"
	# The menu of an older version, which had another name
	Set-Content "$folder\EazyCompareMenu.dll" 'old'
	# A setting of the user must stay
	New-Item 'HKCU:\Software\EazyCompare\InstallerTest' -Force | Set-ItemProperty -Name Kept -Value 1
	# The program starts an update with these options, without saying for whom it was installed
	Start-AndWait $Setup '/SILENT', '/SUPPRESSMSGBOXES', '/NORESTART', "/EAZYRESTART=`"$folder\EazyCompare.exe`""
	Start-Sleep 10
	$programs = @(Get-CimInstance Win32_Process -Filter "Name='EazyCompare.exe'")
	if ($programs.Count -ne 1 -or $programs[0].ExecutablePath -ne "$folder\EazyCompare.exe") { throw "The update did not open the program again: $($programs.ExecutablePath)" }
	Stop-Process -Id $programs[0].ProcessId -Force
	if ((Get-Content "$folder\README.md" -Raw).Trim() -eq 'old' -or (Test-Path "$folder\EazyCompareMenu.dll")) { throw 'The update did not replace the files' }
	# File Explorer must be able to load the menu with the ID that is registered
	$menuId = (Get-Item -LiteralPath "$($mode.Root)\Software\Classes\*\ShellEx\ContextMenuHandlers\EazyCompare").GetValue('')
	$menu = (Get-ItemProperty "$($mode.Root)\Software\Classes\CLSID\$menuId\InprocServer32").'(default)'
	if (-not (Test-Path $menu) -or @(Get-Item "$folder\EazyCompareMenu*.dll").Count -ne 1) { throw "Wrong menu file: $menu" }
	[void][Activator]::CreateInstance([Type]::GetTypeFromCLSID($menuId, $true))
	if ((Get-ItemProperty 'HKCU:\Software\EazyCompare\InstallerTest' -ErrorAction Ignore).Kept -ne 1) { throw 'The settings of the user are gone' }
	Remove-Item 'HKCU:\Software\EazyCompare\InstallerTest'
	# A newer version is installed: an older installer without windows must not replace it
	Set-ItemProperty "$($mode.Root)\$uninstall\$id" DisplayVersion 99.0.0
	$older = Start-Process $Setup -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', $mode.Option -PassThru
	if (-not $older.WaitForExit(60000) -or $older.ExitCode -eq 0) { throw 'An older installer replaced a newer version' }
	$entries = @('HKCU:', 'HKLM:' | Where-Object { Test-Path "$_\$uninstall\$id" })
	if ($entries.Count -ne 1 -or $entries[0] -ne $mode.Root) { throw "Wrong entries in the list of programs: $entries" }
	Start-Sleep 2
	Start-AndWait "$folder\unins000.exe" '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'
	Start-Sleep 5
	if (Test-Path "$folder\EazyCompare.exe") { throw "Not removed from $folder" }
	if (Test-Path "$($mode.Root)\$uninstall\$id") { throw 'It is still in the list of programs' }
	"$($mode.Option): installed, updated, opened again and removed"
}

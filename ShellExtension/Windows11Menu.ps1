# Adds Eazy Compare to the first right-click menu of Windows 11 on this computer, or removes it.
# Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Windows shows a program in this menu only if it has a package that is signed by somebody the computer trusts.
# This script is for one computer: it makes a certificate, signs the package, deletes the private key, and then asks
# for administrator rights to trust the certificate. Without the private key nobody can sign anything else with it.
#
# Use: powershell -ExecutionPolicy Bypass -File Windows11Menu.ps1 [-Program <folder of EazyCompare.exe>] [-Remove]
param([string]$Program = "$env:LOCALAPPDATA\Programs\Eazy Compare", [switch]$Remove)

$ErrorActionPreference = 'Stop'
$subject = 'CN=Eazy Compare menu on this computer'
# Windows PowerShell knows these commands without extra modules
if ($PSVersionTable.PSEdition -eq 'Core') { Import-Module Appx -UseWindowsPowerShell -WarningAction SilentlyContinue }

function Invoke-AsAdministrator([string]$command) {
	$encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes("`$ErrorActionPreference = 'Stop'; $command"))
	$process = Start-Process powershell.exe -Verb RunAs -WindowStyle Hidden -Wait -PassThru -ArgumentList '-NoProfile', '-EncodedCommand', $encoded
	if ($process.ExitCode -ne 0) { throw 'The change of the trusted certificates did not work.' }
}

Get-AppxPackage -Name EazyCompare | Remove-AppxPackage
$trusted = @(Get-ChildItem Cert:\LocalMachine\TrustedPeople | Where-Object Subject -eq $subject)
$removeOld = ($trusted | ForEach-Object { "Remove-Item 'Cert:\LocalMachine\TrustedPeople\$($_.Thumbprint)'; " }) -join ''
if ($Remove) {
	if ($removeOld) { Invoke-AsAdministrator $removeOld }
	'Eazy Compare was removed from the first right-click menu.'
	return
}

$menu = "$Program\EazyCompareContextMenu.dll"
foreach ($file in "$Program\EazyCompare.exe", $menu) { if (-not (Test-Path $file)) { throw "Not found: $file" } }
$tools = Get-Item "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\makeappx.exe" | Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1 -ExpandProperty DirectoryName
if (-not $tools) { throw 'Install the Windows 10 or 11 SDK first.' }

$work = Join-Path $env:TEMP "EazyCompareMenu-$PID"
New-Item -ItemType Directory "$work\package\LogoImages" | Out-Null
try {
	$version = [version](Get-Item "$Program\EazyCompare.exe").VersionInfo.ProductVersion.Trim()
	(Get-Content "$PSScriptRoot\EazyComparePkg\AppxManifest.xml.in" -Raw).Replace('${Publisher}', $subject).Replace('${Version}', $version.ToString(3)) | Set-Content "$work\package\AppxManifest.xml" -Encoding UTF8
	Copy-Item "$PSScriptRoot\..\Src\res\LogoImages\EazyCompareLogo.png" "$work\package\LogoImages"
	& "$tools\makeappx.exe" pack /o /nv /d "$work\package" /p "$work\menu.msix" | Out-Null
	if ($LASTEXITCODE -ne 0) { throw 'The package could not be made.' }

	$certificate = New-SelfSignedCertificate -Type Custom -Subject $subject -KeyUsage DigitalSignature -KeyExportPolicy NonExportable -CertStoreLocation Cert:\CurrentUser\My -NotAfter (Get-Date).AddYears(5) -TextExtension '2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}'
	try {
		& "$tools\signtool.exe" sign /q /fd SHA256 /sha1 $certificate.Thumbprint "$work\menu.msix"
		if ($LASTEXITCODE -ne 0) { throw 'The package could not be signed.' }
		Export-Certificate -Cert $certificate -FilePath "$work\menu.cer" | Out-Null
	}
	finally { Remove-Item "Cert:\CurrentUser\My\$($certificate.Thumbprint)" -DeleteKey }

	Invoke-AsAdministrator "$removeOld Import-Certificate -FilePath '$($work.Replace("'", "''"))\menu.cer' -CertStoreLocation Cert:\LocalMachine\TrustedPeople"
	Add-AppxPackage -Path "$work\menu.msix" -ExternalLocation $Program
}
finally { Remove-Item $work -Recurse -Force }
'Eazy Compare was added to the first right-click menu. If it is not there yet, sign out of Windows and in again.'

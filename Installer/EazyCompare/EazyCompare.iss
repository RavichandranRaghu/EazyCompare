; Installer of Eazy Compare.
; Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
; SPDX-License-Identifier: GPL-2.0-or-later
;
; Do not start this file by hand. MakePackage.ps1 collects the files and starts it.

#ifndef AppVersion
  #error Start MakePackage.ps1
#endif

[Setup]
; This ID belongs to Eazy Compare only, so WinMerge can be installed at the same time
AppId={{7B0C2B0E-5D0B-4C52-9E0A-3C6B7F2E51A4}
AppName=Eazy Compare
AppVersion={#AppVersion}
AppVerName=Eazy Compare {#AppVersion}
AppPublisher=Eazy Compare contributors
AppPublisherURL=https://github.com/RavichandranRaghu/EazyCompare
AppSupportURL=https://github.com/RavichandranRaghu/EazyCompare/issues
AppUpdatesURL=https://github.com/RavichandranRaghu/EazyCompare/releases
AppComments=Based on WinMerge. Source code: https://github.com/RavichandranRaghu/EazyCompare
VersionInfoVersion={#AppVersion}
VersionInfoDescription=Eazy Compare Setup
DefaultDirName={autopf}\Eazy Compare
DefaultGroupName=Eazy Compare
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
LicenseFile={#PackageDir}\LICENSE.md
SetupIconFile=..\..\Src\res\Merge.ico
UninstallDisplayIcon={app}\EazyCompare.exe
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes
ChangesAssociations=yes
CloseApplications=yes
OutputDir={#OutputDir}
OutputBaseFilename=EazyCompare-{#AppVersion}-x64-Setup

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "{#PackageDir}\*"; DestDir: "{app}"; Excludes: "winmerge.ini"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{autoprograms}\Eazy Compare"; Filename: "{app}\EazyCompare.exe"
Name: "{autodesktop}\Eazy Compare"; Filename: "{app}\EazyCompare.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\EazyCompare.exe"; Description: "{cm:LaunchProgram,Eazy Compare}"; Flags: nowait postinstall skipifsilent

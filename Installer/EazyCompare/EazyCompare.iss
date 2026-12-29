; Installer of Eazy Compare.
; Part of Eazy Compare, which is based on WinMerge (https://winmerge.org/).
; SPDX-License-Identifier: GPL-2.0-or-later
;
; Do not start this file by hand. MakePackage.ps1 collects the files and starts it.

#ifndef AppVersion
  #error Start MakePackage.ps1
#endif

; Windows wants four numbers. The fourth is the number of a beta, for example 1.1.0.2 for 1.1.0-beta.2.
#define BetaAt Pos("-beta.", AppVersion)
#if BetaAt > 0
  #define FileVersion Copy(AppVersion, 1, BetaAt - 1) + "." + Copy(AppVersion, BetaAt + 6)
#else
  #define FileVersion AppVersion
#endif

; File Explorer keeps a loaded menu until the user signs out. With its own file name and ID, the menu of a new version works at once.
#define MenuFile "EazyCompareMenu-" + AppVersion + ".dll"
#define MenuPrefix "{8C36846B-208A-406E-8BCE-"
#define MenuId MenuPrefix + Uppercase(Copy(GetMD5OfString(AppVersion), 1, 12)) + "}"

[Setup]
; This ID belongs to Eazy Compare only, so WinMerge can be installed at the same time
AppId={{7B0C2B0E-5D0B-4C52-9E0A-3C6B7F2E51A4}
AppName=Eazy Compare
AppVersion={#AppVersion}
AppVerName=Eazy Compare {#AppVersion}
AppPublisher=Eazy Compare contributors
AppPublisherURL=https://github.com/storiesopen/EazyCompare
AppSupportURL=https://github.com/storiesopen/EazyCompare/issues
AppUpdatesURL=https://github.com/storiesopen/EazyCompare/releases
AppComments=Based on WinMerge. Source code: https://github.com/storiesopen/EazyCompare
VersionInfoVersion={#FileVersion}
VersionInfoDescription=Eazy Compare Setup
DefaultDirName={autopf}\Eazy Compare
DefaultGroupName=Eazy Compare
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
#if Platform == "x86"
; File Explorer of a 64-bit Windows cannot load the 32-bit menu, so this installer is for 32-bit Windows only
ArchitecturesAllowed=x86os
#elif Platform == "arm64"
ArchitecturesAllowed=arm64
ArchitecturesInstallIn64BitMode=arm64
#else
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
#endif
MinVersion=10.0
LicenseFile={#PackageDir}\LICENSE.md
SetupIconFile=..\..\Src\res\Merge.ico
UninstallDisplayIcon={app}\EazyCompare.exe
WizardStyle=modern
Compression=lzma2/max
SolidCompression=yes
ChangesAssociations=yes
CloseApplications=yes
; File Explorer keeps the menu loaded. It is not closed; see MoveMenuAway.
CloseApplicationsFilter=*.exe
OutputDir={#OutputDir}
OutputBaseFilename=EazyCompare-{#AppVersion}-{#Platform}-Setup

[Tasks]
Name: desktopicon; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked
Name: explorermenu; Description: "Add Eazy Compare to the right-click menu of files and folders"

[Files]
Source: "{#PackageDir}\*"; DestDir: "{app}"; Excludes: "EazyCompare.ini,\EazyCompareMenu.dll,\TreeSitterGrammars,\Languages"; Flags: recursesubdirs ignoreversion
Source: "{#PackageDir}\EazyCompareMenu.dll"; DestDir: "{app}"; DestName: "{#MenuFile}"; Flags: ignoreversion
; Large tables and texts. Windows keeps them compressed on the disk, which saves more than half of their space.
Source: "{#PackageDir}\TreeSitterGrammars\*"; DestDir: "{app}\TreeSitterGrammars"; Flags: recursesubdirs ignoreversion setntfscompression
Source: "{#PackageDir}\Languages\*"; DestDir: "{app}\Languages"; Flags: recursesubdirs ignoreversion setntfscompression

; Files that are not part of Eazy Compare any more, see MakePackage.ps1
[InstallDelete]
Type: files; Name: "{app}\WinIMerge\WinIMerge.exe"
Type: files; Name: "{app}\WinIMerge\cidiff.exe"
Type: files; Name: "{app}\WinWebDiff\WinWebDiff.exe"
Type: files; Name: "{app}\frhed\frhed.exe"
Type: files; Name: "{app}\Commands\tidy-html5\tidy.dll"
Type: files; Name: "{app}\TreeSitterGrammars\tree-sitter-php_only.dll"
Type: files; Name: "{app}\TreeSitterGrammars\php_only-*.scm"
Type: files; Name: "{app}\TreeSitterGrammars\tree-sitter-flow.dll"
Type: files; Name: "{app}\TreeSitterGrammars\flow-*.scm"
Type: filesandordirs; Name: "{app}\Docs\Images"

[Registry]
; The program looks for the first ID, and File Explorer uses the second one
Root: HKA; Subkey: "Software\Classes\CLSID\{{8C36846B-208A-406E-8BCE-F2C939884AB9}"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\CLSID\{{8C36846B-208A-406E-8BCE-F2C939884AB9}"; ValueType: string; ValueData: "Eazy Compare menu"; Flags: uninsdeletekey; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\CLSID\{{8C36846B-208A-406E-8BCE-F2C939884AB9}\InprocServer32"; ValueType: string; ValueData: "{app}\{#MenuFile}"; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\CLSID\{{8C36846B-208A-406E-8BCE-F2C939884AB9}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\CLSID\{{#MenuId}"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\CLSID\{{#MenuId}"; ValueType: string; ValueData: "Eazy Compare menu"; Flags: uninsdeletekey; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\CLSID\{{#MenuId}\InprocServer32"; ValueType: string; ValueData: "{app}\{#MenuFile}"; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\CLSID\{{#MenuId}\InprocServer32"; ValueType: string; ValueName: "ThreadingModel"; ValueData: "Apartment"; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\*\ShellEx\ContextMenuHandlers\EazyCompare"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\*\ShellEx\ContextMenuHandlers\EazyCompare"; ValueType: string; ValueData: "{{#MenuId}"; Flags: uninsdeletekey; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\Directory\ShellEx\ContextMenuHandlers\EazyCompare"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\Directory\ShellEx\ContextMenuHandlers\EazyCompare"; ValueType: string; ValueData: "{{#MenuId}"; Flags: uninsdeletekey; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\Directory\Background\ShellEx\ContextMenuHandlers\EazyCompare"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\Directory\Background\ShellEx\ContextMenuHandlers\EazyCompare"; ValueType: string; ValueData: "{{#MenuId}"; Flags: uninsdeletekey; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\Drive\ShellEx\ContextMenuHandlers\EazyCompare"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\Drive\ShellEx\ContextMenuHandlers\EazyCompare"; ValueType: string; ValueData: "{{#MenuId}"; Flags: uninsdeletekey; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\Directory\ShellEx\DragDropHandlers\EazyCompare"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\Directory\ShellEx\DragDropHandlers\EazyCompare"; ValueType: string; ValueData: "{{#MenuId}"; Flags: uninsdeletekey; Tasks: explorermenu
Root: HKA; Subkey: "Software\Classes\Drive\ShellEx\DragDropHandlers\EazyCompare"; Flags: deletekey; Tasks: not explorermenu
Root: HKA; Subkey: "Software\Classes\Drive\ShellEx\DragDropHandlers\EazyCompare"; ValueType: string; ValueData: "{{#MenuId}"; Flags: uninsdeletekey; Tasks: explorermenu

[Icons]
Name: "{autoprograms}\Eazy Compare"; Filename: "{app}\EazyCompare.exe"
Name: "{autodesktop}\Eazy Compare"; Filename: "{app}\EazyCompare.exe"; Tasks: desktopicon

[UninstallDelete]
Type: files; Name: "{app}\*.old"

[Run]
Filename: "{app}\EazyCompare.exe"; Description: "{cm:LaunchProgram,Eazy Compare}"; Flags: nowait postinstall skipifsilent

[Code]
// The version that is installed now, for this user or for all users
function InstalledVersion: String;
var
  Key: String;
  Major, Minor, Revision, Build: Word;
begin
  Key := 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{7B0C2B0E-5D0B-4C52-9E0A-3C6B7F2E51A4}_is1';
  Result := '';
  if RegQueryStringValue(HKCU, Key, 'DisplayVersion', Result) or RegQueryStringValue(HKLM, Key, 'DisplayVersion', Result) then
    Exit;
  // It is not in the list of programs, but the program can be there
  if GetVersionComponents(ExpandConstant('{autopf}\Eazy Compare\EazyCompare.exe'), Major, Minor, Revision, Build) then
  begin
    Result := Format('%d.%d.%d', [Major, Minor, Revision]);
    if Build > 0 then
      Result := Result + Format('-beta.%d', [Build]);
  end;
end;

// Four numbers that can be compared. A finished version is newer than its betas.
function FourNumbers(Version: String): String;
var
  Beta: Integer;
begin
  Beta := Pos('-beta.', Version);
  if Beta > 0 then
    Result := Copy(Version, 1, Beta - 1) + '.' + Copy(Version, Beta + 6, Length(Version))
  else
    Result := Version + '.65535';
end;

var
  Repair: Boolean;

// A newer version replaces the old one without a question. The same or an older one asks first.
// Without windows (/SILENT with /SUPPRESSMSGBOXES) the same version is repaired, and an older one is not installed.
function InitializeSetup: Boolean;
var
  Old: String;
  OldNumber, NewNumber: Int64;
  Order: Integer;
begin
  Result := True;
  Old := InstalledVersion;
  if (Old = '') or not StrToVersion(FourNumbers(Old), OldNumber) or not StrToVersion(FourNumbers('{#AppVersion}'), NewNumber) then
    Exit;
  Order := ComparePackedVersion(NewNumber, OldNumber);
  if Order = 0 then begin
    Repair := SuppressibleTaskDialogMsgBox('Eazy Compare ' + Old + ' is already installed',
      'Repair puts back all program files and the entries in Windows. Your settings, sessions and files stay as they are.',
      mbInformation, MB_OKCANCEL, ['Repair', 'Close'], 0, IDOK) = IDOK;
    Result := Repair;
  end else if Order < 0 then
    Result := SuppressibleTaskDialogMsgBox('A newer version, Eazy Compare ' + Old + ', is already installed',
      'This installer has the older version {#AppVersion}.',
      mbInformation, MB_OKCANCEL, ['Install the older version', 'Keep ' + Old], 0, IDCANCEL) = IDOK;
end;

// A repair uses the same folder and choices as before, so it needs no more questions
function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := Repair and ((PageID = wpLicense) or (PageID = wpSelectDir) or (PageID = wpSelectTasks) or (PageID = wpReady));
end;

// A loaded DLL cannot be replaced or deleted, but it can be moved. The old menu goes to the folder for temporary files.
procedure MoveAway(Name: String);
var
  Menu: String;
begin
  Menu := ExpandConstant('{app}\') + Name;
  if FileExists(Menu) and not DeleteFile(Menu) then
    if not RenameFile(Menu, GenerateUniqueName(ExpandConstant('{%TEMP}'), '.eazymenu')) then
      RenameFile(Menu, GenerateUniqueName(ExpandConstant('{app}'), '.old'));
end;

procedure MoveMenuAway;
begin
  MoveAway('{#MenuFile}');
  MoveAway('EazyCompareContextMenu.dll');
end;

// During the installation the old menu keeps its folder and gets another name, so that it can come back
var
  AppFolder: String;
  OldMenuId: String;

procedure RenameMenu(Name: String);
begin
  MoveAway(Name + '.old');
  if FileExists(AppFolder + Name) then
    RenameFile(AppFolder + Name, AppFolder + Name + '.old');
end;

procedure FinishMenu(Name: String);
begin
  if FileExists(AppFolder + Name) then
    MoveAway(Name + '.old')
  else if FileExists(AppFolder + Name + '.old') then
    RenameFile(AppFolder + Name + '.old', AppFolder + Name);
end;

// The menu of an older version has another name and ID
procedure RemoveOldMenu;
var
  Found: TFindRec;
begin
  if (Pos('{#MenuPrefix}', OldMenuId) = 1) and (OldMenuId <> '{#MenuId}') and (OldMenuId <> '{#MenuPrefix}F2C939884AB9}') then
    RegDeleteKeyIncludingSubkeys(HKA, 'Software\Classes\CLSID\' + OldMenuId);
  if FindFirst(AppFolder + 'EazyCompareMenu*.dll', Found) then
  try
    repeat
      if CompareText(Found.Name, '{#MenuFile}') <> 0 then
        MoveAway(Found.Name);
    until not FindNext(Found);
  finally
    FindClose(Found);
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
    RemoveOldMenu;
  if CurStep = ssInstall then begin
    AppFolder := ExpandConstant('{app}\');
    if not RegQueryStringValue(HKA, 'Software\Classes\*\ShellEx\ContextMenuHandlers\EazyCompare', '', OldMenuId) then
      OldMenuId := '';
    RenameMenu('{#MenuFile}');
    RenameMenu('EazyCompareContextMenu.dll');
  end;
end;

// Eazy Compare started this installer to update itself. Open it again, also when the installation did not work.
procedure DeinitializeSetup;
var
  Path: String;
  Code: Integer;
begin
  if AppFolder <> '' then begin
    FinishMenu('{#MenuFile}');
    FinishMenu('EazyCompareContextMenu.dll');
  end;
  Path := ExpandConstant('{param:EAZYRESTART|}');
  if (Path <> '') and FileExists(Path) then begin
    // The program must not get the rights of an administrator. File Explorer starts it without them.
    if IsAdmin then
      Exec(ExpandConstant('{win}\explorer.exe'), '"' + Path + '"', '', SW_SHOWNORMAL, ewNoWait, Code)
    else
      Exec(Path, '', '', SW_SHOWNORMAL, ewNoWait, Code);
  end;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
    MoveMenuAway;
end;

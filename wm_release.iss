; Inno Setup script for WifiMouseServer.
; Expects the exe plus its Qt runtime (windeployqt output) in .\deploy
; Build with: ISCC wm_release.iss   -> dist\WifiMouseServer-windows-setup.exe
;
; Running a newer installer over an existing install upgrades it in place:
; the AppId below must never change, or Windows treats it as a different app.

#define MyAppName "WifiMouseServer"
; CI passes the real version with /DMyAppVersion=...
#ifndef MyAppVersion
  #define MyAppVersion "2"
#endif
#define MyAppPublisher "Vivid Designs"
#define MyAppURL "https://wifimouse.github.io"
#define MyAppExeName "WifiMouseServer.exe"

[Setup]
AppId={{F355A49A-5671-4465-9EB3-DABE3584EF00}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={pf}\{#MyAppName}
; on upgrade: reuse the existing folder and settings without asking again
UsePreviousAppDir=yes
UsePreviousTasks=yes
DisableDirPage=auto
DisableProgramGroupPage=yes
OutputBaseFilename=WifiMouseServer-windows-setup
SetupIconFile=win_icon.ico
UninstallDisplayIcon={app}\win_icon.ico
UninstallDisplayName={#MyAppName}
Compression=lzma
SolidCompression=yes
OutputDir=dist
; the running server is stopped in PrepareToInstall below instead
CloseApplications=no
; allows a per-user install without admin rights: setup.exe /CURRENTUSER
PrivilegesRequiredOverridesAllowed=commandline

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[InstallDelete]
; clear out the previous version's Qt runtime so no stale files are left mixed in
Type: files; Name: "{app}\*.dll"
Type: filesandordirs; Name: "{app}\bearer"
Type: filesandordirs; Name: "{app}\iconengines"
Type: filesandordirs; Name: "{app}\imageformats"
Type: filesandordirs; Name: "{app}\platforms"
Type: filesandordirs; Name: "{app}\styles"

[Files]
Source: "deploy\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Registry]
; "Run at startup" is switched on from inside the app; remove it on uninstall
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "{#MyAppName}"; Flags: dontcreatekey uninsdeletevalue

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\win_icon.ico";
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\win_icon.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "{sys}\taskkill.exe"; Parameters: "/F /IM {#MyAppExeName}"; Flags: runhidden; RunOnceId: "StopServer"

[Code]
// The server sits in the tray, so its files are in use during an upgrade.
// Stop it first so the installer can replace them.
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  ResultCode: Integer;
begin
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/F /IM {#MyAppExeName}', '', SW_HIDE, ewWaitUntilTerminated, ResultCode);
  Sleep(500);
  Result := '';
end;

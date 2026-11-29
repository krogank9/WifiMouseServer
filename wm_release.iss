; Inno Setup script for WifiMouseServer.
; Expects the exe plus its Qt runtime (windeployqt output) in .\deploy
; Build with: ISCC wm_release.iss   -> dist\WifiMouseServer-windows-setup.exe

#define MyAppName "WifiMouseServer"
#define MyAppVersion "2"
#define MyAppPublisher "Vivid Designs"
#define MyAppURL "https://wifimouse.github.io"
#define MyAppExeName "WifiMouseServer.exe"

[Setup]
; NOTE: The value of AppId uniquely identifies this application.
; Do not use the same AppId value in installers for other applications.
AppId={{F355A49A-5671-4465-9EB3-DABE3584EF00}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={pf}\{#MyAppName}
DisableDirPage=no
DisableProgramGroupPage=yes
OutputBaseFilename=WifiMouseServer-windows-setup
SetupIconFile=win_icon.ico
UninstallDisplayIcon={app}\win_icon.ico
UninstallDisplayName={#MyAppName}
Compression=lzma
SolidCompression=yes
OutputDir=dist
CloseApplications=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "deploy\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Dirs]
Name: {app}\; Permissions: users-modify

[Icons]
Name: "{commonprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\win_icon.ico";
Name: "{commondesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; IconFilename: "{app}\win_icon.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent

#define AppVersion "1.5.1"
[Setup]
AppId={{AB644F2A-BF76-446A-82B3-35230DCFC7EF}
AppName=My Mirror
AppVersion={#AppVersion}
AppPublisher=7Myo
AppPublisherURL=https://github.com/7Myo/My-Mirror
DefaultDirName={localappdata}\Programs\My Mirror
DefaultGroupName=My Mirror
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=MyMirror-Setup-x64
SetupIconFile=..\MyMirror.ico
UninstallDisplayIcon={app}\MyMirror.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "..\MyMirror.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\My Mirror"; Filename: "{app}\MyMirror.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\My Mirror"; Filename: "{app}\MyMirror.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\MyMirror.exe"; Description: "{cm:LaunchProgram,My Mirror}"; Flags: nowait postinstall skipifsilent

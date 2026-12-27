#define MyAppName "ShareX Blood"
#define MyPackagePrefix "ShareX-Blood"
#ifndef Platform
  #define Platform "x64"
#endif
#if Platform == "arm64"
  #define MyArchitecturesAllowed "arm64"
#else
  #define MyArchitecturesAllowed "x64compatible"
#endif
#ifndef MyAppRootDirectory
  #define MyAppRootDirectory "..\.."
#endif
#ifndef MyAppOutputDirectory
  #define MyAppOutputDirectory MyAppRootDirectory + "\Output"
#endif
#ifndef MyAppReleaseDirectory
  #define MyAppReleaseDirectory MyAppRootDirectory + "\target\dist"
#endif
#ifndef MyAppVersion
  #define MyAppVersion "0.4.1"
#endif
#define MyAppFileName "sharex.exe"
#define MyAppPublisher "ShareX Team"
#define MyAppURL "https://getsharex.com"
; Fresh GUIDs kept distinct from C# ShareX and ShareX Canary so side-by-side installs never collide.
#define MyAppId "68465EF5-87AF-447E-BC28-6F5B038E920A"
#define MyAppMutex "C716E22A-8A2A-4FEC-B8F3-6F806658B1CF"
#if FileExists(MyAppReleaseDirectory + "\ShareX.ico")
  #define MyAppIconSource MyAppReleaseDirectory + "\ShareX.ico"
#else
  #define MyAppIconSource MyAppRootDirectory + "\docs\assets\ShareX.ico"
#endif

[Setup]
AppCopyright=Copyright (c) 2007-2026 ShareX Team
AppId={#MyAppId}
AppMutex={#MyAppMutex}
AppName={#MyAppName}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppVerName={#MyAppName} {#MyAppVersion}
AppVersion={#MyAppVersion}
ArchitecturesAllowed={#MyArchitecturesAllowed}
ArchitecturesInstallIn64BitMode={#MyArchitecturesAllowed}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
LicenseFile={#MyAppRootDirectory}\LICENSE.txt
MinVersion=10.0.14393
OutputBaseFilename={#MyPackagePrefix}-{#MyAppVersion}-windows-{#Platform}-setup
OutputDir={#MyAppOutputDirectory}
; Installs for the current user by default (%LOCALAPPDATA%\Programs\ShareX Blood);
; the mode dialog (or /ALLUSERS) installs for all users with elevation (Program Files).
; {autopf}, {autodesktop}, {group}, and HKA follow that mode automatically.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
SolidCompression=yes
UsedUserAreasWarning=no
UninstallDisplayIcon={app}\{#MyAppFileName}
UninstallDisplayName={#MyAppName}
VersionInfoCompany={#MyAppPublisher}
VersionInfoTextVersion={#MyAppVersion}
VersionInfoVersion={#MyAppVersion}
#ifdef SignSetup
; Define the "artifact" sign tool via ISCC /Sartifact=... when signing releases.
SignTool=artifact
SignedUninstaller=yes
#endif

[Tasks]
Name: "CreateDesktopIcon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Check: not IsUpdating and not DesktopIconExists
Name: "CreateContextMenuButton"; Description: "Show ""Upload with {#MyAppName}"" button in Windows Explorer context menu"; GroupDescription: "Additional shortcuts:"; Check: not IsUpdating
Name: "CreateSendToIcon"; Description: "Create a send to shortcut"; GroupDescription: "Additional shortcuts:"; Check: not IsUpdating
Name: "CreateStartupIcon"; Description: "Run {#MyAppName} when Windows starts"; GroupDescription: "Other tasks:"; Check: not IsUpdating

[Files]
; Stable launcher sits at the install root as sharex.exe so 0.4.0 desktop, Start Menu, startup,
; and uninstall icon paths continue to work unchanged across upgrades.
Source: "{#MyAppReleaseDirectory}\sharex-launcher.exe"; DestDir: {app}; DestName: "sharex.exe"; Flags: ignoreversion
; Self-contained app payload adopted into slot_b\app\ (or slot_a\app\) on first launcher start.
Source: "{#MyAppReleaseDirectory}\*.exe"; DestDir: {app}\app; Excludes: "sharex-launcher.exe"; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\*.dll"; DestDir: {app}\app; Flags: ignoreversion skipifsourcedoesntexist
Source: "{#MyAppReleaseDirectory}\sharex.png"; DestDir: {app}\app; Flags: ignoreversion
; Explicit entries for the other 34 standalone ShareX Blood executables under bin\ so a missing binary fails the build
; while keeping existing Tools\, SendTo, and Explorer context menu shortcuts working unchanged on upgrade from 0.4.0.
Source: "{#MyAppReleaseDirectory}\about.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\analyze-image.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\audio-editor.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\background-remover.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\capture.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\clipboard-viewer.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\color-picker.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\folder-indexer.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\gif-tools.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\hash-checker.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\history.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\image-comparer.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\image-editor.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\image-effects.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\image-tools.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\image-viewer.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\metadata.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\monitor-test.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\mouse-highlighter.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\network-monitor.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\ocr.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\photo-editor.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\pin-to-screen.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\qr-code.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\remote-browser.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\ruler.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\screen-recorder.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\scrolling-capture.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\sharex-launcher.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\sharex-native-messaging-host.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\sharex-trigger.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\toast.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\uploader.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\video-editor.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\video-tools.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\window-tools.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\ffmpeg.exe"; DestDir: {app}\bin; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\ffplay.exe"; DestDir: {app}\bin; Flags: ignoreversion skipifsourcedoesntexist
Source: "{#MyAppReleaseDirectory}\*.dll"; DestDir: {app}\bin; Flags: ignoreversion skipifsourcedoesntexist
Source: "{#MyAppIconSource}"; DestDir: {app}; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\sharex.png"; DestDir: {app}; Flags: ignoreversion
Source: "{#MyAppRootDirectory}\LICENSE.txt"; DestDir: {app}; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\Licenses\*"; DestDir: {app}\Licenses; Flags: ignoreversion skipifsourcedoesntexist recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppFileName}"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"; WorkingDir: "{app}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppFileName}"; WorkingDir: "{app}"; Tasks: CreateDesktopIcon
Name: "{usersendto}\{#MyAppName}"; Filename: "{app}\bin\uploader.exe"; Parameters: "--start"; WorkingDir: "{app}\bin"; Tasks: CreateSendToIcon
Name: "{userstartup}\{#MyAppName}"; Filename: "{app}\{#MyAppFileName}"; WorkingDir: "{app}"; Parameters: "--background"; Tasks: CreateStartupIcon
; Tools folder right next to sharex.exe with shortcuts clearly labeled ShareX Blood.
Name: "{app}\Tools\ShareX Blood - About"; Filename: "{app}\bin\about.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Analyze Image"; Filename: "{app}\bin\analyze-image.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Audio Editor"; Filename: "{app}\bin\audio-editor.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Background Remover"; Filename: "{app}\bin\background-remover.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Capture"; Filename: "{app}\bin\capture.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Clipboard Viewer"; Filename: "{app}\bin\clipboard-viewer.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Color Picker"; Filename: "{app}\bin\color-picker.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Folder Indexer"; Filename: "{app}\bin\folder-indexer.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - GIF Tools"; Filename: "{app}\bin\gif-tools.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Hash Checker"; Filename: "{app}\bin\hash-checker.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - History"; Filename: "{app}\bin\history.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Image Comparer"; Filename: "{app}\bin\image-comparer.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Image Editor"; Filename: "{app}\bin\image-editor.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Image Effects"; Filename: "{app}\bin\image-effects.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Image Tools"; Filename: "{app}\bin\image-tools.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Image Viewer"; Filename: "{app}\bin\image-viewer.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Metadata"; Filename: "{app}\bin\metadata.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Monitor Test"; Filename: "{app}\bin\monitor-test.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Mouse Highlighter"; Filename: "{app}\bin\mouse-highlighter.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Network Monitor"; Filename: "{app}\bin\network-monitor.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - OCR"; Filename: "{app}\bin\ocr.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Photo Editor"; Filename: "{app}\bin\photo-editor.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Pin to Screen"; Filename: "{app}\bin\pin-to-screen.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - QR Code"; Filename: "{app}\bin\qr-code.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Remote Browser"; Filename: "{app}\bin\remote-browser.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Ruler"; Filename: "{app}\bin\ruler.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Screen Recorder"; Filename: "{app}\bin\screen-recorder.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Scrolling Capture"; Filename: "{app}\bin\scrolling-capture.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Toast Window"; Filename: "{app}\bin\toast.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Uploader"; Filename: "{app}\bin\uploader.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Video Editor"; Filename: "{app}\bin\video-editor.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Video Tools"; Filename: "{app}\bin\video-tools.exe"; WorkingDir: "{app}\bin"
Name: "{app}\Tools\ShareX Blood - Window Tools"; Filename: "{app}\bin\window-tools.exe"; WorkingDir: "{app}\bin"
; Matching Start Menu Tools folder for the same 33 standalone tools.
Name: "{group}\Tools\ShareX Blood - About"; Filename: "{app}\bin\about.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Analyze Image"; Filename: "{app}\bin\analyze-image.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Audio Editor"; Filename: "{app}\bin\audio-editor.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Background Remover"; Filename: "{app}\bin\background-remover.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Capture"; Filename: "{app}\bin\capture.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Clipboard Viewer"; Filename: "{app}\bin\clipboard-viewer.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Color Picker"; Filename: "{app}\bin\color-picker.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Folder Indexer"; Filename: "{app}\bin\folder-indexer.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - GIF Tools"; Filename: "{app}\bin\gif-tools.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Hash Checker"; Filename: "{app}\bin\hash-checker.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - History"; Filename: "{app}\bin\history.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Image Comparer"; Filename: "{app}\bin\image-comparer.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Image Editor"; Filename: "{app}\bin\image-editor.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Image Effects"; Filename: "{app}\bin\image-effects.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Image Tools"; Filename: "{app}\bin\image-tools.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Image Viewer"; Filename: "{app}\bin\image-viewer.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Metadata"; Filename: "{app}\bin\metadata.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Monitor Test"; Filename: "{app}\bin\monitor-test.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Mouse Highlighter"; Filename: "{app}\bin\mouse-highlighter.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Network Monitor"; Filename: "{app}\bin\network-monitor.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - OCR"; Filename: "{app}\bin\ocr.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Photo Editor"; Filename: "{app}\bin\photo-editor.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Pin to Screen"; Filename: "{app}\bin\pin-to-screen.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - QR Code"; Filename: "{app}\bin\qr-code.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Remote Browser"; Filename: "{app}\bin\remote-browser.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Ruler"; Filename: "{app}\bin\ruler.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Screen Recorder"; Filename: "{app}\bin\screen-recorder.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Scrolling Capture"; Filename: "{app}\bin\scrolling-capture.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Toast Window"; Filename: "{app}\bin\toast.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Uploader"; Filename: "{app}\bin\uploader.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Video Editor"; Filename: "{app}\bin\video-editor.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Video Tools"; Filename: "{app}\bin\video-tools.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Tools\ShareX Blood - Window Tools"; Filename: "{app}\bin\window-tools.exe"; WorkingDir: "{app}\bin"

[Run]
Filename: "{app}\{#MyAppFileName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall runasoriginaluser; Check: not IsNoRun

[UninstallDelete]
Type: filesandordirs; Name: "{app}\slot_a"
Type: filesandordirs; Name: "{app}\slot_b"
Type: files; Name: "{app}\slots.json"
Type: files; Name: "{app}\.slots.json.new-*"
Type: files; Name: "{app}\running.slot"
Type: files; Name: "{app}\running.lock"
Type: files; Name: "{app}\restart.lock"
Type: files; Name: "{app}\state.lock"

[Registry]
; uploader.exe accepts a single file argument (`uploader [FILE] --start`); Directory\shell is omitted until FolderUpload CLI lands.
Root: "HKA"; Subkey: "Software\Classes\*\shell\{#MyAppName}"; ValueType: string; ValueData: "Upload with {#MyAppName}"; Tasks: CreateContextMenuButton
Root: "HKA"; Subkey: "Software\Classes\*\shell\{#MyAppName}"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\{#MyAppFileName}"",0"; Tasks: CreateContextMenuButton
Root: "HKA"; Subkey: "Software\Classes\*\shell\{#MyAppName}\command"; ValueType: string; ValueData: """{app}\bin\uploader.exe"" ""%1"" --start"; Tasks: CreateContextMenuButton
Root: "HKA"; Subkey: "Software\Classes\*\shell\{#MyAppName}"; Flags: dontcreatekey uninsdeletekey

[Code]
function InitializeUninstall(): Boolean;
var
  ErrorCode: Integer;
  AppDir: string;
begin
  if CheckForMutexes('{#MyAppMutex}') then
  begin
    if MsgBox('Uninstall has detected that {#MyAppName} is currently running.' + #13#10#13#10 + 'Would you like to close it?', mbError, MB_YESNO) = IDYES then
    begin
      AppDir := AddBackslash(ExpandConstant('{app}'));
      StringChangeEx(AppDir, '''', '''''', True);
      Exec(
        ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
        '-NoProfile -NonInteractive -Command "Get-Process sharex -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith(''' + AppDir + ''', [System.StringComparison]::OrdinalIgnoreCase) } | Stop-Process -Force"',
        '',
        SW_HIDE,
        ewWaitUntilTerminated,
        ErrorCode
      );
    end
    else
    begin
      Result := False;
      Exit;
    end;
  end;

  Result := True;
end;

function CmdLineParamExists(const value: string): Boolean;
var
  i: Integer;
begin
  Result := False;
  for i := 1 to ParamCount do
    if CompareText(ParamStr(i), value) = 0 then
    begin
      Result := True;
      Exit;
    end;
end;

function IsUpdating(): Boolean;
begin
  Result := CmdLineParamExists('/UPDATE');
end;

function IsNoRun(): Boolean;
begin
  Result := CmdLineParamExists('/NORUN');
end;

function DesktopIconExists(): Boolean;
begin
  Result := FileExists(ExpandConstant('{autodesktop}\{#MyAppName}.lnk'));
end;

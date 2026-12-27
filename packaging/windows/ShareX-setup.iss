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
; AppMutex is omitted so Inno does not abort at startup before PrepareToInstall can close a running
; instance cleanly; PrepareToInstall and InitializeUninstall check {#MyAppMutex} explicitly.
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
; DefaultDirName uses %LOCALAPPDATA%\Programs\ShareX Blood unless /ALLUSERS is chosen.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
; RestartManager lists XtaCache on Windows ARM64 emulation and exits 5 on running 0.4.0 builds
; (which lacked AppMutex); PrepareToInstall below cleanly stops processes under {app}\ instead.
CloseApplications=no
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
Source: "{#MyAppReleaseDirectory}\Models\*"; DestDir: {app}\app\Models; Flags: ignoreversion recursesubdirs createallsubdirs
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
Source: "{#MyAppReleaseDirectory}\Models\*"; DestDir: {app}\bin\Models; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#MyAppIconSource}"; DestDir: {app}; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\sharex.png"; DestDir: {app}; Flags: ignoreversion
Source: "{#MyAppRootDirectory}\LICENSE.txt"; DestDir: {app}; Flags: ignoreversion
Source: "{#MyAppReleaseDirectory}\Licenses\*"; DestDir: {app}\Licenses; Flags: ignoreversion skipifsourcedoesntexist recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppFileName}"; WorkingDir: "{app}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"; WorkingDir: "{app}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppFileName}"; WorkingDir: "{app}"; Tasks: CreateDesktopIcon
Name: "{usersendto}\{#MyAppName}"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool uploader --start"; IconFilename: "{app}\bin\uploader.exe"; WorkingDir: "{app}"; Tasks: CreateSendToIcon
Name: "{userstartup}\{#MyAppName}"; Filename: "{app}\{#MyAppFileName}"; WorkingDir: "{app}"; Parameters: "--background"; Tasks: CreateStartupIcon
; Tools folder right next to sharex.exe with shortcuts clearly labeled ShareX Blood.
; Routed through sharex.exe --tool <id> so shortcuts always run the active A/B slot version.
Name: "{app}\Tools\ShareX Blood - About"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool about"; IconFilename: "{app}\bin\about.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Analyze Image"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool analyze-image"; IconFilename: "{app}\bin\analyze-image.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Audio Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool audio-editor"; IconFilename: "{app}\bin\audio-editor.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Background Remover"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool background-remover"; IconFilename: "{app}\bin\background-remover.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Capture"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool capture"; IconFilename: "{app}\bin\capture.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Clipboard Viewer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool clipboard-viewer"; IconFilename: "{app}\bin\clipboard-viewer.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Color Picker"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool color-picker"; IconFilename: "{app}\bin\color-picker.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Folder Indexer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool folder-indexer"; IconFilename: "{app}\bin\folder-indexer.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - GIF Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool gif-tools"; IconFilename: "{app}\bin\gif-tools.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Hash Checker"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool hash-checker"; IconFilename: "{app}\bin\hash-checker.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - History"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool history"; IconFilename: "{app}\bin\history.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Image Comparer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-comparer"; IconFilename: "{app}\bin\image-comparer.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Image Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-editor"; IconFilename: "{app}\bin\image-editor.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Image Effects"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-effects"; IconFilename: "{app}\bin\image-effects.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Image Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-tools"; IconFilename: "{app}\bin\image-tools.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Image Viewer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-viewer"; IconFilename: "{app}\bin\image-viewer.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Metadata"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool metadata"; IconFilename: "{app}\bin\metadata.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Monitor Test"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool monitor-test"; IconFilename: "{app}\bin\monitor-test.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Mouse Highlighter"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool mouse-highlighter"; IconFilename: "{app}\bin\mouse-highlighter.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Network Monitor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool network-monitor"; IconFilename: "{app}\bin\network-monitor.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - OCR"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool ocr"; IconFilename: "{app}\bin\ocr.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Photo Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool photo-editor"; IconFilename: "{app}\bin\photo-editor.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Pin to Screen"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool pin-to-screen"; IconFilename: "{app}\bin\pin-to-screen.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - QR Code"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool qr-code"; IconFilename: "{app}\bin\qr-code.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Remote Browser"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool remote-browser"; IconFilename: "{app}\bin\remote-browser.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Ruler"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool ruler"; IconFilename: "{app}\bin\ruler.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Screen Recorder"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool screen-recorder"; IconFilename: "{app}\bin\screen-recorder.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Scrolling Capture"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool scrolling-capture"; IconFilename: "{app}\bin\scrolling-capture.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Toast Window"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool toast"; IconFilename: "{app}\bin\toast.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Uploader"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool uploader"; IconFilename: "{app}\bin\uploader.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Video Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool video-editor"; IconFilename: "{app}\bin\video-editor.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Video Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool video-tools"; IconFilename: "{app}\bin\video-tools.exe"; WorkingDir: "{app}"
Name: "{app}\Tools\ShareX Blood - Window Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool window-tools"; IconFilename: "{app}\bin\window-tools.exe"; WorkingDir: "{app}"
; Matching Start Menu Tools folder for the same 33 standalone tools.
Name: "{group}\Tools\ShareX Blood - About"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool about"; IconFilename: "{app}\bin\about.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Analyze Image"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool analyze-image"; IconFilename: "{app}\bin\analyze-image.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Audio Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool audio-editor"; IconFilename: "{app}\bin\audio-editor.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Background Remover"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool background-remover"; IconFilename: "{app}\bin\background-remover.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Capture"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool capture"; IconFilename: "{app}\bin\capture.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Clipboard Viewer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool clipboard-viewer"; IconFilename: "{app}\bin\clipboard-viewer.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Color Picker"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool color-picker"; IconFilename: "{app}\bin\color-picker.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Folder Indexer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool folder-indexer"; IconFilename: "{app}\bin\folder-indexer.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - GIF Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool gif-tools"; IconFilename: "{app}\bin\gif-tools.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Hash Checker"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool hash-checker"; IconFilename: "{app}\bin\hash-checker.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - History"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool history"; IconFilename: "{app}\bin\history.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Image Comparer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-comparer"; IconFilename: "{app}\bin\image-comparer.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Image Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-editor"; IconFilename: "{app}\bin\image-editor.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Image Effects"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-effects"; IconFilename: "{app}\bin\image-effects.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Image Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-tools"; IconFilename: "{app}\bin\image-tools.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Image Viewer"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool image-viewer"; IconFilename: "{app}\bin\image-viewer.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Metadata"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool metadata"; IconFilename: "{app}\bin\metadata.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Monitor Test"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool monitor-test"; IconFilename: "{app}\bin\monitor-test.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Mouse Highlighter"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool mouse-highlighter"; IconFilename: "{app}\bin\mouse-highlighter.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Network Monitor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool network-monitor"; IconFilename: "{app}\bin\network-monitor.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - OCR"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool ocr"; IconFilename: "{app}\bin\ocr.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Photo Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool photo-editor"; IconFilename: "{app}\bin\photo-editor.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Pin to Screen"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool pin-to-screen"; IconFilename: "{app}\bin\pin-to-screen.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - QR Code"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool qr-code"; IconFilename: "{app}\bin\qr-code.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Remote Browser"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool remote-browser"; IconFilename: "{app}\bin\remote-browser.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Ruler"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool ruler"; IconFilename: "{app}\bin\ruler.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Screen Recorder"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool screen-recorder"; IconFilename: "{app}\bin\screen-recorder.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Scrolling Capture"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool scrolling-capture"; IconFilename: "{app}\bin\scrolling-capture.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Toast Window"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool toast"; IconFilename: "{app}\bin\toast.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Uploader"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool uploader"; IconFilename: "{app}\bin\uploader.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Video Editor"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool video-editor"; IconFilename: "{app}\bin\video-editor.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Video Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool video-tools"; IconFilename: "{app}\bin\video-tools.exe"; WorkingDir: "{app}"
Name: "{group}\Tools\ShareX Blood - Window Tools"; Filename: "{app}\{#MyAppFileName}"; Parameters: "--tool window-tools"; IconFilename: "{app}\bin\window-tools.exe"; WorkingDir: "{app}"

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
Root: "HKA"; Subkey: "Software\Classes\*\shell\{#MyAppName}\command"; ValueType: string; ValueData: """{app}\{#MyAppFileName}"" --tool uploader ""%1"" --start"; Tasks: CreateContextMenuButton
Root: "HKA"; Subkey: "Software\Classes\*\shell\{#MyAppName}"; Flags: dontcreatekey uninsdeletekey

[Code]
function EscapePsSingleQuoted(const value: string): string;
begin
  Result := value;
  // Double ASCII single quotes and Unicode curly apostrophes so PowerShell 5.1 never breaks string bounds.
  StringChangeEx(Result, '''', '''''', True);
  StringChangeEx(Result, #$2018, #$2018 + #$2018, True);
  StringChangeEx(Result, #$2019, #$2019 + #$2019, True);
  StringChangeEx(Result, #$201A, #$201A + #$201A, True);
  StringChangeEx(Result, #$201B, #$201B + #$201B, True);
end;

function CheckRunningAppUnderDir(const AppDir: string): Integer;
var
  ErrorCode: Integer;
  Esc: string;
begin
  // Returns: 0 = none running, 42 = running, anything else = enumeration failed.
  Result := 0;
  if not DirExists(AppDir) then
    Exit;
  Esc := EscapePsSingleQuoted(AddBackslash(AppDir));
  if not Exec(
    ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    '-NoProfile -NonInteractive -Command "try { $d=''' + Esc + '''; $rx=''^(sharex|sharex-launcher|sharex-trigger|sharex-native-messaging-host|about|analyze-image|audio-editor|background-remover|capture|clipboard-viewer|color-picker|folder-indexer|gif-tools|hash-checker|history|image-comparer|image-editor|image-effects|image-tools|image-viewer|metadata|monitor-test|mouse-highlighter|network-monitor|ocr|photo-editor|pin-to-screen|qr-code|remote-browser|ruler|screen-recorder|scrolling-capture|toast|uploader|video-editor|video-tools|window-tools|ffmpeg|ffplay)$''; $p=@(Get-Process -ErrorAction Stop | Where-Object { $_.Path -and $_.Path.StartsWith($d, [System.StringComparison]::OrdinalIgnoreCase) -and ($_.ProcessName -match $rx) }); if ($p.Count -gt 0) { exit 42 } else { exit 0 } } catch { exit 99 }"',
    '',
    SW_HIDE,
    ewWaitUntilTerminated,
    ErrorCode
  ) then
  begin
    Result := -1;
    Exit;
  end;
  Result := ErrorCode;
end;

function StopAppUnderDir(const AppDir: string): Boolean;
var
  ErrorCode: Integer;
  Esc: string;
begin
  Result := False;
  Esc := EscapePsSingleQuoted(AddBackslash(AppDir));
  if not Exec(
    ExpandConstant('{sys}\WindowsPowerShell\v1.0\powershell.exe'),
    '-NoProfile -NonInteractive -Command "try { $d=''' + Esc + '''; $rx=''^(sharex|sharex-launcher|sharex-trigger|sharex-native-messaging-host|about|analyze-image|audio-editor|background-remover|capture|clipboard-viewer|color-picker|folder-indexer|gif-tools|hash-checker|history|image-comparer|image-editor|image-effects|image-tools|image-viewer|metadata|monitor-test|mouse-highlighter|network-monitor|ocr|photo-editor|pin-to-screen|qr-code|remote-browser|ruler|screen-recorder|scrolling-capture|toast|uploader|video-editor|video-tools|window-tools|ffmpeg|ffplay)$''; $p=@(Get-Process -ErrorAction Stop | Where-Object { $_.Path -and $_.Path.StartsWith($d, [System.StringComparison]::OrdinalIgnoreCase) -and ($_.ProcessName -match $rx) }); foreach ($x in $p) { $null=$x.CloseMainWindow() }; Start-Sleep -Milliseconds 1500; $p=@(Get-Process -ErrorAction Stop | Where-Object { $_.Path -and $_.Path.StartsWith($d, [System.StringComparison]::OrdinalIgnoreCase) -and ($_.ProcessName -match $rx) }); if ($p.Count -gt 0) { $p | Stop-Process -Force -ErrorAction Stop; Start-Sleep -Milliseconds 800 }; $left=@(Get-Process -ErrorAction Stop | Where-Object { $_.Path -and $_.Path.StartsWith($d, [System.StringComparison]::OrdinalIgnoreCase) -and ($_.ProcessName -match $rx) }); if ($left.Count -gt 0) { exit 43 } else { exit 0 } } catch { exit 99 }"',
    '',
    SW_HIDE,
    ewWaitUntilTerminated,
    ErrorCode
  ) then
    Exit;
  Result := (ErrorCode = 0);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  AppDir: string;
  State: Integer;
begin
  Result := '';
  AppDir := ExpandConstant('{app}');
  State := CheckRunningAppUnderDir(AppDir);
  if (State <> 0) and (State <> 42) then
  begin
    Result := 'Could not verify whether {#MyAppName} is running. Close it and run setup again.';
    Exit;
  end;
  if CheckForMutexes('{#MyAppMutex}') or (State = 42) then
  begin
    if WizardSilent or (MsgBox('Setup has detected that {#MyAppName} is currently running.' + #13#10#13#10 + 'Would you like to close it and continue?', mbConfirmation, MB_YESNO) = IDYES) then
    begin
      if not StopAppUnderDir(AppDir) then
      begin
        Result := '{#MyAppName} is still running and could not be closed automatically. Close it and run setup again.';
        Exit;
      end;
      if CheckForMutexes('{#MyAppMutex}') or (CheckRunningAppUnderDir(AppDir) <> 0) then
      begin
        Result := '{#MyAppName} is still running. Close it and run setup again.';
        Exit;
      end;
    end
    else
    begin
      Result := '{#MyAppName} is currently running. Close it and run setup again.';
    end;
  end;
end;

procedure MigrateExistingShortcuts();
var
  AppDir: string;
  LauncherExe: string;
  OldUploaderExe: string;
  SendToLnk: string;
  RegKey: string;
  RegVal: string;
  NewCmd: string;
  OldCmd: string;
  WshShell: Variant;
  Shortcut: Variant;
begin
  // On /UPDATE upgrades, task-gated [Icons]/[Registry] entries are skipped; migrate ONLY
  // entries that the user already opted into so they point at the active slot launcher.
  AppDir := ExpandConstant('{app}');
  LauncherExe := AppDir + '\{#MyAppFileName}';
  OldUploaderExe := AppDir + '\bin\uploader.exe';

  SendToLnk := ExpandConstant('{usersendto}\{#MyAppName}.lnk');
  if FileExists(SendToLnk) then
  begin
    try
      WshShell := CreateOleObject('WScript.Shell');
      Shortcut := WshShell.CreateShortcut(SendToLnk);
      if CompareText(Shortcut.TargetPath, OldUploaderExe) = 0 then
      begin
        Shortcut.TargetPath := LauncherExe;
        Shortcut.Arguments := '--tool uploader --start';
        Shortcut.WorkingDirectory := AppDir;
        Shortcut.IconLocation := OldUploaderExe + ',0';
        Shortcut.Save;
      end;
    except
    end;
  end;

  RegKey := 'Software\Classes\*\shell\{#MyAppName}\command';
  OldCmd := '"' + OldUploaderExe + '" "%1" --start';
  NewCmd := '"' + LauncherExe + '" --tool uploader "%1" --start';
  if RegQueryStringValue(HKA, RegKey, '', RegVal) then
  begin
    if CompareText(RegVal, OldCmd) = 0 then
      RegWriteStringValue(HKA, RegKey, '', NewCmd);
  end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
    MigrateExistingShortcuts();
end;

function InitializeUninstall(): Boolean;
var
  AppDir: string;
  State: Integer;
begin
  AppDir := ExpandConstant('{app}');
  State := CheckRunningAppUnderDir(AppDir);
  if (State <> 0) and (State <> 42) then
  begin
    MsgBox('Uninstall could not verify whether {#MyAppName} is running. Close it and try again.', mbError, MB_OK);
    Result := False;
    Exit;
  end;
  if CheckForMutexes('{#MyAppMutex}') or (State = 42) then
  begin
    if MsgBox('Uninstall has detected that {#MyAppName} is currently running.' + #13#10#13#10 + 'Would you like to close it?', mbError, MB_YESNO) = IDYES then
    begin
      if (not StopAppUnderDir(AppDir)) or CheckForMutexes('{#MyAppMutex}') or (CheckRunningAppUnderDir(AppDir) <> 0) then
      begin
        MsgBox('{#MyAppName} is still running and could not be closed automatically. Close it and try again.', mbError, MB_OK);
        Result := False;
        Exit;
      end;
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

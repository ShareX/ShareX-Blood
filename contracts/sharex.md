# sharex: the main multi-process shell

The main orchestrator for ShareX Blood's 35-binary multi-process architecture: global hotkeys, After-Capture pipeline, single-instance trigger receiver, and direct launcher for every standalone ShareX Blood tool.
Behaviour reference: ShareX Canary.

## Modes

| Command | What it does |
| --- | --- |
| `sharex` | Starts the program and shows the window. A second start shows the running window. |
| `sharex --background` | Starts with the window hidden. |
| `sharex --hotkey ID` | Used by the key bindings. Hands the ID to the running program and exits. No window, no graphics. Unknown IDs do nothing. |
| `sharex --restart-to-update` | Single-instance IPC flag. Asks the running `sharex` instance to trigger its staged A/B update restart via `sharex-launcher -restart-after <pid>` and exit cleanly. Exits `0` when handed over, non-zero if `sharex` is not running (never opens a new GUI window). |
| `sharex --update-worker [--force-retry]` | Runs one background online update check and optional silent staging pass. Exits `0` for up-to-date, staged, rate-limited, disabled, or fallback `.Available` (notify-only or staging failure with `staging_error`), and `1` only for initial `.Failed`. |
| `sharex --job` | One JSON request on standard input, one answer on standard output. |
| `sharex --help`, `--version` | `sharex 0.1.0 contract 1` |

`--folder PATH` may precede any of them and names another settings folder (used by the key
bindings, so that a binding reaches the program that made it). Exit codes: 0 done, 1 failed, 2 bad
use.

When the computer has no FFmpeg, the start downloads and sets it up in the background and says so at
the beginning and at the end (`contracts/ffmpeg.md`).

## Settings folder

`$XDG_DATA_HOME/sharex-blood/sharex` (else `~/.local/share/sharex-blood/sharex`); on Windows
`%LOCALAPPDATA%\sharex-blood\sharex`. The folder also
names the single-instance channel (`pkg/instance`), so this program and ShareX never talk to each
other. ShareX's own folder is never read or written.

- `HotkeysConfig.json`: ShareX Canary's shape (`Hotkeys[]` with `HotkeyInfo.Hotkey`,
  `HotkeyInfo.Win`, `TaskSettings.Job`). Every field this program does not know is kept, including
  task names it does not know. Each entry gets one added field, `BloodId` (lowercase letters and
  digits), which the key binding names. Written with a temporary file and a rename. A file that
  cannot be read is reported and never overwritten; until it is fixed or removed, changes are not
  saved.
- `state.json`: `{ "HotkeysDisabled": bool, "ToolsFolder": string, "AutoCheckUpdate": bool, "DisableUpdateCheck": bool, "DisableSelfUpdate": bool, "UpdateChannel": "stable"|"prerelease", "UpdateProxyUrl": string }`. Other fields are kept. A file that cannot be read is reported and never overwritten.
  - `DisableUpdateCheck` skips checks completely; `DisableSelfUpdate` still checks and reports
    `.Available` (notify-only, empty `staging_error`) without downloading or staging.

## Keys on Hyprland

Bindings are made at run time over Hyprland's control socket, never in configuration files. The
provider (`lua` or classic) comes from `j/status`.

- Lua: `/eval hl.bind("CHORD", hl.dsp.exec_cmd("COMMAND"), { description = "D" })`
- Classic: `/keyword bindd MODS, KEY, D, exec, COMMAND`
- The command is `'<sharex>' --folder '<folder>' --hotkey <id>`, shell quoted, then Lua escaped.
  A path with a control character is refused.
- The description is `ShareX Blood: <task> [sharex-blood:<channel>:<id>]`. That marker is how our
  bindings are recognised, including those a killed run left behind.
- Before binding, `j/binds` is read. A key that anything else holds stays theirs and shows
  "in use by <what Hyprland says>". Only keys where every binding is ours are unbound.
- Bindings are removed on exit, on change and on switch-off, and made again when Hyprland
  announces `configreloaded`.
- A reload drops the run-time bindings of every program. A key that another program held before the
  reload is therefore not taken afterwards, even when it looks free. Switching hotkeys off and on
  looks at such keys afresh.
- "Disable/Enable hotkeys" keeps its own binding while the others are off.

## Keys on Windows

- Keys are registered with `RegisterHotKey` on the program's own window, also while it is hidden, and
  released when the program ends. At most 64.
- A key that another program holds is never taken over: it stays theirs and shows
  "in use by another program". Windows does not tell which program that is.
- Keys are released while a key is being recorded, and on switch-off, except "Disable/Enable hotkeys".
- `--hotkey`, a second start and `--job` reach the running program through small files in
  `%LOCALAPPDATA%\sharex-blood\ipc`, looked at every 200 ms. A lock file there tells whether the
  program runs. Requests that nobody takes are removed after two seconds and never run later.
- `--job` `List` shows `not-registered` for every bound key: only the running program knows.
- Tools are found with `.exe` added.

On other desktops the window says that hotkeys are not supported there yet and shows the command to
bind by hand in the desktop's settings.

## Tasks (all 35-binary multi-process routing)

| Task group | Standalone binary started |
| --- | --- |
| `PrintScreen`, `ActiveWindow`, `CustomWindow`, `ActiveMonitor`, `RectangleRegion`, `RectangleTransparent`, `CustomRegion`, `LastRegion` | `capture --job` |
| `AutoCapture`, `StartAutoCapture` | `capture --auto` |
| `ScrollingCapture` | `scrolling-capture` |
| `ScreenRecorder*` / `ScreenRecorderGIF*` | `screen-recorder record` with `--pick`, `--active-window` or `--last` (and `--gif` for GIF modes), or `--stop`, `--pause`, `--abort`. A toast names the saved file or the error |
| `PinToScreen*` | `pin-to-screen` (`--clipboard`, `--close-all`) |
| `FileUpload`, `FolderUpload`, `ClipboardUpload*`, `UploadText`, `UploadURL`, `DragDropUpload` | `uploader` (img.fish & Amazon S3) |
| Remote storage browser (via Tools Hub) | `remote-browser` (Amazon S3) |
| `ImageEditor`, `ImageBeautifier` | `image-editor` |
| `PhotoEditor` | `photo-editor` |
| `VideoEditor`, `VideoTrimmer` | `video-editor` |
| `AudioEditor` | `audio-editor` |
| `ImageEffects`, `ImageViewer`, `BackgroundRemover`, `ImageComparer` | `image-effects`, `image-viewer`, `background-remover`, `image-comparer` |
| `IconConverter`, `ImageCombiner`, `ImageSplitter`, `ImageResizer`, `ImageConverter`, `ImageWatermark`, `ImageThumbnailer` | `image-tools` |
| `VideoConverter`, `VideoThumbnailer`, `AnimatedGifTrimmer` | `video-tools`, `gif-tools` |
| `AnalyzeImage`, `OCR`, `QRCode*`, `HashCheck`, `Metadata`, `StripMetadata`, `IndexFolder` | `analyze-image`, `ocr --region`, `qr-code` (`--scan-screen`, `--scan-region`), `hash-checker`, `metadata`, `folder-indexer` |
| `OpenHistory`, `OpenImageHistory` | `history` |
| `ColorPicker`, `ScreenColorPicker`, `Ruler`, `ClassicRuler`, `MouseHighlighter`, `ClipboardViewer`, `BorderlessWindow`, `ActiveWindow*`, `InspectWindow`, `NetworkMonitor`, `MonitorTest` | `color-picker`, `ruler`, `mouse-highlighter`, `clipboard-viewer`, `window-tools`, `network-monitor`, `monitor-test` |
| `OpenMainWindow`, `DisableHotkeys`, `OpenScreenshotsFolder`, `ExitShareX` | handled in-process by `sharex` |
| `PixelEditor` (retired in Canary/GPUI), `ShortenURL` (outside img.fish + S3 scope), unknown future jobs | kept in `HotkeysConfig.json`, never bound |

After-Capture pipeline switches (`AfterCaptureOpenEditor`, `AfterCaptureUpload` in `state.json`) automatically chain `image-editor <file>` and/or a headless background `uploader --job` (`UploadFile`) when a capture finishes, copying the returned URL straight to the clipboard without opening the Uploader window. A file path that starts with a dash is never passed on. An always-visible left launch sidebar (Capture, History & Upload, Editors, popular Tools, and `All Tools (31)...`), a direct `History` button in the title bar, and the categorized, searchable **Tools** tab launch any of the 31 interactive standalone binaries with one click.

Tools are looked for next to `sharex` itself, then in the tools folder set in the window, and are
started directly, never through a shell. A capture request is
`{ "Contract": 1, "Action": A }`, with `A` one of `Region`, `FullScreen`, `ActiveMonitor`,
`ActiveWindow`, `CustomWindow`, `CustomRegion`, `LastRegion`; the answer is the one in
`capture.md`. While a capture runs, further capture keys are ignored and the window says so. A desktop notification
(`notify-send`) shows the file name or the error; a cancelled capture shows nothing. On Windows only
the window's status line says it.

Screenshots folder: `ShareX/Screenshots` in the documents folder, the capture tool's default.

## Defaults

Canary's: Ctrl+Print region, Print whole screen, Alt+Print active window, Shift+Print screen
recording, Ctrl+Shift+Print GIF recording. All five are bound; the two recorder entries start `screen-recorder`.

## Job mode

```
{ "Contract": 1, "Action": "List" }
{ "Contract": 1, "Ok": true, "Action": "List", "Running": bool, "Enabled": bool,
  "Hotkeys": [ { "Id", "Key", "Job", "Name", "State", "Reason" } ] }

{ "Contract": 1, "Action": "Run", "Job": "RectangleRegion" }
```

`State` is `registered`, `not-registered`, `failed`, `not-set`, `not-built`, `off` or
`unsupported`, worked out from the settings and Hyprland's binding list. `Run` of a capture task
answers as `capture.md` does, with `Action` set to the capture action. Opening a tool answers
`{ "Contract": 1, "Ok": true, "Action": "Run", "Job" }`. OpenMainWindow, DisableHotkeys and
ExitShareX are sent to the running program. Failures are
`{ "Contract": 1, "Ok": false, "Error": { "Code", "Message" } }` with `bad-request`,
`unsupported-contract`, `not-running`, `not-built`, `no-tool` or `io-error`.

## Keys on X11 and other Wayland desktops

- **X11:** Keys are grabbed on the root window via `xcb_grab_key` across CapsLock/NumLock masks
  (Blood fork patch #29). Keys held by another program fail with `XCB_ACCESS` and are never stolen.
- **Wayland outside Hyprland (GNOME, KDE, etc.):** Registers shortcuts through the D-Bus desktop
  portal `org.freedesktop.portal.GlobalShortcuts` (`CreateSession` / `BindShortcuts` / `Activated`,
  Blood fork patch #29).
- **Manual fallback:** Only if none of Hyprland, Windows, X11, or the GlobalShortcuts portal is
  available does the window show the manual CLI command to bind in the desktop's keyboard settings.

## System Tray, Window Raise, and Notifications

- **Tray icon & menu (Blood fork patch #26):** Linux registers `org.kde.StatusNotifierItem` and
  `com.canonical.dbusmenu` over D-Bus; Windows uses `Shell_NotifyIconW` (`NOTIFYICON_VERSION_4`)
  with a popup menu and `TaskbarCreated` recovery. Left-click raises the main window; the menu
  offers Capture Region/Fullscreen/Window, Screen Recorder, History, Image Editor, Uploader, OCR,
  Color Picker, All Tools..., Quick Task Menu, Actions Toolbar, Hotkeys toggle, Auto-Upload toggle,
  Open Screenshots Folder, Open ShareX, and Exit ShareX.
- **Tray icon art:** Linux sends the ShareX Blood logo (`sharex.png` next to the program, else
  `docs/assets/ShareX_Logo.png`) scaled to 64x64 by `pkg/app_assets`. From an update slot it is read
  from the portable folder or from beside `sharex-launcher`. A plain four-colour ring stands
  in when the file is missing or unreadable. Windows passes no pixels and shows icon 1 of
  `sharex.exe` (`docs/assets/ShareX.ico`). The tray host has no macOS implementation; `ShareX.app`
  carries `ShareX.icns`, encoded from the same logo.
- **Raising an already visible window (Blood fork patch #27):** Launching `sharex` a second time,
  triggering `OpenMainWindow`, or activating the tray icon shows and raises the window even when it
  is already visible or minimized (Wayland `xdg-activation-v1`, X11 `_NET_ACTIVE_WINDOW` + stack
  above, Windows `SW_RESTORE` + foreground focus).
- **Toast notifications (Blood fork patch #28):** Uses `ui.notify_desktop` (native Windows 10/11
  `Shell_NotifyIconW` `NIF_INFO` toast reusing the live tray icon, Linux D-Bus
  `org.freedesktop.Notifications` with `notify-send` fallback) plus an actionable in-window Toast
  banner card (Copy Link, Open File, Dismiss, configurable duration).

## Shell Features (Canary Parity)

- **Per-hotkey Task Settings editor:** Every hotkey row supports editing `Description`,
  `UseDefaultAfterCaptureJob` + `AfterCaptureJob`, `UseDefaultAfterUploadJob` + `AfterUploadJob`,
  and `OverrideScreenshotsFolder` + `ScreenshotsFolder` inside `HotkeysConfig.json` while keeping
  every unknown Canary field intact.
- **After-Capture & After-Upload pipeline:** Preserves silent background `uploader --job`
  (`UploadFile`, img.fish & Amazon S3 only) with direct clipboard link copy (`6d95df1`), plus
  Quick Task Menu trigger, Image Editor launch, Copy File Path, Open URL, and per-hotkey overrides.
- **Quick Task Menu & Actions Toolbar:** Visible Quick Task Menu panel on the latest capture
  (Upload, Image Editor, Photo Editor, Image Effects, OCR, Analyze Image, Pin to Screen, History,
  Copy Path, Open Folder) and toggleable Actions Toolbar strip (`ToggleActionsToolbar` /
  `ToggleTrayMenu` hotkeys & tray) with one-click Capture, Record, History, Upload, Editor, OCR,
  Color Picker, and All Tools buttons.
- **Watch Folders:** Persisted `WatchFolderList` with Canary wildcard filtering (`*`, `?`, `*.*`),
  optional subdirectories, optional move-to-screenshots, and 2-poll size stability before feeding
  new files into the After-Capture / silent upload pipeline.
- **Debug Log:** Ring-buffered viewer (filter, copy, clear, open log file) appending timestamped
  single-line entries (stripping CR/LF and URL query strings) to `Logs/ShareX-Log-YYYY-MM.txt`
  inside the settings folder.
- **Online A/B updater (`contracts/sharex-updater.md`):** On Windows and Linux user installs,
  checks GitHub Releases of `ShareX/ShareX-Blood` 15 seconds after start, every 5 hours, and on
  demand via `sharex --update-worker` (also accessible through `--job` `CheckUpdate` and
  `UpdateStatus`). Honors `AutoCheckUpdate`, `DisableUpdateCheck`, `DisableSelfUpdate`,
  `UpdateChannel`, `UpdateProxyUrl`, and GitHub rate limits, downloads over maintained HTTPS
  (`libcurl`/WinHTTP), preflights A/B slots before download and again under `state.lock`, validates
  schema-1 manifest, size, and SHA-256, unpacks safely, commits `slots.json` under `state.lock`, and
  surfaces **Restart to Update...** without unexpected modal popups.
  - **5-second startup health confirmation & self-pending suppression:** When booted by
    `sharex-launcher` on a pending slot (`SHAREX_PRIMARY_BOOT=1` with pending env vars), `sharex`
    arms a 5-second health timer (polling at 500 ms only while armed, zero idle timer overhead
    afterwards). While booting a pending slot matching the running slot/version (or when
    `update-status.json`'s `target_version` is not strictly newer than `sharex.VERSION`), the UI
    suppresses `update_restart_ready` so no false **Restart to Update...** pill appears. After 5
    seconds, `sharex` promotes the slot via `SlotStore.confirm_healthy`, clears stale
    `update-status.json` entries (writing `.UpToDate` for the running version), and refreshes UI and
    tray state.
  - **Header bar, tray menu, and Update modal:**
    - When staged (`update_restart_ready`): burgundy header pill **Restart to Update...** and tray
      top item **Restart to Update...**. Clicking either triggers `restart_to_update` directly (it
      does not open the Update modal).
    - When available (notify-only or staging failed, not staged, newer version): secondary header
      pill **Update available** and tray top item **New version available...**.
    - The in-window Blood Sheet Update modal opens when clicking **Update available** (header pill)
      or **New version available...** (tray), or when a manual check / visible transition finds
      `.Available` (notify-only or staging failed); it does not auto-open on `.Staged`. The modal
      (scrim blocks background clicks; `Escape` and **Close** dismiss) shows current vs latest
      version, scrollable release notes, a red-tinted `Reason: <staging_error>` notice when
      automatic staging fell back to manual download, and visible actions: **Restart to Update...**
      + **Open release page** + **Close** (staged), **Open release page** + **Close** (notify-only),
      or **Retry** (`--force-retry`) + **Open release page** + **Close** (staging failed).
      **Open release page** enforces `https://`.
  - **Cross-process restart:** `--restart-to-update` forwards via `pkg/instance` single-instance
    IPC to the running `sharex` window, which guards against duplicate triggers, confirms a genuine
    newer staged slot is pending (no-oping otherwise), spawns `sharex-launcher -restart-after <pid>`,
    and exits cleanly.
  - **About window:** Displays live update status with clickable **Restart to Update...**,
    `Reason: <staging_error>` + **Retry** (`--force-retry`), and **Release**.
- **Background A/B update UI (local feed):** Also retains local-folder `slots.json` inspection,
  checks a local release folder's `sharex-release.json`, enforces `lstat` non-symlink checks, a
  256 MiB payload size cap, pending-slot and `SHAREX_ACTIVE_SLOT` guards, verifies payload SHA-256,
  stages into the inactive `slot_a`/`slot_b` with mode `0755` on POSIX without touching the active
  slot, preserves `active_exe_rel_path`/`exe_rel_path`, and supports clearing pending slots. Never
  downloads from or publishes to remote servers.

## Intentional differences

- Settings, Hotkeys, Tools/Pipeline, Watch Folders, Debug Log, and Local A/B Update UI live in tabs
  of the single Blood Sheet window rather than separate WinForms dialogs.
- Keys that the window toolkit does not deliver (Print Screen, Pause, Scroll Lock, Insert, Menu,
  F13 to F24, number pad, media keys) are chosen from a list instead of pressed.
- While a key is being recorded, our own bindings are removed so the press reaches the window.
- A key another program holds is never taken over.
- Upload destinations are restricted to `img.fish` and Amazon S3 by project policy.

## Not here yet

- Linux AppImage self-swap, macOS `.app` bundle self-swap, and release manifest signing (deferred
  while awaiting Microsoft approval for ShareX Team signing; online A/B updater matches ShareX
  Canary's trust model).

# sharex: the main multi-process shell

The main orchestrator for ShareX Blood's 35-binary multi-process architecture: global hotkeys, After-Capture pipeline, single-instance trigger receiver, and direct launcher for every standalone ShareX Blood tool.
Behaviour reference: ShareX Canary.

## Modes

| Command | What it does |
| --- | --- |
| `sharex` | Starts the program and shows the window. A second start shows the running window. |
| `sharex --background` | Starts with the window hidden. |
| `sharex --hotkey ID` | Used by the key bindings. Hands the ID to the running program and exits. No window, no graphics. Unknown IDs do nothing. |
| `sharex --job` | One JSON request on standard input, one answer on standard output. |
| `sharex --help`, `--version` | `sharex 0.1.0 contract 1` |

`--folder PATH` may precede any of them and names another settings folder (used by the key
bindings, so that a binding reaches the program that made it). Exit codes: 0 done, 1 failed, 2 bad
use.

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
- `state.json`: `{ "HotkeysDisabled": bool, "ToolsFolder": string }`. Other fields are kept. A file
  that cannot be read is reported and never overwritten.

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
| `ScreenRecorder*` / `ScreenRecorderGIF*` | `screen-recorder` (`--gif` for GIF modes) |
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

After-Capture pipeline switches (`AfterCaptureOpenEditor`, `AfterCaptureUpload` in `state.json`) automatically chain `image-editor <file>` and/or a headless background `uploader --job` (`UploadFile`) when a capture finishes, copying the returned URL straight to the clipboard without opening the Uploader window. A file path that starts with a dash is never passed on. The **Tools & Pipeline** tab launches any of the 31 interactive standalone binaries with one click.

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

## Parity with ShareX

Hotkey list with add, remove, duplicate, move up and down, reset to defaults, one switch for all
hotkeys, setting a key by pressing it, task chosen by name from the same groups, registration
state per key, and the settings file.

## Intentional differences

- The window lists all hotkeys with their state; there is no separate settings dialog.
- Keys that the window toolkit does not deliver (Print Screen, Pause, Scroll Lock, Insert, Menu,
  F13 to F24, number pad, media keys) are chosen from a list instead of pressed.
- While a key is being recorded, our own bindings are removed so the press reaches the window.
- A key another program holds is never taken over.

## Not here yet

Tray icon, per-workflow custom task settings editing, hotkeys outside Hyprland and Windows
(needs desktop portal shortcuts or X11 key grabs), desktop notifications on Windows, and raising an
already visible window.

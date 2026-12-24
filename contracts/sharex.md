# sharex: the main program (milestone 1)

This milestone is global hotkeys that start the capture tool and the other finished tools.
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

`$XDG_DATA_HOME/sharex-blood/sharex` (else `~/.local/share/sharex-blood/sharex`). The folder also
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

On other desktops the window says that hotkeys are not supported there yet and shows the command to
bind by hand in the desktop's settings.

## Tasks

| Task | What runs |
| --- | --- |
| PrintScreen, ActiveWindow, CustomWindow, ActiveMonitor, RectangleRegion, CustomRegion, LastRegion | `capture --job` |
| ColorPicker, QRCode, HashCheck, Metadata, IndexFolder, OpenHistory, ClipboardViewer, MonitorTest, NetworkMonitor | the tool's own window |
| OpenMainWindow, DisableHotkeys, OpenScreenshotsFolder, ExitShareX | this program |
| everything else | "not built yet"; kept, shown dimmed, never bound |

Tools are looked for next to `sharex` itself, then in the tools folder set in the window, and are
started directly, never through a shell. A capture request is
`{ "Contract": 1, "Action": A }`, with `A` one of `Region`, `FullScreen`, `ActiveMonitor`,
`ActiveWindow`, `CustomWindow`, `CustomRegion`, `LastRegion`; the answer is the one in
`capture.md`. While a capture runs, further capture keys are ignored. A desktop notification
(`notify-send`) shows the file name or the error; a cancelled capture shows nothing.

Screenshots folder: `ShareX/Screenshots` in the documents folder, the capture tool's default.

## Defaults

Canary's: Ctrl+Print region, Print whole screen, Alt+Print active window, Shift+Print screen
recording, Ctrl+Shift+Print GIF recording. The two recorder entries are kept and not bound.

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

Tray icon, uploads, workflows with their own settings, after-capture tasks, task settings editing,
every task marked "not built yet", hotkeys outside Hyprland (needs desktop portal shortcuts, X11
key grabs, or Windows `RegisterHotKey` in the Blood fork), and raising an already visible window.

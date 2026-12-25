# Window tools contract 1

`window-tools` holds ShareX's three window utilities in one standalone Blood Sheet program: **Inspect Window** (list, pick and inspect open windows and their properties), **TopMost & Opacity** (toggle always-on-top and window opacity), and **Borderless Window** (strip and restore window borders and size to monitor; Windows-native, with Hyprland fullscreen/floating support noted below). It runs without ShareX and exposes CLI and `--job` JSON modes.

Reference: ShareX Canary (`crates/sharex-tools/src/inspect_window.rs`, `crates/sharex-tools/src/borderless_window.rs`, `crates/sharex-tools/src/sys/inspect_window/*.rs`) and ShareX-GPUI (`crates/sharex-app/src/inspect_window.rs`). Canary wins where they differ.

## Started with

| Started with | What it does |
|---|---|
| No arguments, or `--inspect` | Opens the standalone Window Tools window on Inspect Window |
| `--borderless` | Opens the standalone Window Tools window focused on Borderless Window |
| `list` | Lists visible top-level windows with handle, title, class and process name |
| `active` | Prints properties of the currently active window |
| `inspect TARGET` | Inspects the window matching `TARGET` (hex/decimal handle or title substring) |
| `topmost TARGET on\|off\|toggle` | Sets or toggles Always on top for `TARGET` |
| `opacity TARGET PERCENT` | Sets window opacity (`10..=100`, converted via Canary's round-ties-even alpha) |
| `borderless TARGET [--working-area]` | Toggles borderless mode for `TARGET` (Windows Win32 styles, or Hyprland fullscreen state) |
| `styles VALUE` | Formats a Win32 `WindowStyles` bitmask (`0x...` or decimal) using exact ShareX/.NET `[Flags]` rules |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `window-tools 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

Exit codes: `0` done, `1` failed (e.g. window not found, desktop backend unavailable), `2` bad arguments or bad job request. Diagnostics go to stderr.

## Rules

**Formatting parity with ShareX Canary (`inspect_window.rs`).**
- `format_handle(h)`: `"0x%08X"` uppercase hex padded to at least 8 digits (e.g. `0x00001A2B`, `0x123456789`).
- `display_name(title, process_name)`: `"<title>  \u{2014}  <process>"` when `process_name` is non-empty, else `title`. (Data format matching Canary's exact list display.)
- `format_rectangle(r)`: empty string when `r` is empty (`0, 0, 0, 0`), else `"X: {x}  Y: {y}  |  Width: {w}  Height: {h}"`.
- `format_window_styles(value)`: exact .NET 11 `[Flags]` table and decomposition from Canary (`WINDOW_STYLES`), one flag per line, falling back to decimal when uncovered bits remain.
- `opacity_percent(alpha)` and `opacity_alpha(percent)`: clamped to `10..=100`, rounded halves to even (`round_ties_even`: `10% -> 26`, `30% -> 76`, `50% -> 128`, `100% -> 255`).
- `covers_monitor(class, window, monitor)`: excludes desktop windows `Progman` and `WorkerW` (ASCII case-insensitive).
- `clipboard_text(properties)`: each property's name and value on two lines, separated by a blank line (`"\n\n"`).

**Borderless Window parity (`borderless_window.rs`).**
- `REMOVED_STYLE = 0x00CD_0000` (`WS_CAPTION | WS_MAXIMIZEBOX | WS_SYSMENU | WS_THICKFRAME`).
- `REMOVED_EX_STYLE = 0x0002_0201` (`WS_EX_CLIENTEDGE | WS_EX_DLGMODALFRAME | WS_EX_STATICEDGE`).
- Restores minimized windows before toggling; first toggle saves `(rect, style, ex_style)` and strips styles + moves/sizes to monitor bounds or working area; second toggle restores saved styles and rectangle.

**Platform backends (what actually works today).**
- **Linux Hyprland (Wayland):** reads `j/clients` and `j/activewindow` directly from `$XDG_RUNTIME_DIR/hypr/$HYPRLAND_INSTANCE_SIGNATURE/.socket.sock`, resolves process name from `/proc/<pid>/comm` and executable path from `read_link("/proc/<pid>/exe")` (falling back to `/proc/<pid>/cmdline`), toggles Always on top (`pin` via Hyprland IPC for floating windows; floats first if needed), sets opacity (`setprop address:<addr> alpha <v> lock`), and toggles borderless fullscreen (`focuswindow` checked for `"ok"` before `fullscreen 0`). Because Hyprland `j/clients` does not report window opacity, the UI remembers the last opacity it set per window handle across refreshes.
- **Linux X11:** not implemented yet. `pkg/ui` and `window-tools` do not yet expose X11 window-list, `_NET_WM_STATE_ABOVE`, or `_NET_WM_WINDOW_OPACITY` calls.
- **Other Wayland compositors:** window listing is empty and the window states clearly that this compositor does not expose other applications' windows.
- **Windows:** Borderless Window is Windows-only for Win32 style stripping (`WS_CAPTION` / `WS_THICKFRAME` etc.); the pure state machine is implemented and unit-tested, while live Win32 window enumeration, style mutation, and `--working-area` monitor clamping are not wired yet (needs Win32 window-enum/style calls).
- **macOS:** not implemented yet.

## Feature parity

| Feature | Reference | Status in `window-tools` 0.1.0 |
|---|---|---|
| List visible top-level windows sorted by title | Canary, GPUI | Done on Hyprland (scrollable, no 12-item cap); X11/Windows not implemented |
| Pick window on screen (overlay / cursor target) | Canary, GPUI | Not implemented (use the window list or `Active` button; no overlay picker exists) |
| Window properties (handle, title, class, process, exe, PID, rects, styles/states) | Canary, GPUI | Done on Hyprland (scrollable properties pane); X11/Windows not implemented |
| Copy all properties to clipboard in Canary format | Canary, GPUI | Done |
| Refresh inspected window | Canary, GPUI | Done (preserves last opacity set by UI) |
| Toggle Always on top (TopMost) | Canary, GPUI | Done on Hyprland (`pin`); X11/Windows not implemented |
| Adjust window Opacity (10% to 100%, step 10%) | Canary, GPUI | Done on Hyprland (`setprop alpha`); X11/Windows not implemented |
| Borderless Window state machine & toggle | Canary | Core state machine done; Hyprland `fullscreen 0` toggle done (`focuswindow` checked); Win32 style strip and `--working-area` not wired yet |
| Standalone Blood Sheet window (Dark & Light) | New | Done |
| CLI (`list`, `active`, `inspect`, `topmost`, `opacity`, `borderless`, `styles`) and `--job` | New | Done (`--working-area` accepted, ignored on Hyprland) |

## Window

960 x 650 points, minimum 740 x 540. Left column: searchable/refreshable window list + target summary + Window settings (Always on top switch, Opacity `-` / `+` 10%..100%, Borderless toggle). Right column: Window information properties table with `Copy all` and `Refresh`.

Theme is persisted in `$XDG_DATA_HOME/sharex-blood/window-tools/state.json`. Damaged settings are reported and left untouched.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused.

| Action | Fields |
|---|---|
| `List` | none |
| `Active` | none |
| `Inspect` | `Target` (handle or title) |
| `SetTopMost` | `Target`, `TopMost` (bool) |
| `SetOpacity` | `Target`, `Percent` (10..100) |
| `ToggleBorderless` | `Target`, `WorkingArea` (bool, default false) |
| `FormatStyles` | `Value` (u32) |
| `Open` | `Borderless` (bool, default false) |

Error codes: `bad-request`, `unsupported-contract`, `not-found`, `unsupported`, `io-error`, `open-failed`.

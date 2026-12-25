# Window tools contract 1

`window-tools` holds ShareX's three window utilities in one standalone Blood Sheet program: **Inspect Window** (list, pick on screen and inspect open windows and their properties), **TopMost & Opacity** (toggle always-on-top and window opacity), and **Borderless Window** (strip and restore Win32 window borders and size to monitor or working area on Windows; fullscreen toggle on Hyprland). It runs without ShareX and exposes CLI and `--job` JSON modes.

Reference: ShareX Canary (`crates/sharex-tools/src/inspect_window.rs`, `crates/sharex-tools/src/borderless_window.rs`, `crates/sharex-tools/src/sys/inspect_window/*.rs`) and ShareX-GPUI (`crates/sharex-app/src/inspect_window.rs`). Canary wins where they differ.

## Started with

| Started with | What it does |
|---|---|
| No arguments, or `--inspect` | Opens the standalone Window Tools window on Inspect Window |
| `--borderless` | Opens the standalone Window Tools window focused on Borderless Window |
| `list` | Lists visible top-level windows with handle, title, class and process name (exit `1` on unsupported desktops) |
| `active` | Prints properties of the currently active window |
| `pick` | Opens the frozen-screen window picker overlay and prints the picked window's properties |
| `inspect TARGET` | Inspects the window matching `TARGET` (hex/decimal handle or title substring) |
| `topmost TARGET on\|off\|toggle` | Sets or toggles Always on top for `TARGET` |
| `opacity TARGET PERCENT` | Sets window opacity (`10..=100`, converted via Canary's round-ties-even alpha) |
| `borderless TARGET [--working-area]` | Toggles borderless mode for `TARGET` (Windows Win32 styles with persisted restore state, or Hyprland fullscreen state) |
| `styles VALUE` | Formats a Win32 `WindowStyles` bitmask (`0x...` or decimal) using exact ShareX/.NET `[Flags]` rules |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `window-tools 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

Exit codes: `0` done, `1` failed (e.g. window not found, desktop backend unavailable, pick cancelled), `2` bad arguments or bad job request. Diagnostics go to stderr.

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
- Restores minimized windows before toggling; first toggle saves `(rect, style, ex_style)` into `borderless.json` (shared between GUI and CLI) and strips styles + moves/sizes to monitor bounds or working area (`--working-area`); second toggle restores saved styles and rectangle.
- Known minor offset on Windows restore: `DWMWA_EXTENDED_FRAME_BOUNDS` excludes the 7 px invisible DWM resize shadow while `SetWindowPos` includes it, so a restored window can sit ~7 px inset from its original shadow edge.

**Platform backends (what actually works today).**
- **Windows (`win32_windows.c`, `user32`/`gdi32`/`dwmapi`):** enumerates visible non-cloaked top-level windows (`EnumWindows`, excludes `Progman`/`Button`), active window (`GetForegroundWindow`), properties (DWM frame bounds, client rect, exact `.NET 11` styles/ex-styles, PID, process stem and exe filename), Always on top (`SetWindowPos` `HWND_TOPMOST`/`HWND_NOTOPMOST`), opacity (`WS_EX_LAYERED` + `LWA_ALPHA`, cleared at 255), Borderless style strip/restore with `--working-area` (`rcWork` vs `rcMonitor`), and frozen-screen window picker overlay (`cover` windows via `ui.read_screen()`, hit-testing `EnumWindows` front-to-back order separately from the alphabetically sorted list pane).
- **Linux Hyprland (Wayland):** reads `j/clients` and `j/activewindow` directly from `$XDG_RUNTIME_DIR/hypr/$HYPRLAND_INSTANCE_SIGNATURE/.socket.sock`, resolves process name from `/proc/<pid>/comm` and executable path from `read_link("/proc/<pid>/exe")` (falling back to `/proc/<pid>/cmdline`), toggles Always on top (`hl.dsp.window.float` with `action = "enable"` and `hl.dsp.window.pin` with `action = "enable"`/`"disable"`, classic fallback), sets opacity (`hl.dsp.window.set_prop` with `prop = "opacity"` and `prop = "opacity_override"`, classic fallback), toggles borderless fullscreen (`focuswindow` checked for `"ok"` before `fullscreen 0`), and provides frozen-screen window picking (hit-testing only active/special workspace plus pinned windows, ordered front-to-back by pinned, floating/special, then `focusHistoryID`, while the list pane stays alphabetically sorted). Because Hyprland `j/clients` does not report window opacity, the UI remembers the last opacity it set per window handle across refreshes.
- **Linux X11 (`x11_linux.c`, `-lX11`):** active when `WAYLAND_DISPLAY` is unset/empty. Reads `_NET_CLIENT_LIST_STACKING` (fallback `_NET_CLIENT_LIST`), `_NET_ACTIVE_WINDOW`, `_NET_WM_NAME` (fallback `WM_NAME`), `WM_CLASS`, `_NET_WM_PID` (local hostname checked via `WM_CLIENT_MACHINE`), `/proc/<pid>/{comm,exe}`, `_NET_FRAME_EXTENTS`, `_NET_WM_WINDOW_TYPE` (skips `_DESKTOP` and `_DOCK`), `_NET_WM_STATE` (`_NET_WM_STATE_ABOVE`), and `_NET_WM_WINDOW_OPACITY` (skipping `None` atoms and guarding `XGetAtomName` with an X error handler). Sets Always on top via `_NET_WM_STATE` client message (polls up to 50 ms) and opacity via `_NET_WM_WINDOW_OPACITY` (deleted at 255). Window picking hit-tests the reversed stacking order separately from the alphabetically sorted list pane. Borderless style stripping returns exit `1` (Windows-only).
- **Other Wayland compositors / macOS:** `list` and `--job List` return exit `1` with `unsupported` (never an empty `Ok` list).

## Feature parity

| Feature | Reference | Status in `window-tools` 0.1.0 |
|---|---|---|
| List visible top-level windows sorted by title | Canary, GPUI | Done and verified live on Hyprland, X11 (`Xvfb`), and Windows ARM64 (exit `1` on unsupported desktops) |
| Pick window on screen (overlay / cursor target) | Canary, GPUI | Done via frozen-screen `cover` overlay (`Pick` button, `window-tools pick`, `--job Pick`); UI button verified in dark/light, live overlay click not yet exercised on Windows |
| Window properties (handle, title, class, process, exe, PID, rects, styles/states) | Canary, GPUI | Done and verified live on Hyprland, X11 (`Xvfb`), and Windows ARM64 |
| Copy all properties to clipboard in Canary format | Canary, GPUI | Done |
| Refresh inspected window | Canary, GPUI | Done (preserves last opacity set by UI on Hyprland) |
| Toggle Always on top (TopMost) | Canary, GPUI | Done and verified live on Hyprland 0.57.2 (`float`/`pin` `action = "enable"`/`"disable"`), X11 (`Xvfb`), and Windows ARM64 |
| Adjust window Opacity (10% to 100%, step 10%) | Canary, GPUI | Done and verified live on Hyprland 0.57.2 (`opacity` + `opacity_override`), X11 (`Xvfb`), and Windows ARM64 |
| Borderless Window (strip styles, restore, `--working-area`) | Canary | Done and verified live on Windows ARM64 (persisted `borderless.json`, `--working-area` and restore verified); Hyprland uses fullscreen toggle; X11 exits `1` |
| Standalone Blood Sheet window (Dark & Light) | New | Done (seen in dark and light on isolated screen) |
| CLI (`list`, `active`, `pick`, `inspect`, `topmost`, `opacity`, `borderless`, `styles`) and `--job` | New | Done |

## Window

960 x 650 points, minimum 740 x 540. Left column: scrollable window list with `Pick`, `Active`, and `Reload` buttons + target summary + Window settings (Always on top toggle, Opacity `-` / `+` 10%..100%, `Use working area` toggle on Windows, Borderless toggle). Right column: scrollable Window information properties table with `Copy all` and `Refresh`.

Settings and state paths:
- **Windows:** `%LOCALAPPDATA%\sharex-blood\window-tools\{state.json,borderless.json}` (fallback `%APPDATA%`, then `%USERPROFILE%\AppData\Local`).
- **POSIX:** `$XDG_DATA_HOME/sharex-blood/window-tools/{state.json,borderless.json}` (fallback `$HOME/.local/share`).

Damaged `state.json` is reported and left untouched.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused.

| Action | Fields |
|---|---|
| `List` | none |
| `Active` | none |
| `Pick` | none |
| `Inspect` | `Target` (handle or title) |
| `SetTopMost` | `Target`, `TopMost` (bool) |
| `SetOpacity` | `Target`, `Percent` (10..100) |
| `ToggleBorderless` | `Target`, `WorkingArea` (bool, default false) |
| `FormatStyles` | `Value` (u32) |
| `Open` | `Borderless` (bool, default false) |

Error codes: `bad-request`, `unsupported-contract`, `not-found`, `unsupported`, `cancelled`, `screen-unavailable`, `io-error`, `open-failed`.

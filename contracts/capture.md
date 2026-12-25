# Capture contract 1

`capture` takes pictures of the screen. It needs no running ShareX. Milestone 2 covers **region**, **full screen**, **active monitor**, **active window**, **custom window**, **last region**, **custom region**, **delay**, and **auto capture**. Remaining items are listed under "Not here yet".

Reference: ShareX Canary `eeed78a2729cb8668c70b5257b222263434f28da` (`crates/sharex-nsh-region`, `crates/sharex-capture`, `crates/sharex-nsh-app/src/store.rs`, `crates/sharex-nsh-app/src/tool_screen_tools.rs`, `crates/sharex-core/src/settings/task.rs`).

| Started with | What it does |
|---|---|
| No arguments | Opens its Blood Sheet window: visible buttons for every capture mode, delay, custom window picker, custom region fields + `Pick`, auto capture, options, and the last capture with `Copy` and `Save` |
| `--region` | Freezes the screen, lets the person pick a region, saves `LastRegion`, copies and saves the picture as the window is set to, and prints the saved path |
| `--full-screen` | Captures every display into one picture (reusing `core/cut.blood`, sharpest scale wins, transparent gaps) |
| `--active-monitor` | Captures the display with the pointer, or the focused display when the desktop does not report the pointer |
| `--active-window` | Captures the focused window on Hyprland. Fails with `no-target` (exit `1`) when the desktop cannot report it; never captures something else |
| `--custom-window TITLE` | Captures the visible window matching `TITLE` (exact match first, then ASCII case-insensitive substring) without focusing it or switching workspaces |
| `--custom-region X,Y,W,H` | Captures the integer logical desktop rectangle `X,Y,W,H` (`W > 0`, `H > 0`) |
| `--last-region` | Repeats the saved `LastRegion` on the same place of the desktop. If none is saved yet, opens region picking (matching Canary) |
| `--auto` | Repeats full screen (default), `--custom-region`, or `--last-region` at the saved interval (`AutoCaptureInterval`, default `60` s, minimum `1` s) until interrupted |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `capture 0.1.0 contract 1` |

Started from a hotkey (any mode flag or `--job`), `capture` never shows its main window, never takes focus, and never changes the active window before reading the screen (interactive picking opens covers only for `--region`, or `--last-region` when none is saved yet).

Diagnostics and error messages go to stderr.

## How a region capture works

1. Every display is read once, through the compositor. The window hides itself first.
2. Each display is covered with its own frozen picture, so menus, videos and hover effects hold still.
3. The person picks on the frozen pictures.
4. The region is cut out of the pictures of step 1. The covers are never photographed, so nothing of them can end up in a capture.

On one display the pixels are copied exactly as they were read. A region (or full screen) over displays of different scales is drawn at the sharpest of them: that display stays exact and the others are enlarged. What no display covers is transparent.

## Command line

| Flag | Meaning |
|---|---|
| `--out FILE` | Save the PNG as `FILE` only; `-` writes it to stdout. The clipboard is left alone unless `--copy` is given too. Cannot be combined with `--auto` |
| `--copy`, `--no-copy` | Copy the picture or not. Copying from the command line needs `wl-copy`, because on Wayland a clipboard entry ends with the program that owns it. It gives up after 5 seconds |
| `--shape NAME` | Start region picking with `rectangle`, `ellipse` or `freehand`. The saved shape stays as it is |
| `--delay SECONDS` | Wait `SECONDS` (finite, `>= 0`) before reading the screen. Overrides saved `ScreenshotDelay` for this run |
| `--custom-window TITLE` | Title for custom window capture |
| `--custom-region X,Y,W,H` | Logical desktop rectangle for custom region capture |
| `-h`, `--help` | Show help |
| `-V`, `--version` | Print the version line |

Flags may appear in any order. Only one capture mode flag may be passed (`--auto` may be paired with `--full-screen`, `--custom-region`, or `--last-region`).

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | Cancelled, nothing to capture (`no-target`), the screen could not be read, or the picture could not be saved or copied |
| 2 | Bad arguments (also one that is not valid UTF-8 text) or bad job request |

Without `--out`, a capture is saved as `ShareX/Screenshots/%Y-%m/%Y%m%dT%H%M_` plus ten random characters and `.png` in the documents folder. A name that is taken gets ` (2)`, ` (3)` and so on.

## While picking

| Input | What it does |
|---|---|
| Drag | Draws a region; with `Shift` a square or a circle |
| Click | Takes the window under the pointer, or the whole display when there is none |
| Drag inside a region, or on a handle | Moves or resizes it (when a capture waits for `Enter`) |
| `Enter` | Captures the selection; with nothing selected, what a click would take |
| `Space` | Starts a region at the crosshair, and finishes it |
| Arrows, `Shift`+arrows | Move the region, or the crosshair when there is none, by 1 or 10 pixels |
| `Ctrl`+arrows | Resize the region from its bottom right corner |
| `Tab`, middle click | Next shape |
| Wheel, `Ctrl`+wheel | Size of the magnifier; how many pixels it shows |
| `W`, `M`, `S`, `H` | Windows, magnifier, several regions, hide the bar |
| `Delete`, `Backspace` | Drops the running drag, else the active region |
| Right click | Drops the running drag, else the region under the pointer, else the capture |
| `Escape` | Cancels |

Shapes, windows, magnifier, several regions, clear, capture and cancel are also buttons on the bar at the top, so nothing is hidden behind a key or a right click. The bar sits 32 pt below the top edge so it clears compositor status bars cleanly.

## Canary parity

- Rectangle, ellipse and freehand regions; both corner pixels belong to a rectangle (a drag from 100 to 300 is 201 pixels).
- A drag has to be 4 pixels long on both axes to select; up to 6 pixels on both axes counts as a click.
- Quick capture, several regions in one picture, window detection, position and color text, magnifier (150 px showing 15 pixels at first, same wheel steps), lines across the whole screen: same options, same defaults, and the same names in the settings file.
- Full screen joins all displays with transparent gaps.
- Active monitor checks the pointer first, then the focused monitor, then falls back to display 0.
- Active window captures the whole window on Hyprland and Windows (including overhang onto another monitor) and fails when there is none.
- Custom window matches exact title first, then case-insensitive substring (ASCII).
- Last region repeats the last captured region across starts and falls back to region picking when none is saved yet.
- Custom region defaults to `0, 0, 0, 0` (nothing set). In the window, the first use of the button asks for the region, saves it and captures it; later uses capture it at once. From the command line and `--job` an unset region stays an error.
- Delay defaults to `0` seconds, with live countdown and `Cancel` (or `Escape`) in the window.
- Auto capture defaults to full screen, `60` s repeat interval (minimum `1` s), hide window while capturing `true`, wait for previous capture `true`.
- The color is shown as `#RRGGBB` in capitals; everything outside the selection is darkened by 20%.
- The file name pattern and the `Screenshots` folder.

## Intentional differences from Canary

- Outside an ellipse or a freehand line the picture is transparent; between several regions too.
- A click where no window is found takes the whole display instead of nothing.
- `Enter` with nothing selected takes the highlighted window or display.
- A middle click changes the shape.
- The position text counts pixels on the display under the pointer, not over the whole desktop.
- Each display has its own cover at its own scale, also when the displays differ.
- `CustomWindow` does not focus, restore, or switch workspaces to the target window, so a hotkey capture never changes the active window. If the target window is hidden or on another workspace, it returns `no-target` (exit `1`).
- `LastRegion` is stored in exact floating-point logical desktop points so fractional scales round-trip without rounding drift.
- `CustomRegion` coordinates are logical desktop points (matching the `--job` response `X`/`Y`).
- When hiding and re-showing a floating Capture window on Hyprland, `capture` saves its floating state and pixel geometry before hiding and restores them via Hyprland IPC after re-showing.
- The magnifier's size, the shape and the switches changed while picking are kept for the next capture. The window also keeps them when cancelled; `--region` and `--last-region` fallback keep them after a finished capture.
- Options are kept in `$XDG_DATA_HOME/sharex-blood/capture/state.json` (fallback `~/.local/share/...`). Old milestone 1 files decode cleanly using milestone 2 defaults. A file that cannot be read is reported and stays as it is until an option is changed in the window itself.
- `--auto` cannot be combined with `--out` on the command line (it saves each tick to the default screenshots folder so ticks do not overwrite each other).

## Job request

```json
{ "Contract": 1, "Action": "Region", "File": "/tmp/shot.png", "Copy": false, "Shape": "Rectangle" }
```

- `Contract` is required and must be `1`.
- `Action` must be one of: `Region`, `PickRegion` (see below), `FullScreen`, `ActiveMonitor`, `ActiveWindow`, `CustomWindow`, `CustomRegion`, `LastRegion`.
- Unknown fields are rejected. Requests are at most 64 KiB.
- `File` (optional) is a full path. Without it the picture is saved as the window is set to.
- `Copy` (optional): without it the saved option counts, or `false` when `File` is given.
- `Shape` (optional): `Rectangle`, `Ellipse` or `Freehand`, for region picking runs only.
- `Delay` (optional): finite non-negative seconds, overriding saved `ScreenshotDelay` for this run.
- `Title` (optional): window title for `CustomWindow` (falls back to saved `CaptureCustomWindow`).
- `X`, `Y`, `Width`, `Height` (optional, must be supplied all together if any is given; `Width > 0`, `Height > 0`): logical desktop rectangle for `CustomRegion` (falls back to saved `CaptureCustomRegion`).

Answer, with the size in pixels and the place on the desktop in logical points:

```json
{ "Contract": 1, "Ok": true, "Action": "FullScreen", "Width": 3840, "Height": 2160, "X": 0, "Y": 0, "File": "/tmp/shot.png", "Copied": false }
```

`PickRegion` lets another tool ask where: the person picks one rectangle and no picture is made, copied, saved or remembered. It takes only `Delay`. The place and size are exact logical points, with the size in pixels a picture of them has:

```json
{ "Contract": 1, "Ok": true, "Action": "PickRegion", "X": 100.0, "Y": 80.5, "Width": 640.0, "Height": 480.0, "PixelWidth": 1280, "PixelHeight": 960 }
```

Error:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "no-target", "Message": "No active window found." } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `cancelled` | The person cancelled the capture or the permission request |
| 1 | `no-target` | No active window, no matching visible custom window, empty/off-screen custom or last region, or desktop cannot report the target |
| 1 | `denied` | The desktop refused screen reading |
| 1 | `unsupported` | This platform cannot read the screen yet |
| 1 | `screen-unavailable` | There is no display, or reading it failed |
| 1 | `encode-failed` | The picture could not be made into a PNG file |
| 1 | `io-error` | The file could not be written |
| 1 | `copy-failed` | The picture could not be copied; the message names the saved file |
| 2 | `bad-request` | Malformed request, or an unknown, missing or mistyped field |
| 2 | `unsupported-contract` | Wrong `Contract` |

## Not here yet

- **Mouse pointer in the picture:** Blood's Linux screencopy backend (`pkg/ui/linux/screen_linux.c:424`) hardcodes `overlay_cursor = 0` in `zwlr_screencopy_manager_v1_capture_output(wl->copy_mgr, 0 /* no pointer */, o->out)`, and `ui.read_screen()` takes no cursor option. Adding pointer capture requires a small Blood fork patch exposing `include_cursor` through `ui.ScreenHost` (Wayland `overlay_cursor`, plus XFixes/DXGI/CoreGraphics on other backends).
- Drawing on the picture before the capture (Canary's region editor), light and transparent region captures, and scrolling capture.
- HDR displays, custom position text, the two extra mouse buttons, a frame rate display, and capture history entries.
- On Windows: custom window, snapping to windows, and the active monitor by pointer (it takes display 0).
- Active window and custom window on non-Hyprland Wayland compositors (GNOME, KDE) and X11; they return `no-target` instead of capturing something else.
- Non-ASCII case folding in `CustomWindow` substring matching (exact match works for all UTF-8; substring folding is ASCII-only).
- On the frozen picture: resizing from the top left corner with `Alt`+arrows, ruler marks with area/perimeter/distance/angle, a full screen button, a movable toolbar, extra mouse/wheel actions, a different dim strength, and touchpad pinch zoom.
- Finding controls inside a window (`DetectControls`) and limiting region picking to the display with the pointer (`ActiveMonitorMode`).
- Copying from the command line on X11-only desktops (the window can copy there).
- `ScreenshotDelayJustOnce` (reset delay to 0 after one capture).

## Platforms

- **Linux:** the compositor's own capture protocol, the desktop portal (which may ask for permission) or X11. Active monitor pointer, active window, custom window list, window snapping, and floating-window restore use Hyprland's local control socket; on other desktops active/custom window return `no-target`.
- **Windows:** GDI, one picture per display (fork patches 23 and 24). The active window comes from the system, without its invisible resize border.
- **macOS:** reading the screen answers `unsupported` for now.

# Capture contract 1

`capture` takes pictures of the screen. It needs no running ShareX. This is its first milestone: **region capture**. The other capture kinds of ShareX Canary follow in later milestones (see "Not here yet").

Reference: ShareX Canary `eeed78a2729cb8668c70b5257b222263434f28da` (`crates/sharex-nsh-region`, `crates/sharex-core/src/settings/task.rs`).

| Started with | What it does |
|---|---|
| No arguments | Opens its Blood Sheet window: the options, `Capture region`, and the last capture with `Copy` and `Save` |
| `--region` | Freezes the screen, lets the person pick a region, copies and saves the picture as the window is set to, and prints the path of the saved file |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `capture 0.1.0 contract 1` |

Diagnostics and error messages go to stderr.

## How a region capture works

1. Every display is read once, through the compositor. The window hides itself first.
2. Each display is covered with its own frozen picture, so menus, videos and hover effects hold still.
3. The person picks on the frozen pictures.
4. The region is cut out of the pictures of step 1. The covers are never photographed, so nothing of them can end up in a capture.

On one display the pixels are copied exactly as they were read. A region over displays of different scales is drawn at the sharpest of them: that display stays exact and the others are enlarged. What no display covers is transparent.

## Command line

| Flag | Meaning |
|---|---|
| `--out FILE` | Save the PNG as `FILE` only; `-` writes it to stdout. The clipboard is left alone unless `--copy` is given too |
| `--copy`, `--no-copy` | Copy the picture or not. Copying from the command line needs `wl-copy`, because on Wayland a clipboard entry ends with the program that owns it. It gives up after 5 seconds |
| `--shape NAME` | Start with `rectangle`, `ellipse` or `freehand`. The saved shape stays as it is |
| `-h`, `--help` | Show help |
| `-V`, `--version` | Print the version line |

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | Cancelled, the screen could not be read, or the picture could not be saved or copied |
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

Shapes, windows, magnifier, several regions, clear, capture and cancel are also buttons on the bar at the top, so nothing is hidden behind a key or a right click.

## Canary parity

- Rectangle, ellipse and freehand regions; both corner pixels belong to a rectangle (a drag from 100 to 300 is 201 pixels).
- A drag has to be 4 pixels long on both axes to select; up to 6 pixels on both axes counts as a click.
- Quick capture (letting go captures), several regions in one picture, window detection, position and color text, magnifier (round or square, with or without lines through its middle), lines across the whole screen: same options, same defaults, and the same names in the settings file.
- Magnifier: 150 px showing 15 pixels at first, the same wheel steps, and below the smallest size it hides.
- The color is shown as `#RRGGBB` in capitals.
- Everything outside the selection is darkened by 20%.
- The file name pattern and the `Screenshots` folder.

Canary's own test cases for corners, squares, handles, arrow keys, shapes and wheel steps are carried over in `binaries/capture/geometry_tests.blood`.

## Intentional differences from Canary

- Outside an ellipse or a freehand line the picture is transparent; between several regions too.
- A click where no window is found takes the whole display instead of nothing.
- `Enter` with nothing selected takes the highlighted window or display.
- A middle click changes the shape.
- The position text counts pixels on the display under the pointer, not over the whole desktop.
- Each display has its own cover at its own scale, also when the displays differ.
- The magnifier's size, the shape and the switches changed while picking are kept for the next capture. The window also keeps them when the capture is cancelled, `--region` and `--job` only after a finished one.
- Options are kept in `$XDG_DATA_HOME/sharex-blood/capture/state.json` (fallback `~/.local/share/...`). A file that cannot be read is reported and stays as it is, until an option is changed in the window itself.

## Job request

```json
{ "Contract": 1, "Action": "Region", "File": "/tmp/shot.png", "Copy": false, "Shape": "Rectangle" }
```

- `Contract` is required and must be `1`. `Action` must be `Region`. Unknown fields are rejected. Requests are at most 64 KiB.
- `File` (optional) is a full path. Without it the picture is saved as the window is set to.
- `Copy` (optional): without it the saved option counts, or `false` when `File` is given.
- `Shape` (optional): `Rectangle`, `Ellipse` or `Freehand`, for this run only.

Answer, with the size in pixels and the place on the desktop in logical points:

```json
{ "Contract": 1, "Ok": true, "Action": "Region", "Width": 201, "Height": 101, "X": 100, "Y": 100, "File": "/tmp/shot.png", "Copied": false }
```

Error:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "cancelled", "Message": "Capture cancelled." } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `cancelled` | The person cancelled the capture or the permission request |
| 1 | `denied` | The desktop refused screen reading |
| 1 | `unsupported` | This platform cannot read the screen yet |
| 1 | `screen-unavailable` | There is no display, or reading it failed |
| 1 | `encode-failed` | The picture could not be made into a PNG file |
| 1 | `io-error` | The file could not be written |
| 1 | `copy-failed` | The picture could not be copied; the message names the saved file |
| 2 | `bad-request` | Malformed request, or an unknown, missing or mistyped field |
| 2 | `unsupported-contract` | Wrong `Contract` |

## Not here yet

- Drawing on the picture before the capture (Canary's region editor), and the light, transparent, custom and last region captures.
- Full screen, active window, active monitor, scrolling and auto capture.
- The mouse pointer in the picture, HDR displays, a delay, custom position text, the two extra mouse buttons, a frame rate display.
- An entry in the capture history.
- On the frozen picture: resizing from the top left corner with `Alt`+arrows, the ruler marks with area, perimeter, distance and angle, a full screen button, a bar that can be moved and rearranged, other mouse button and wheel actions, a different dim strength, and zooming the magnifier by pinching on a touchpad.
- Finding the controls inside a window (`DetectControls`) and limiting the capture to the display with the pointer (`ActiveMonitorMode`).
- Copying from the command line on a desktop that has only X11. The window can copy there.

## Platforms

- **Linux:** the compositor's own capture protocol, the desktop portal (which may ask for permission) or X11. Windows are found on Hyprland; on other desktops a click takes the whole display.
- **Windows, macOS:** reading the screen answers `unsupported` for now.

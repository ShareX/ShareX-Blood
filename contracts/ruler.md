# Ruler contract 1

`ruler` holds ShareX's **Screen Ruler** (smart color-run and content-bounds measuring over a frozen desktop or image) and **Classic Ruler** (free two-point distance, size, angle, perimeter and area measuring with graduated pixel ticks). It runs as its own Blood Sheet window without ShareX, launches a full-display screen overlay on demand, and exposes CLI and `--job` JSON modes.

Reference: ShareX Canary (`crates/sharex-tools/src/ruler.rs`, `crates/sharex-nsh-app/src/tool_screen_tools.rs`) and ShareX-GPUI (`crates/sharex-app/src/ruler.rs`). Canary wins where they differ.

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens the standalone Ruler window (Smart mode on the built-in calibration canvas, ready to open an image or start the screen overlay) |
| `--screen`, `--overlay` | Freezes every display and opens the full-display Smart Screen Ruler overlay directly |
| `--classic` | Opens the standalone Ruler window in Classic mode (or with `--screen`, starts the screen overlay in Classic mode) |
| `FILE` | Opens the standalone Ruler window with `FILE` loaded on the measurement canvas |
| `measure FILE --point X,Y [--axis horizontal\|vertical] [--tolerance PCT]` | Measures the color run through `(X, Y)` in `FILE` and prints the result, no window |
| `snap FILE --rect X,Y,W,H [--tolerance PCT]` | Computes the content-snapped rectangle inside `X,Y,W,H` of `FILE`, no window |
| `distance X1,Y1 X2,Y2` | Computes width, height, diagonal distance, angle, perimeter and area between two pixels |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `ruler 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

Options:
- `--axis horizontal|vertical` (default `horizontal`)
- `--tolerance PCT` (`0..=100`, default `0`; converted to channel-difference sum via `round_ties_even(PCT * 255 / 100)`, matching ShareX's `Math.Round`: e.g. `30%` = `76`)
- `--point X,Y`: pixel coordinates in the image (`0`-based)
- `--rect X,Y,W,H`: rectangle in pixels (`W >= 1, H >= 1`)

Exit codes: `0` done, `1` failed (e.g. unreadable image, screen capture denied, no line at point), `2` bad arguments or bad job request. Diagnostics go to stderr.

## Rules

**Smart Ruler (`sharex-tools/src/ruler.rs` parity).**
- **Color closeness:** sum of absolute R, G, B channel differences `<= color_tolerance()` (0 to 255 for 0% to 100%). Alpha is ignored.
- **Color run (`color_run`):** contiguous pixels on the row (`Horizontal`) or column (`Vertical`) through the pointer within tolerance of the pointer's pixel. Runs shorter than 2 pixels (`MINIMUM_LINE_LENGTH`) are not measured.
- **Content bounds (`content_bounds`):** clamps the dragged selection to the screen, shrinks left and top edges against the top-left pixel, and shrinks right and bottom edges against the bottom-right pixel. A selection with no differing content is returned unchanged.
- **Click vs drag:** left press + release with movement `< 4 px` (`DRAG_THRESHOLD`) keeps the hovered line; movement `>= 4 px` drags a dashed rectangle and keeps its snapped content bounds on release.
- **Measurement text:** `"<N> px"` for a line, `"<W> × <H> px"` (UTF-8 U+00D7) for a rectangle, byte-identical to ShareX Canary.
- **Nudge:** arrow keys move the last measurement by 1 px (`Shift` by 10 px); lines re-measure at the clamped sample pixel, rectangles move their original dragged box (clamped preserving size) and re-snap.
- **Label placement & hit testing:** line labels sit centered on the line when they fit, else below (or above if near the bottom edge); rectangle labels sit centered below (or above); status tolerance badges flip left/up near edges; right-click hit test checks the union of shape and label padded by 6 px (newest first).

**Classic Ruler.**
- Free drag from `(X1, Y1)` to `(X2, Y2)` (inclusive pixel span: `width = |X2 - X1| + 1`, `height = |Y2 - Y1| + 1`, vector delta `dx = X2 - X1`, `dy = Y2 - Y1`, diagonal `sqrt(dx^2 + dy^2)`, angle `atan2(dy, dx)` in degrees `-180..=180`, perimeter `2 * (width + height)`, area `width * height`).
- Graduated pixel ruler bars along the top and left edges of the canvas (minor ticks every 10 px, major ticks and numbers every 50 px).

## Feature parity

| Feature | Reference | Status in `ruler` 0.1.0 |
|---|---|---|
| Freeze all displays and overlay each monitor | Canary, GPUI | Done (`ui.read_screen` + `WindowSpec.cover`) |
| Hover smart color-run measurement along H/V axis | Canary, GPUI | Done |
| Click to keep line, drag to snap content rectangle | Canary, GPUI | Done |
| Mouse wheel tolerance 0..100% with live badge | Canary, GPUI | Done |
| Switch axis: middle click, `Space`, `H`, `V`, button | Canary, GPUI | Done |
| Nudge last measurement: arrows (1 px) & Shift+arrows (10 px) | Canary, GPUI | Done |
| Right-click measurement to remove, empty space to close | Canary, GPUI | Done, plus visible Remove and Done buttons |
| `Delete` clears all, `Escape` closes, `Ctrl+C` copies last | Canary, GPUI | Done, plus visible Copy and Clear buttons |
| Classic Ruler (two-point size, distance, angle, area, ticks) | Canary | Done |
| Measure any opened image file | New | Done (`Open image` dialog or CLI `FILE`; drag-and-drop is not wired because `ui.app.Runner` does not expose `EV_FILE_DROP`) |
| Standalone Blood Sheet window (Dark & Light) | New | Done |
| CLI (`measure`, `snap`, `distance`) and `--job` JSON | New | Done |

## Differences from the reference

- **Visible action bar on the screen overlay:** every overlay action (mode, axis, tolerance, copy, remove last, clear, done) is also a visible button in a compact HUD bar, so no feature relies solely on right-click or memorized keys.
- **Standalone window + image measurement:** launching `ruler` with no arguments opens a Blood Sheet window with Classic and Smart modes on a built-in canvas, file open dialog, measurement history, and a one-click `Measure screen` button (`--screen` jumps straight to the overlay). Drag-and-drop is not wired yet because `ui.app.Runner` does not expose `EV_FILE_DROP`.
- **Cursor position on open:** on Wayland, global cursor coordinates are not exposed before pointer enter, so the overlay starts hover measurement on the first pointer motion event.

## Window

960 x 680 points, minimum 740 x 540. Theme, mode (`Smart`/`Classic`), axis (`Horizontal`/`Vertical`) and tolerance (`0..100`) are kept in `$XDG_DATA_HOME/sharex-blood/ruler/state.json` (else `~/.local/share/...`). A damaged settings file is reported and left untouched.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused. File paths must be absolute.

| Action | Fields |
|---|---|
| `MeasureLine` | `File`, `X`, `Y`, `Axis` (`"Horizontal"` or `"Vertical"`, default `"Horizontal"`), `Tolerance` (`0..=100`, default `0`) |
| `SnapRect` | `File`, `X`, `Y`, `Width`, `Height`, `Tolerance` (`0..=100`, default `0`) |
| `Distance` | `X1`, `Y1`, `X2`, `Y2` |
| `Open` | `Screen` (bool, default `false`), `Classic` (bool, default `false`), `File` (optional absolute path) |

```json
{"Contract":1,"Action":"MeasureLine","File":"/tmp/shot.png","X":15,"Y":12,"Axis":"Horizontal","Tolerance":0}
{"Contract":1,"Ok":true,"Action":"MeasureLine","X":10,"Y":12,"Width":20,"Height":1,"Text":"20 px","ColorTolerance":0}
{"Contract":1,"Action":"SnapRect","File":"/tmp/shot.png","X":5,"Y":5,"Width":40,"Height":30,"Tolerance":0}
{"Contract":1,"Ok":true,"Action":"SnapRect","X":10,"Y":10,"Width":20,"Height":10,"Text":"20 × 10 px","ColorTolerance":0}
{"Contract":1,"Action":"Distance","X1":10,"Y1":20,"X2":40,"Y2":60}
{"Contract":1,"Ok":true,"Action":"Distance","Width":31,"Height":41,"DeltaX":30,"DeltaY":40,"Distance":50.0,"Angle":53.13,"Perimeter":144,"Area":1271,"Text":"31 × 41 px (50.00 px, 53.1°)"}
```

Error codes: `bad-request`, `unsupported-contract`, `invalid-image`, `no-measurement`, `io-error`, `screen-unavailable`, `open-failed`.

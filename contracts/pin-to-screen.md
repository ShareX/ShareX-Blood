# Pin to screen contract 1

`pin-to-screen` keeps a picture floating above all other windows for quick reference. It needs no running ShareX.

Reference: ShareX Canary (`crates/sharex-nsh-app/src/flow_quick_actions.rs`, `PinToScreenOptions` in `crates/sharex-core/src/settings/task.rs`) and ShareX GPUI (`crates/sharex-app/src/pin_to_screen.rs`, `pin_to_screen_options.rs`).

## Process architecture: one process per pin

Each live pin runs as its own detached worker process (`--internal-worker`), rather than packing every pin into one host process:

- Avoids Blood's `ui.MAX_WINDOWS` (`16`) limit per process, so there is no hard cap on simultaneous pins.
- Calls `ui.Window.open_layer` directly for each Wayland pin without multiplexing multiple layer surfaces on one display connection.
- Releases a pin's GPU and CPU image memory completely when closed, and isolates any single-pin crash.
- A pin started from the command line or `--job` outlives the starting terminal or caller (`own_group: true`, stdin/stdout/stderr redirected to `/dev/null`).
- The parent waits on a private Unix readiness socket until the pin's window is open and its first GPU frame has been presented, then answers immediately and exits. A `--job` caller is never blocked waiting for the user to close the pin.

Each running pin listens on a private Unix domain socket `pin-<pid>-<nonce>.sock` inside `$XDG_RUNTIME_DIR/sharex-blood/pin/` (fallback `$XDG_CACHE_HOME/sharex-blood/pin` or `/tmp/sxb-pin-<uid>`, also used when the path is too long for a socket), mode `0700` directory and `0600` sockets owned by the current effective uid. Connections from other users are rejected via peer uid checks. On Windows, pins use file mailboxes (`pkg/instance`) inside `%LOCALAPPDATA%\sharex-blood\pin\` for readiness and `--close-all`.

`--close-all` (and the Start window's `Close all pins` button, and `--job {"Action":"CloseAll"}`) connects to every `pin-*.sock` owned by this user, sends `CLOSE\n`, and cleans up stale dead sockets. A live pin that does not answer within 2 seconds keeps its socket and counts as failed: the answer is `close-failed` with exit `1`. A pin answers while its Options window is open, and that window closes with it without saving.

A pin that ends before it reports is answered at once with `spawn-failed`; one that stays silent for 15 seconds is ended and answered with `timeout`.

The parent answers `OK` to the readiness message. A pin that does not get that answer, because the parent already reported `timeout` or ended, closes itself.

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens the Blood Sheet Start window: `Select region`, `From clipboard`, `Select image`, `Close all pins`, `Options`, Dark/Light toggle, status line |
| `--file PATH` | Spawns a detached pin showing `PATH` (PNG, JPEG, GIF, BMP, WebP). Exits once the pin is visible |
| `--clipboard` | Pins the clipboard's picture (PNG, BMP, WebP, JPEG or GIF, at most 64 MiB). Exits once the pin is visible |
| `--region` | Freezes every display, lets the user pick a region, and spawns a detached pin at that screen location |
| `--close-all` | Sends `CLOSE` to every live pin owned by this user and removes stale sockets |
| `--options` | Opens the Pin to screen Options window |
| `--job` | Reads one JSON request on stdin (max 64 KiB), writes one JSON response on stdout |
| `--version`, `-V` | Prints `pin-to-screen 0.1.0 contract 1` |
| `--help`, `-h` | Shows usage |

Diagnostics and error messages go to stderr.

## Command line options

Flags may appear in any order with `--file`, `--clipboard`, or `--region` (overriding saved options for that pin only, without overwriting `state.json`):

| Flag | Meaning |
|---|---|
| `--scale N` | Initial zoom percent (`20..=500`, default `100`) |
| `--opacity N` | Initial opacity percent (`10..=100`, default `100`) |
| `--placement NAME` | `TopLeft`, `TopCenter`, `TopRight`, `MiddleLeft`, `MiddleCenter`, `MiddleRight`, `BottomLeft`, `BottomCenter`, `BottomRight` |
| `--offset N` | Distance in logical points from aligned screen edges (`0..=300`, default `10`) |
| `--border`, `--no-border` | Show or hide the border (default `true`) |
| `--border-size N` | Border thickness in logical points (`1..=30`, default `2`) |
| `--border-color COLOR` | Border color (`#RRGGBB`, `#RRGGBBAA`, `R, G, B`, `A, R, G, B`, or named color; default `100, 149, 237`) |
| `--bg-color COLOR` | Background color behind transparent pixels (default `255, 255, 255`) |
| `--shadow`, `--no-shadow` | Show or hide the drop shadow and its 10 pt margin (default `true`). With `--no-top-most` the desktop draws the shadow of the window instead |
| `--top-most`, `--no-top-most` | Always on top (default `true`). When `false`, opens as a normal window |
| `--keep-center`, `--no-keep-center` | Keep center fixed while resizing/zooming/minimizing (default `true`) |
| `--high-quality`, `--no-high-quality` | Smooth scaling vs nearest-neighbor scaling (default `true`) |
| `--minimize-size W,H` | Minimized preview size in logical points (`1..=1000` each, default `100, 100`) |
| `--x N`, `--y N` | Desktop position, in logical points, of the picture's top left corner; border and shadow go around it (overrides `--placement`). Both are needed. A point outside every display uses `--placement` instead |

Exit codes: `0` done, `1` failed or cancelled, `2` bad arguments or bad job request.

## Controls on a pin

Every action is reachable both from the visible hover toolbar and from the GPUI/Canary mouse and keyboard shortcuts:

| Action | Visible control (hover toolbar) | Mouse / Keyboard |
|---|---|---|
| Move pin | Drag anywhere on the image | Arrows (1 pt), `Shift`+Arrows (10 pt) |
| Zoom in / out | `+` / `-` buttons | Mouse wheel, `+` / `=` / `-` |
| Opacity up / down | `Op+` / `Op-` buttons | `Ctrl`+wheel (after first click on Wayland `TopMost` pins), `Ctrl`+`+` / `=` / `-` |
| Reset zoom & opacity to 100% | Scale percentage button (`100%`) | Middle click |
| Minimize / restore | `Min` / `Restore` button | Double left click |
| Copy original image | `Copy` button | `Ctrl`+`C` |
| Open options | `Options` button | (applies to this pin; saves only the changed options to `state.json`, so values given for one pin stay with it) |
| Close pin | `Close` button | Right click |

The hover toolbar uses a dark translucent surface with crisp light text and a 1 pt border so it stays readable on both light and dark pictures. On wide or partially off-screen pins, it clamps horizontally to the visible slice of the current display so controls stay reachable. Pins narrower than `360 pt` get a compact toolbar with the same buttons (`-`, `100%`, `+`, `Op-`, `Op+`, `Min`, `Copy`, `Opt`, `X`). Pins narrower than `260 pt` or shorter than `72 pt` show that toolbar as a strip next to the picture, so it covers nothing: under the picture and to the right, or above it and to the left where the display ends. A minimized pin shows `Max` in place of `Min`. The pin stays in place when the strip appears.

A picture with see-through parts gets the background color behind it first, and then picture and background fade together, so a lower opacity shows the desktop and not the background color.

While it is dragged, the pin keeps the point where it was grabbed under the pointer, also when the desktop animates windows.

## Options storage (`PinToScreenOptions`)

Saved in `$XDG_DATA_HOME/sharex-blood/pin-to-screen/state.json` (fallback `$HOME/.local/share/sharex-blood/pin-to-screen/state.json`).

Uses Canary's exact PascalCase field names, defaults, limits, and string encodings:

| Key | Default | Range / values |
|---|---|---|
| `InitialScale` | `100` | `20..=500` |
| `ScaleStep` | `10` | `1..=100` |
| `HighQualityScale` | `true` | boolean |
| `InitialOpacity` | `100` | `10..=100` |
| `OpacityStep` | `10` | `1..=90` |
| `Placement` | `"BottomRight"` | 9 `ContentAlignment` values |
| `PlacementOffset` | `10` | `0..=300` |
| `TopMost` | `true` | boolean |
| `KeepCenterLocation` | `true` | boolean |
| `BackgroundColor` | `"255, 255, 255"` | `R, G, B`, `A, R, G, B`, `#RRGGBB`, `#RRGGBBAA`, or named color |
| `Shadow` | `true` | boolean |
| `Border` | `true` | boolean |
| `BorderSize` | `2` | `1..=30` |
| `BorderColor` | `"100, 149, 237"` | same color formats (`#6495ED`, CornflowerBlue) |
| `MinimizeSize` | `"100, 100"` | `"W, H"` (reads object `{Width,Height}` too), each `1..=1000` |

- Unknown JSON fields in `state.json` are preserved verbatim when saving.
- A broken or unreadable `state.json` is reported (stderr and UI status) and is **never overwritten** until the user fixes or removes it.
- Saves replace the file atomically, through a temporary file of their own.

## Job request and response

Request (`stdin`, JSON, max 64 KiB, unknown fields rejected):

```json
{ "Contract": 1, "Action": "PinFile", "File": "/abs/path/image.png", "Scale": 100, "Opacity": 100 }
```

- `Contract` is required and must be `1`.
- `Action` must be one of: `PinFile`, `PinClipboard`, `PinRegion`, `CloseAll`, `OpenOptions`, `OpenStartup`.
- Optional overrides (same limits as CLI): `File` (absolute path, required for `PinFile`), `X`, `Y`, `Scale`, `Opacity`, `Placement`, `PlacementOffset`, `TopMost`, `KeepCenterLocation`, `Shadow`, `Border`, `BorderSize`, `BorderColor`, `BackgroundColor`, `HighQualityScale`, `MinimizeWidth`, `MinimizeHeight`.

Response (`stdout`, JSON) for pin actions, returned as soon as the pin is **visible**:

```json
{ "Contract": 1, "Ok": true, "Action": "PinFile", "Pid": 12345, "Width": 424, "Height": 324, "X": 2638, "Y": 1394, "LayerShell": true }
```

`X`, `Y`, `Width` and `Height` are the whole pin window in desktop points, with border and shadow.

Response for `OpenOptions` and `OpenStartup`, returned as soon as the window is open (the program runs on until it is closed):

```json
{ "Contract": 1, "Ok": true, "Action": "OpenOptions" }
```

Response for `CloseAll`:

```json
{ "Contract": 1, "Ok": true, "Action": "CloseAll", "Closed": 3, "Failed": 0 }
```

Error response:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

Error codes:
- Exit `1`: `cancelled`, `clipboard-empty`, `load-failed`, `screen-unavailable`, `open-failed`, `spawn-failed`, `io-error`, `timeout`, `close-failed`, `denied`, `unsupported`
- Exit `2`: `bad-request`, `unsupported-contract`

## Platform behavior

- **Linux Wayland with `zwlr_layer_shell_v1` (Hyprland, Sway, wlroots compositors):**
  - `TopMost: true`: opens a `TOP` layer surface via `Window.open_layer` with `exclusive_zone: -1` and `keyboard: .None`, because Hyprland gives an `.OnDemand` surface the keyboard as soon as it appears. While `keyboard` is `.None`, Wayland does not send `wl_keyboard.modifiers`, so `Ctrl`+wheel zooms until the first click switches the pin to `.OnDemand` (Blood fork patch #16); after the first click, `Ctrl`+wheel changes opacity and arrow/`+`/`-`/`Ctrl`+`C` work. The `Op+` / `Op-` toolbar buttons adjust opacity anytime without clicking first.
  - Positioned with `TOP | LEFT` anchors and signed margins (`panel_origin` / `set_panel_origin`, Blood fork patch #13). Dragging across monitors recreates the layer surface on the target output cleanly.
  - Right and middle mouse buttons work natively via `wayland_button_bits` (Blood fork patch #14).
  - Transparent shadow margin passes clicks through to underlying windows via `wl_surface_set_input_region` (`set_overlay_hits`, Blood fork patch #15).
  - `TopMost: false`: opens a standard `xdg_toplevel` window so normal and floating windows can cover it.
- **Linux Wayland without `zwlr_layer_shell_v1` (GNOME):**
  - `Window.open_layer` automatically falls back to an ordinary `xdg_toplevel` window. `pin-to-screen` reports a clear message (stderr and UI status) that GNOME lacks layer-shell windows, so always-on-top and exact placement depend on the window manager.
- **Linux X11:**
  - Opens a `FloatingPanel` window with `_NET_WM_STATE_ABOVE` (`set_window_level(.Floating)` when `TopMost: true`, `.Normal` otherwise), positioned and dragged via `panel_origin` / `set_panel_origin`. Not tested live in this environment.
- **Windows:**
  - Not tested here. Blood's `ui` host uses `FloatingPanel` / `set_window_level` (`pkg/ui/win`). The Unix single-instance socket protocol (`core/ipc.blood`) is POSIX-only; Windows named-pipe support for `--close-all` and readiness notification is not implemented yet.

## Image loading

All image decoding, resizing, and PNG encoding live in a single isolated module: `binaries/pin-to-screen/core/loader.blood`. It currently uses Blood's `pkg/image` (PNG, JPEG, GIF, BMP, WebP). Swapping to ShareX Blood's `pkg/imaging` (adding ICO, TIFF, EXIF orientation, ICC profiles) requires editing only that file.

## Intentional differences from Canary / GPUI

- Visible hover toolbar includes **every** action (zoom `-`/`+`, reset scale, opacity `-`/`+`, minimize/restore, copy, options, close), so nothing is hidden behind right-click or an undocumented key.
- Start window also includes `Close all pins` and `Options` buttons directly.
- Broken `state.json` is never overwritten (not even when changing an option in the UI) until fixed or removed.
- When `TopMost` is toggled in Options on Wayland, the pin window reopens cleanly between a `TOP` layer surface and a standard `xdg_toplevel`.
- Sound playback (`ActionCompleted`) is not implemented yet.
- Non-image file drop onto the start window is not implemented yet.

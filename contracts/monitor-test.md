# Monitor Test contract 1

`monitor-test` runs the five ShareX monitor test patterns (Grayscale, RGB, Gradient, Pattern, and Motion),
shows Display Diagnostics (monitor layout map and plain-text report), and implements `--diagnose` and
`--export-profile`. It needs no running ShareX.

| Started with | What it does |
|---|---|
| No arguments, or window options | Opens its standalone Blood Sheet window (960x680, usable down to 740x540) |
| `--diagnose` | Prints the detected session profile and backend plan to stdout |
| `--diagnose --export-profile` | Prints the sanitized environment JSON (`{"environment": ..., "expect": {}}`) to stdout |
| `--diagnostics` | Prints the Display Diagnostics plain-text report to stdout |
| `--render` | Renders a Gradient or Pattern image to PNG (with `--output FILE`, or stdout) |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `monitor-test 0.1.0 contract 1` |

Diagnostics and error messages go to stderr.

## Command line

| Argument | Meaning |
|---|---|
| `--mode NAME` | `Grayscale` (default), `RGB`, `Gradient`, `Pattern`, or `Motion`; case-insensitive |
| `--tab NAME` | Initial window tab: `test` (default) or `diagnostics` |
| `--fullscreen` | Start the test surface in fullscreen when opening the window |
| `--diagnose` | Print session profile and backend plan, open no window |
| `--export-profile` | With `--diagnose`, print JSON environment snapshot (`environment` and `expect`) |
| `--diagnostics` | Print Display Diagnostics plain-text report, open no window |
| `--render` | Render a Pattern or Gradient PNG and exit |
| `--width N` | Render width in device pixels (default 640, range 1..=8192) |
| `--height N` | Render height in device pixels (default 360, range 1..=8192) |
| `--scale F` | Display scale factor for pattern cell rounding (default 1.0, range 0.25..=8.0) |
| `--pattern NAME` | `HorizontalLines` (default), `VerticalLines`, or `Checkerboard` |
| `--cell-size F` | Pattern cell size in device-independent pixels (default 5, range 1..=100) |
| `--direction NAME` | Gradient: `Horizontal`, `Vertical` (default), `ForwardDiagonal`, `BackwardDiagonal` |
| `--start HEX` | Gradient start color `#RRGGBB` or `#RRGGBBAA` (default `#FFFFFFFF`) |
| `--end HEX` | Gradient end color `#RRGGBB` or `#RRGGBBAA` (default `#000000FF`) |
| `--output FILE` | Write rendered PNG to `FILE` instead of stdout |
| `--job` | Read one JSON request on stdin, write one JSON response on stdout |
| `--version` | Print `monitor-test 0.1.0 contract 1` |

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | A file could not be written, stdout could not be written, or the window could not open |
| 2 | The arguments or job request are invalid |

## Job request

```json
{ "Contract": 1, "Action": "render-pattern", "Pattern": "Checkerboard", "CellSize": 2, "Scale": 1.0, "Width": 32, "Height": 24, "Output": "/tmp/out.png" }
```

- `Contract` is required and must be `1`. Unknown fields are rejected.
- `Action` is required:
  - `render-pattern`: renders a pattern image to `Output` (required PNG path) and returns dimensions and effective cell pixels.
  - `render-gradient`: renders a gradient image (`Start`, `End`, `Direction`, `Width`, `Height`) to `Output` (required PNG path).
  - `diagnose`: returns the detected session as text in `ProfileDebug` and the backend plan as text in `PlanDebug` (same text as `--diagnose`). It always describes the running system.
  - `export-profile`: returns the `--diagnose --export-profile` JSON as one string in `EnvironmentJson`.
  - `diagnostics`: returns the Display Diagnostics report in `Text`. Optionally accepts `Snapshot` (`Generated`, `Version`, `Build`, `Elevated`, `ToolkitLabel`, `ToolkitVersion`, `Architecture`, `Language`, `OsDescription`, `Session`, `Desktop`, `MonitorNote`, `Monitors`) to format a synthetic monitor set instead of probing the host.
- Requests are at most 16 MiB. Paths are UTF-8; non-UTF-8 paths should use the CLI.

## Job response

Success:

```json
{ "Contract": 1, "Ok": true, "Action": "render-pattern", "Width": 32, "Height": 24, "CellPixels": 2, "Output": "/tmp/out.png" }
```

Error:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `write-failed` | Output file could not be written |
| 1 | `encode-failed` | PNG encoding failed |
| 2 | `bad-request`, `unsupported-contract` | Request is malformed, has unknown/missing fields, or wrong `Contract` |

JSON is UTF-8 without a byte order mark.

## Window controls and shortcuts

- **Window layout:** Blood Sheet title strip (3 pt crimson bookmark bar, drop mark, `Monitor Test` title, `ShareX Blood` subtitle, `Dark` / `Light` theme tabs). Opens at `960x680` and remains usable at `740x540`.
- **Tabs:** `Monitor Test` and `Display Diagnostics`, both always visible in the window chrome.
- **Monitor Test tab (windowed preview):** Shows the live test preview, mode selector (`Grayscale`, `RGB`, `Gradient`, `Pattern`, `Motion`), every setting for the active mode with its numeric label, and an uppercase `FULLSCREEN` primary stamp button.
- **Fullscreen test surface:** Fills the window with only the test pattern and a settings panel the user can hide or show. A subtle exit control and shortcut hint remain visible whenever the panel is shown. `Escape` and the visible `EXIT` button always leave fullscreen.
- **Shortcuts (`cmd: true` maps to Ctrl on Linux):**
  - `Left` / `Right`: switch to previous / next mode, wrapping at both ends (matches Canary and GPUI)
  - `Space`: hide or show the settings panel while in fullscreen (matches GPUI)
  - `Escape`: exit fullscreen (or close an open dialog)
  - `F11`: on Linux, Blood's window host takes this key and makes the whole window fullscreen on the monitor it is on. It does not open the test surface; use the `FULLSCREEN` button for that.
  - Mouse wheel on the test surface in Motion mode: step speed by -50 / +50 px/s, clamped to 100..2000 (in Blood UI `dy < 0` wheel up = faster, matching Canary and GPUI)
  - `Ctrl+Shift+T`: toggle Dark / Light theme
- **Display Diagnostics tab:** Monitor layout map (drawn with sharp rectangles for primary outline, working-area reserved strips, cursor dot if available, monitor numbers and resolutions), legend, scrollable monospace text report, and `Copy`, `Save...`, and `Refresh` buttons. Saving opens the in-window file browser (scrolls past 10 rows by wheel and keys, shows errors inside the dialog, asks before replacing any existing file).

## Parity table

Reference: ShareX Canary `574059761` (`crates/sharex-tools/src/monitor_test.rs`, `crates/sharex-nsh-app/src/tool_system_tools.rs`, `crates/sharex-session/src/*.rs`, `crates/sharex/src/main.rs`) and ShareX GPUI `d1a69977d` (`crates/sharex-app/src/monitor_test_window.rs`, `display_diagnostics.rs`, `display_diagnostics_window.rs`).

| Feature | Status | Notes |
|---|---|---|
| Five modes (Grayscale, RGB, Gradient, Pattern, Motion) | Done | Same order, defaults, and wrapping via Left/Right arrows |
| Grayscale Brightness slider (0..255, default 255) | Done | Half-to-even `to_byte`, half-away-from-zero display label |
| RGB color swatch, hex `#RRGGBB`, Red/Green/Blue sliders (defaults 255, 0, 0) | Done | Alpha dropped on RGB color; direct hex input plus `-`/`+` buttons and sliders |
| Gradient direction (Horizontal, Vertical, ForwardDiagonal, BackwardDiagonal; default Vertical) | Done | Exact sRGB straight-alpha-over-black pixel formula matching Canary |
| Gradient start/end colors (defaults `#FFFFFF`, `#000000`) | Done | Supports `#RRGGBB` and `#RRGGBBAA` hex fields |
| Pattern types (HorizontalLines, VerticalLines, Checkerboard; default HorizontalLines) | Done | Rendered at device pixel dimensions `(round(w*scale), round(h*scale))` |
| Pattern Cell size (1..100, default 5) and scale rounding | Done | `round_ties_even().max(1.0)` then `(cell * scale).round().max(1.0)` |
| Pattern linear-filter sharpness verification | Done | Verified on isolated headless Sway screenshots at `scale=1` (5 px bands) and `scale=2` (10 px bands): zero non-0/255 pixels across `y=400..700`. |
| Motion direction (VerticalBars, HorizontalBars; default VerticalBars) | Done | 50 pt bars, 50 pt gaps, offset modulo 100 starting at `offset % 100 - 50` |
| Motion speed (100..2000 px/s, default 500) | Done | Driven by monotonic elapsed clock time (`std.sys.Clock.now()`) |
| Motion mouse wheel (+/- 50 px/s per notch) | Done | Clamped to 100..2000; wheel up (`dy < 0` in Blood UI) = faster, matching Canary and GPUI |
| Hide/show settings panel (`Space`, click on surface, button) | Done | Panel button and Space/click work in fullscreen |
| Exit fullscreen (`Escape`, visible `EXIT` button) | Done | Always reachable without right-click |
| Right-click to close | Intentional difference | Mike's rule bans right-click-only actions, and Blood's Linux X11 host delivers only left button. Replaced by visible `EXIT` button and `Escape`. |
| Choose which monitor to fullscreen onto | Done (via button) | `FULLSCREEN` button uses Fork Patch 4 `blood_ui_displays`, `blood_ui_display_name`, and `blood_ui_set_fullscreen_on`. Re-reads displays on open, refresh, resize, and once a second while not fullscreen. The default is the monitor the window is on. A chosen monitor is remembered by connector name (by position and size if it has no name). If it is unplugged, the window says so and falls back to the default. |
| Color picker flyout (visual wheel/SV box) | Partial | Hex input fields (`#RRGGBB` / `#RRGGBBAA`), live swatch, and RGB/preset buttons provided; Blood Sheet has no HSV flyout picker yet. |
| Fractional Wayland scale reporting | Done | Fork Patch 4 binds `zxdg_output_manager_v1` to compute exact fractional scales (e.g. `125%`, `150%`) from `xdg-output` logical size. |
| Display Diagnostics text report (`OtherSnapshot` format) | Done | Matches GPUI format with local time + offset, `geteuid() == 0` elevation, host CPU arch, interface language `en`, and `UI toolkit: blood (ShareX fork)`. |
| Display Diagnostics monitor layout map & legend | Done | Drawn with `v.rect` (no `ui.canvas` 128-triangle cap). Shows every live monitor with connector name, scale, and reserved strips only when the OS reports a real work area. |
| Display Diagnostics full multi-monitor enumeration on Linux | Done | Fork Patch 4 enumerates all Wayland `wl_output`s (v4 names + `xdg-output` logical bounds) and X11 RandR CRTCs/outputs; unknown primary/work-area values print `Unknown` instead of guessing. |
| Display Diagnostics Windows-specific sections (GDI, DPI awareness, HDR, Taskbars) | Missing | Display listing, scales and work areas work on Windows through Fork Patch 6. The GDI, DPI awareness, HDR and taskbar sections are not built yet. |
| Display Diagnostics Copy / Save / Refresh | Done | Copy via host clipboard; Save adds `.txt` to new names without an extension (matching Canary `write_diagnostics_report`), with in-window scrollable file browser and replace confirmation; Refresh re-probes displays and system. |
| `--diagnose` and `--diagnose --export-profile` | Done | Pure Blood port of `sharex-session` matching Canary `574059761` fixtures, including `own_appimage` check so an inherited `$APPIMAGE` is ignored. Wayland globals remain `null` (matching Canary `Environment::from_process`). |
| Dark / Light Blood Sheet theme | Done | Uses `pkg/blood_sheet` tokens and controls; not persisted across runs. |
| Standalone CLI (`--render`, `--diagnostics`, `--diagnose`) and `--job` | Done | Works without any window or running ShareX. |

## Blood fork patch 4 (multi-monitor support)

Implemented in `ShareX/blood` (`PATCHES.md` row 4, commit `8af48520`). Keeps the 64-byte `DisplayMetrics` layout and `toggle_fullscreen` unchanged, adds two flags (`DISPLAY_HAS_PRIMARY = 8`, `DISPLAY_HAS_WORK_AREA = 16`), and adds three `WindowHost` functions:

1. `blood_ui_displays(host, UiDisplayMetrics *out, uint64_t out_cap) -> uint64_t`
2. `blood_ui_display_name(host, uint64_t display_index, uint8_t *out, uint64_t out_cap) -> uint64_t`
3. `blood_ui_set_fullscreen_on(host, uint64_t enable, uint64_t display_index) -> uint64_t`

Windows implements the same three functions through Fork Patch 6 (commit `f05b630b`). macOS, Android, iOS, and headless Linux return `0` (with `ENOSYS` on headless Linux).

## Intentional differences

- **Toolkit name in Display Diagnostics report:** The `GPUI Kit:` label is replaced by `UI toolkit:                   blood (ShareX fork)` (no hardcoded commit hash that goes stale on repins). The `--job` synthetic mode lets callers match any label if needed.
- **Each monitor keeps its own scale in Display Diagnostics:** Positions, sizes and work areas use Canary's one pixel grid (logical coordinates times the largest scale in use), so monitors never overlap. Canary prints that largest scale for every monitor; this prints each monitor's own, such as `100%` next to `200%`. A monitor below the largest scale therefore shows its size on the grid, not its panel pixels; the monitor picker shows its panel pixels.
- **Unavailable hardware fields are stated, never invented:** On Wayland, primary output and global working area are not exposed by the compositor protocol, so they are printed as `Unknown`. In headless CLI/job mode without a window, Display Diagnostics states that display enumeration requires an open window. Session `wayland_globals` is `None`/`null` (matching Canary's `Environment::from_process`).
- **Right-click to close replaced by visible controls:** Intentional difference because Mike's rule bans right-click-only actions; visible `EXIT` button and `Escape` always exit fullscreen.
- **Integrated window with two visible tabs:** Combines Monitor Test and Display Diagnostics into one standalone `960x680` Blood Sheet window (with a `FULLSCREEN` stamp button to enter the pattern-only fullscreen test surface).
- **No right-click-only actions:** All actions have visible buttons or stated keyboard shortcuts (`Escape`, `Space`, `Left`/`Right`).
- **Hex color fields instead of HSV color flyout:** Keeps color editing exact and keyboard-accessible without adding a custom picker widget.
- **English only.**
- **Standalone CLI and `--job` modes:** Added for multi-process orchestration by ShareX.
- **No settings persistence:** Monitor Test settings and Dark/Light theme start at Canary defaults on every launch (matching Canary and GPUI).

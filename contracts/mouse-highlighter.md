# Mouse highlighter contract 1

`mouse-highlighter` implements ShareX's **Mouse Highlighter**: configurable circle and ripple click highlights (primary, secondary and middle mouse buttons, release crosshairs, soft glow, fade delay/duration and follow-cursor) with a standalone Blood Sheet settings and live interactive preview window, CLI rendering, and `--job` JSON mode.

Reference: ShareX Canary (`crates/sharex-tools/src/mouse_highlighter.rs`, `crates/sharex-nsh-app/src/tool_screen_tools.rs`) and ShareX-GPUI (`crates/sharex-app/src/mouse_highlighter.rs`, `mouse_highlighter_settings.rs`). Canary wins where they differ.

## Platform scope

Per Issue #1 (`mouse-highlighter (Wave 3, Windows + Linux X11)`):
- **Windows and Linux X11 (global overlay):** **not implemented yet.** `--start` currently returns `unsupported-platform` (exit 1) on every OS. A global click-through overlay requires fork additions that are not yet present in `pkg/ui`:
  - Windows: global low-level mouse hook (`SetWindowsHookExW(WH_MOUSE_LL, ...)`) plus click-through layered overlay window (`WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST`).
  - Linux X11: global pointer event listener (XInput2 `XI_RawButtonPress`/`XI_RawButtonRelease`/`XI_RawMotion`) plus input-transparent overlay window (`XShapeCombineRectangles` `ShapeInput`).
- **Linux Wayland and macOS:** Wayland forbids global background pointer snooping across other applications.
- **Working everywhere today:** standalone settings window (including primary/secondary/middle/always-on `#AARRGGBB` colors persisted in `state.json`), live 60 FPS interactive test pad, CLI frame renderer (`render`), `bounds`, and `--job` contract 1.

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens the Mouse Highlighter settings and live interactive preview window |
| `--start` | Reserved for the global click-through overlay (currently returns `unsupported-platform`, exit 1, on all OSes until `pkg/ui` adds global pointer hooks and click-through overlays) |
| `render --out FILE.png [options]` | Renders a click highlight frame at `--time MS` into a PNG file, no window |
| `bounds [options]` | Prints the exact `effect_bounds` rectangle for a press at `--x X --y Y` |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `mouse-highlighter 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

Options for `render` / `bounds`:
- `--mode ripple|circle` (default `ripple`)
- `--button primary|secondary|middle` (default `primary`)
- `--x N`, `--y N` (press coordinates, default `100, 100`)
- `--time MS` (elapsed milliseconds since press, default `250`)
- `--release MS` (optional release timestamp in ms)
- `--crosshairs` (enable release crosshairs in ripple mode)
- `--radius N` (`5..500`, default `20`)
- `--ripple-size N` (`10..300`, default `60`)
- `--ripple-intensity F` (`0.15..1.35`, default `0.70`)
- `--ripple-duration N` (`60..2000`, default `500`)

Exit codes: `0` done, `1` failed or unsupported platform overlay, `2` bad arguments or bad job request.

## Rules (ShareX Canary `mouse_highlighter.rs` parity)

- **Default options:** `mode = Ripple`, Primary `[54, 169, 225, 166]`, Secondary `[89, 184, 106, 166]`, Middle `[242, 193, 78, 166]`, Always `[255, 255, 255, 0]`, `radius = 20`, `fade_delay = 500`, `fade_duration = 250`, `ripple_size = 60`, `ripple_intensity = 0.7`, `ripple_duration = 500`, `follow_cursor_while_held = true`.
- **Validation limits:** `radius` `5..=500`, `fade_delay` `0..=10000`, `fade_duration` `0..=10000`, `ripple_size` `10..=300`, `ripple_intensity` `0.15..=1.35` (non-finite -> `0.7`), `ripple_duration` `60..=2000`.
- **Lifecycle:**
  - Held circles always follow cursor movement; held ripples follow only when `follow_cursor_while_held` is true.
  - A second press on an already-held button releases the first press at that timestamp.
  - Releasing in Ripple mode spawns a crosshairs highlight when that button's `show_*_release_crosshairs` is enabled.
  - `tick(time)` drops released highlights older than `ripple_duration` (Ripple) or `fade_delay + fade_duration` (Circle), and caps released highlights at `MAX_HIGHLIGHTS = 64`.
- **Bounds (`effect_bounds`):** ripple radius `ripple_size / 2 + 12`, circle radius `radius + 2`, square `2 * r + 1` centered on each active highlight (plus cursor when Circle mode and `always_color.a > 0`), intersected with screen bounds.
- **Rendering:**
  - Circle mode: antialiased filled circle of `radius` at `fade_opacity` (full alpha during `fade_delay`, linear fade over `fade_duration`).
  - Ripple mode: radius grows from `0.35` to `1.0` of `ripple_size / 2`, stroke width `3.0 * ripple_intensity`, soft Gaussian-blurred glow (`sigma = 3.0`) at `0.3 * fade * ripple_intensity`, or 4-segment crosshair arms (`0.4 * radius` inner gap to `radius`) when `crosshairs` is true.

## Feature parity

| Feature | Reference | Status in `mouse-highlighter` 0.1.0 |
|---|---|---|
| Ripple & Circle modes with exact Canary defaults & limits | Canary, GPUI | Done |
| Primary, Secondary, Middle button toggles, colors & release crosshairs | Canary, GPUI | Done |
| Circle radius, fade delay, fade duration, always-on cursor color | Canary, GPUI | Done |
| Ripple size, intensity, duration, follow cursor while held | Canary, GPUI | Done |
| 64-highlight cap, tick expiration, effect_bounds, glow & crosshair renderer | Canary, GPUI | Done |
| Live interactive 60 FPS test pad in standalone window (Dark & Light) | New | Done |
| Persisted settings (`state.json`, damaged file reported & untouched) | Canary, GPUI | Done |
| CLI (`render`, `bounds`, `--start`) and `--job` JSON | New | Done |
| Global desktop click-through overlay (Windows & Linux X11) | Canary, GPUI | Not implemented (`--start` returns `unsupported-platform` on all OSes; missing global pointer hook + click-through overlay in `pkg/ui`) |

## Window

960 x 680 points, minimum 740 x 540. Settings are saved in `$XDG_DATA_HOME/sharex-blood/mouse-highlighter/state.json`.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused.

| Action | Fields |
|---|---|
| `ValidateOptions` | Option fields (`Mode`, `Radius`, `FadeDelay`, `FadeDuration`, `RippleSize`, `RippleIntensity`, `RippleDuration`, `FollowCursorWhileHeld`) |
| `EffectBounds` | `Mode`, `X`, `Y`, `ScreenWidth`, `ScreenHeight`, `Radius`, `RippleSize` |
| `Render` | `Output` (absolute path), `Mode`, `Button`, `X`, `Y`, `Time`, `Release`, `Crosshairs`, `Radius`, `RippleSize`, `RippleIntensity`, `RippleDuration` |
| `Open` | none |

Error codes: `bad-request`, `unsupported-contract`, `unsupported-platform`, `io-error`, `open-failed`.

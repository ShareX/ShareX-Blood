# Color Picker contract 1

`color-picker` is a standalone ShareX Blood color picker matching ShareX Canary's color picker and screen color picker logic, extended with OKLCH perceptual colors, WCAG contrast checking, OKLCH shades and harmonies, persistent palettes, and enhanced screen picking. It needs no running ShareX.

Reference: ShareX Canary `eeed78a2729cb8668c70b5257b222263434f28da` (`crates/sharex-tools/src/color_picker.rs`, `crates/sharex-tools/src/screen_color_picker.rs`, `crates/sharex-imaging/src/color_convert.rs`, `crates/sharex-imaging/src/color.rs`, `crates/sharex-theme/src/known_colors.rs`, `crates/sharex-core/src/settings/task.rs`, `crates/sharex-nsh-app/src/tool_color_picker.rs`, `crates/sharex-nsh-app/src/tool_screen_tools.rs`).

| Started with | What it does |
|---|---|
| No arguments | Opens its standalone Blood Sheet window (960x680, usable down to 740x540) |
| `--pick` | **New.** Freezes the screen, picks with the full picker and prints the color; the main window never opens |
| `--convert COLOR` | Parses a color and prints RGBA, HSB, CMYK, Hex, Decimal, OKLCH, and closest name |
| `--details COLOR` | Prints Canary `all_details` text verbatim (CRLF line endings) |
| `--format PATTERN COLOR` | Formats `COLOR` with Canary `pixel_info` codes (`--x N`, `--y N`) |
| `--contrast FG BG` | **New.** Prints WCAG 2.1 ratio, AA/AAA normal and large pass/fail, and nearest AA/AAA passing shade |
| `--harmonies COLOR` | **New.** Prints OKLCH tint-to-shade ramp, complementary, analogous, and triadic hex colors |
| `--palette ACTION` | **New.** Manages persistent saved palette: `list`, `add COLOR`, `remove INDEX`, `clear`, `export css\|json\|gpl` |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `color-picker 0.1.0 contract 1` |

Diagnostics and error messages go to stderr.

## Command line

| Flag | Meaning |
|---|---|
| `--x N`, `--y N` | Pixel coordinates for `--format` (default `0`, signed 32-bit integer) |
| `--pattern P`, `--ctrl-pattern P` | With `--pick`: format codes for a pick, and for a pick with Ctrl held |
| `--sample 1\|3\|5` | With `--pick`: average a square of that many pixels |
| `--multi`, `--single` | With `--pick`: several picks (Enter finishes) or one |
| `--copy FORMAT` | With `--convert`: prints one copy format (`all`, `rgb`, `hex`, `hsb`, `cmyk`, `decimal`, `oklch`) |
| `--name TEXT` | With `--palette add`: optional label for the saved swatch |
| `--out FILE` | With `--palette export`: write export to `FILE` instead of stdout |
| `-h`, `--help` | Show help |
| `-V`, `--version` | Print the version line |

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | I/O error (stdout, palette file, export file, or window could not open), the screen could not be read, or the pick was cancelled |
| 2 | Bad arguments, unparseable color, or bad job request |

`--pick` starts from the options saved on the window's Screen tab; the flags change only that run. The result goes to stdout, one line per color, and not to the clipboard: on Wayland a clipboard entry ends with the process that owns it (`color-picker --pick | wl-copy` keeps it).

## Canary parity

- **Six color modes (`DrawStyle`):** `Hue`, `Saturation`, `Brightness`, `Red`, `Green`, `Blue`, with the exact box and slider color formulas, `from_hsv` (not `HSBToColor`), marker positions, and clamped drag coordinates.
- **14 fields:** Name (read-only), Hex, Decimal (RGB), Red, Green, Blue, Alpha, Cyan %, Magenta %, Yellow %, Key %, Hue°, Saturation %, Brightness %.
- **Rounding rules:**
  - `to_byte`, HSB/CMYK integer fields, and `HSBToColor`/`CMYKToColor` use **round half to even** (matching .NET `Math.Round` / Rust `round_ties_even`).
  - `one_decimal` (`{0:0.0}`) and `pixel_info` decimal formatting (`$c100`, `$m100`, `$y100`, `$k100`, `$r1`, `$g1`, `$b1`, `$r1{digits}`) use **round half away from zero**, matching Canary.
- **Hex and decimal channel orders:** `RGB`, `RGBA`, `ARGB`, uppercase hex without `#` in `to_hex`, signed 32-bit `i32` in `to_decimal` (so opaque colors with high byte >= 0x80 are negative).
- **`parse_color`:** trims input, max 20 Unicode characters, accepts `#RRGGBB`, `0xRRGGBB`, `0XRRGGBB`, `RRGGBB`, or three 0..255 numbers separated by ASCII whitespace or commas, optionally wrapped in lowercase `rgb(...)`. Three-digit decimal numbers must start with `1` or `2` (so `07` is valid, `000` and `007` are invalid). Rejects leading/trailing separators inside `rgb(...)`.
- **Color names:** exact 140 `System.Drawing.KnownColor` entries in enum order, Manhattan RGB distance, `Black` starts as best tie, earlier entry wins ties (so `#00FFFF` is `Aqua`, not `Cyan`), formatted by `proper_name`.
- **Standard colors:** exact 32 Canary `STANDARD_COLORS` swatches.
- **Recent colors:** up to 32 entries, most recent first, duplicates moved to the front.
- **Current and previous swatches:** clicking Previous swaps back to the previous color.
- **Six copy formats:** All details (exact CRLF lines), RGB (`r, g, b`), Hexadecimal (`#RRGGBB`), HSB (`H°, S%, B%`), CMYK (`C%, M%, Y%, K%`), Decimal (signed RGB integer).
- **Pick from clipboard:** reads clipboard text and applies `parse_color` (and also accepts CSS `oklch(...)` as a fallback only after Canary's `parse_color` rejects, noted below as new).
- **Pixel info format codes:** `$r255`, `$g255`, `$b255`, `$rHEX`, `$gHEX`, `$bHEX`, `$rhex`, `$ghex`, `$bhex`, `$HEX`, `$hex`, `$c100`, `$m100`, `$y100`, `$k100`, `$name`, `$x`, `$y`, `$n`, `$r1`, `$g1`, `$b1`, `$r1{N}`, `$g1{N}`, `$b1{N}`, `$r`, `$g`, `$b`, with exact Canary case sensitivity (`$rHEX`, `$gHEX`, `$bHEX`, `$HEX` are case-sensitive; all others ASCII case-insensitive).
- **Screen picker options defaults:** `Format = "$HEX"`, `FormatCtrl = "$r255, $g255, $b255"`, `InfoText = "#$HEX"`, `ShowMagnifier = true`.
- **Screen picker overlay logic:** 15x15 magnifier centered on the pointer (black outside displays), preview placement offset 18 pt right/below (flips left/above near edges, clamped inside window), Ctrl selects `FormatCtrl`, empty format yields no copied text.

## Canary window weaknesses fixed

1. **Pick from screen only grabbed the center pixel in Canary.** Blood hides its own window, reads every display, and opens the picker over all of them. The colors come from the frozen picture, so a moving video or animation holds still while you aim.
2. **Color box and slider only reacted to press in Canary.** Blood tracks pointer press AND drag via pointer capture (`View.on_input`), clamping out-of-bounds drags cleanly just like `color_at`.

## New in Blood

Every item below is **New** and not in ShareX Canary:

1. **OKLCH 7th color mode (New):** Ottosson 2021 Oklab/OKLCH conversion in `f64`. Displays editable L% (`0..100`), C (`0..0.4`), and H° (`0..360`) fields, renders an OKLCH box (chroma across, lightness down) and hue slider, adds a 7th copy format `oklch(L% C H)`, and marks colors whose OKLCH coordinates fall outside sRGB gamut (gamut badge + nearest in-gamut preview).
2. **Contrast checker (New):** compares the current color against a configurable second color using WCAG 2.1 relative luminance. Shows exact ratio (`N.NN:1`), AA normal (`>= 4.5`), AA large (`>= 3.0`), AAA normal (`>= 7.0`), AAA large (`>= 4.5`), and one-click buttons to jump to the nearest passing shade with the same OKLCH hue (searches lightness toward darker or lighter, preferring the smallest OKLCH lightness shift).
3. **OKLCH shades and harmonies (New):** computes a 9-step tint-to-shade ramp (L from `0.95` to `0.15` preserving hue, gamut-mapped to sRGB), complementary (`+180°`), analogous (`-30°`, `0°`, `+30°`), and triadic (`0°`, `+120°`, `+240°`). Every swatch is clickable.
4. **Persistent palette and exports (New):** saves picked colors between runs in `$XDG_DATA_HOME/sharex-blood/color-picker/palette.json` (fallback `~/.local/share/sharex-blood/color-picker/palette.json`). Supports add, remove, clear, and export as CSS custom properties (`:root { --color-1-royal-blue: #3060C0; }`), JSON, and GIMP `.gpl` palette format. Recent colors and screen picker options persist alongside in `state.json`.

   A palette file that cannot be read (damaged, over 4 MiB, not a regular file, or from another version) is reported and never written over; only `clear` starts a new one. Settings that cannot be read are kept as `state.json.bad` and the defaults are used.
5. **Enhanced screen picker (New):** keeps Canary's default (one click, one exact `1x1` pixel) and adds the keys below, live color name and WCAG contrast while aiming, and a swatch strip of the colors picked so far. The contrast is against the last pick, or else the window's comparison color.

   | Key | In the picker |
   |---|---|
   | Click or `Space` | Pick; with `Ctrl` in the second format |
   | Arrows, `Shift`+arrows | Move 1 px or 10 px; a click without moving the pointer keeps the nudged position |
   | `1`, `3`, `5` | Sample `1x1`, `3x3` or `5x5` pixels (average in RGB, rounded half to even) |
   | `Backspace` | Multi-pick: remove the last color |
   | `Enter` | Multi-pick: finish and copy all; with nothing picked yet, pick this pixel |
   | `Escape` | Cancel; nothing changes |
6. **CLI and `--job` interface (New):** full headless automation for conversions, formatting, contrast, harmonies, palette persistence, and picking from the screen.
7. **Pick from clipboard OKLCH fallback (New):** when Canary's `parse_color` returns none, clipboard and contrast input also accept CSS `oklch(L C H)`.

## Screen reading interface

The tool isolates screen reading behind one small interface in `binaries/color-picker/core/screen.blood`:

- `DisplayShot`: `{ name: str, origin_x: i32, origin_y: i32, width_pt: f64, height_pt: f64, scale: f64, pixel_w: u32, pixel_h: u32, rgba: Vec<u8> }`
- `ScreenSnapshot`: `{ displays: Vec<DisplayShot> }`
- `ScreenStatus`: `Ok { snapshot: ScreenSnapshot } | Unavailable { reason: str } | Cancelled | Denied | Unsupported`
- `read_displays() -> ScreenStatus`: reads all displays through `ui.read_screen()` of the Blood fork (patch 10 in its `PATCHES.md`).

Linux reads through the compositor's own capture protocol, the desktop portal (which may ask for permission) or X11. Windows and macOS answer `unsupported` for now: everything else in the tool works there without it.

Overlay logic handles multi-display desktops with negative coordinates and mixed DPI scales: a desktop point `(x, y)` in logical points maps to the matching display's physical pixel `floor((x - origin_x) * scale), floor((y - origin_y) * scale)`, clamped to `0..pixel_w` / `0..pixel_h`. In `magnifier`, surrounding pixels are sampled across display boundaries (black where no display covers a pixel).

## Job request

```json
{ "Contract": 1, "Action": "Convert", "Color": "#FF8000" }
```

- `Contract` is required and must be `1`. Unknown fields are rejected; a known field that the action does not use is ignored. Requests are at most 64 KiB.
- Actions:
  - `Convert`: `{ "Color": "..." }`
  - `Details`: `{ "Color": "..." }`
  - `Format`: `{ "Color": "...", "Pattern": "$HEX", "X": 0, "Y": 0 }`
  - `Contrast`: `{ "Color": "...", "Background": "#FFFFFF" }`
  - `Harmonies`: `{ "Color": "..." }`
  - `PaletteList`: `{}`
  - `PaletteAdd`: `{ "Color": "...", "Name": "..." }` (Name optional)
  - `PaletteRemove`: `{ "Index": 0 }`
  - `PaletteClear`: `{}`
  - `PaletteExport`: `{ "ExportFormat": "css" | "json" | "gpl" }` (default `css`)
  - `ScreenPick`: `{ "Pattern": "$HEX", "PatternCtrl": "$r255, $g255, $b255", "SampleSize": 1, "MultiPick": false }`, all optional; a missing field takes the saved option. It opens the picker and answers when the person is done.

## Job response

Success:
```json
{ "Contract": 1, "Ok": true, "Action": "Convert", "Hex": "#FF8000", ... }
```

`ScreenPick` answers with every pick in order and the text the window would copy. `X` and `Y` are the same desktop coordinates as `$x` and `$y`: logical points over all displays, negative on a display left of or above the first:
```json
{ "Contract": 1, "Ok": true, "Action": "ScreenPick", "Picks": [{ "Hex": "#3060C0", "Rgb": [48, 96, 192], "X": 499, "Y": 420, "Name": "Royal blue", "Ctrl": false }], "Text": "3060C0" }
```

Error:
```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `io-error` | Palette or output file could not be read or written |
| 1 | `cancelled` | The person cancelled the pick or the permission request |
| 1 | `denied` | The desktop refused screen reading |
| 1 | `unsupported` | This platform cannot read the screen yet |
| 1 | `screen-unavailable` | There is no display, or reading it failed |
| 2 | `bad-request` | Malformed request, unknown or missing field, invalid color, or index out of range |
| 2 | `unsupported-contract` | Wrong `Contract` |

## Window layout

Default `960x680`, minimum `740x540`, Blood Sheet Obsidian dark and Parchment light themes.

- **Title strip:** crimson bookmark bar, drop mark, `Color Picker`, `ShareX Blood`, `Dark | Light` tabs.
- **Left picker pane:** mode bar (`Hue`, `Sat`, `Bri`, `Red`, `Green`, `Blue`, `OKLCH`), interactive 2D color box + vertical slider (press and drag), Current and Previous swatches (Previous clickable), out-of-gamut badge when applicable, action buttons (`Copy`, `Pick screen`, `Clipboard`, `+ Palette`), expandable copy-format bar (7 visible buttons), and `Standard | Recent` 32-swatch grid.
- **Right tabbed panel:** `Values` (all 14 Canary fields + OKLCH fields), `Contrast` (WCAG checker + fix buttons), `Harmonies` (ramp + complementary + analogous + triadic), `Palette` (saved colors + export CSS/JSON/GPL), `Screen` (`ScreenColorPickerOptions` + sample size + multi-pick + key hints). A tab taller than the window scrolls.
- Every action is reachable by a visible control. No hidden right-click menus.
- Shortcuts: `Ctrl+Shift+T` toggles theme, `Ctrl+Shift+C` copies all details.

## Intentional differences from Canary

- `Pick from screen` opens the full multi-display overlay instead of capturing the center pixel; says why when the screen cannot be read.
- Color box and slider follow drags via pointer capture, not only initial press.
- `Copy` opens a visible 7-button strip including OKLCH, instead of a 6-item dropdown menu.
- `From clipboard` falls back to CSS `oklch(...)` if Canary's `parse_color` returns none.
- Hex and numeric fields accept edits immediately without requiring a separate Enter press; unparseable drafts do not clobber the current color.
- Recent colors and screen picker options persist in `$XDG_DATA_HOME/sharex-blood/color-picker/state.json` instead of Canary's `ApplicationConfig.json`.
- `Color` window defaults to `960x680` in Blood Sheet instead of Canary's `820x660` card layout.

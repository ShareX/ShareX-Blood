# Image effects contract 1

`image-effects` edits ShareX image effect presets, previews them live on a picture, applies them from the command line or `--job`, and packages or extracts `.sxie` effect packages. It is a standalone program with its own window and needs no running ShareX.

Reference: ShareX Canary `09326ec4872f3ad53250a39ade933405d2e6ea6a` (`crates/sharex-image-effects`, `crates/sharex-core/src/image_effects`, `crates/sharex-app` image effects window). Effect execution lives in `pkg/effects`, drawing in `pkg/draw`, and image loading/saving in `pkg/imaging`.

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens the Image effects window with saved presets and the default sample or blank picture |
| `FILE` or `--file FILE` | Opens the window with `FILE` loaded as the preview picture |
| `--preset FILE` | Loads a preset JSON or `.sxie` file (with `--file` and `--out` runs headless unless `--gui` is given) |
| `--out FILE` | Writes the rendered picture to `FILE` (headless mode) |
| `--overwrite` | Allows `--out` to replace an existing file |
| `--import FILE` | Imports a `.sxie` package into the effects folder (headless) |
| `--export FILE` | Exports the selected preset (from `--preset`) as a `.sxie` package to `FILE` (headless) |
| `--assets DIR` | Asset folder for `--export` or for resolving watermark/background/particle paths |
| `--list-effects` | Prints all 51 supported effect type names and groups as JSON or lines |
| `--job` | Reads one JSON job on stdin (at most 1 MiB), writes one JSON reply on stdout. Takes no other arguments |
| `--version`, `-V` | Prints `image-effects 0.1.0 contract 1` |
| `--help`, `-h` | Shows usage |

Exit codes: `0` done, `1` the work failed, `2` bad arguments or a bad job.

## Job

```json
{
  "Contract": 1,
  "Action": "Apply",
  "File": "input.png",
  "Preset": { "Name": "Demo", "Effects": [ { "$type": "Inverse", "Enabled": true } ] },
  "PresetFile": "",
  "AssetsDir": "",
  "Output": "output.png",
  "Overwrite": true
}
```

Actions:

| Action | Fields | Result |
|---|---|---|
| `Apply` | `File`, `Output`, one of `Preset` or `PresetFile`, optional `AssetsDir`, `Overwrite` | Applies enabled effects in order and saves to `Output` |
| `ImportPackage` | `Package`, `Destination` | Extracts `.sxie` safely into `Destination`, returns sanitized `preset` JSON |
| `ExportPackage` | `Output`, one of `Preset` or `PresetFile`, optional `AssetsDir`, `Overwrite` | Writes `.sxie` archive |
| `Edit` | Optional `File`, `Preset`, `PresetFile` | Opens the window |
| `ListEffects` | None | Returns the 51 effect definitions |

Unknown top-level fields are refused (exit 2).

Reply:

```json
{"contract":1,"ok":true,"action":"applied","path":"output.png","width":640,"height":480}
{"contract":1,"ok":false,"error":{"code":"exists","message":"Output exists; set Overwrite to replace it"}}
```

Error codes: `bad-request`, `unsupported-contract`, `io-error` (exit 2 for request/JSON/stdin errors), `exists`, `load-failed`, `save-failed`, `effect-failed`, `package-failed` (exit 1).

## Window

- Follows Blood Sheet light and dark themes (`Dark` / `Light` tabs in the title bar).
- Left pane: presets list (New, Duplicate, Rename, Delete, Import `.sxie`, Export `.sxie`, Load/Save preset JSON).
- Middle pane: active preset's effects in order (Add effect grouped by Adjustments, Drawings, Filters, Manipulations; toggle On/Off; Move up/down; Duplicate; Remove; Clear; Custom name).
- Right pane: live property editors for the selected effect (integer, float, bool, text, color `#RRGGBB`/`#AARRGGBB`, point/size, margins, font, enum/flags, gradient stops).
- Preview area: live rendered preview computed on a worker thread (`fork`) so the window stays responsive; zoom Fit / 100%, before/after toggle, Open picture, Save picture, Copy result, image dimensions and render time.
- Open and save dialogs use `ui.desktop` with drag-and-drop and typed path fallback.
- Every action is a visible button; no feature depends on a right-click menu.
- Smallest window size: 960 x 620, scrolling cleanly without clipped or overlapping buttons.
- Settings and presets persist in `$XDG_DATA_HOME/sharex-blood/image-effects/presets.json` and `state.json`. A broken file is never overwritten and is reported in the status bar.

## Feature list against Canary

| Feature | State | Notes |
|---|---|---|
| All 15 Adjustments effects | Done | 14/15 byte-exact against Canary (`Hue` max diff 1) |
| All 8 Drawings effects | Done | Text uses `pkg/draw` outliner; `DrawImage` Tile respects opacity; `DrawText` single-pass `%%` |
| All 18 Filters effects | Done | 12/16 deterministic byte-exact; random effects clock-seeded in `image-effects` |
| All 10 Manipulations effects | Done | 6/10 byte-exact; Mitchell/Catmull-Rom cubic sampling |
| Presets JSON read/write, order preserved | Done | Short and full `$type` names accepted |
| `.sxie` Effects Packager import/export | Done | Bounded pure-Blood ZIP, traversal/symlink blocked, missing `Config.json` fails |
| Effect list: add, remove, reorder, on/off, duplicate, custom name | Done | Visible buttons + scroll buttons and mouse wheel |
| Per-effect option editors for every property kind | Done | Color, margins, font, gradient stop editor (add/remove/color/location/mode/preview bar), enum (all choices), flags, scroll controls and wheel |
| Live preview on worker thread, before/after toggle | Done | Never blocks UI |
| Load and save picture (dialogs, drag/drop, path box) | Done | Uses `ui.desktop`; Space/Backspace work in modals and inline editors |
| CLI headless apply, import, export, `--list-effects` | Done | Exit codes 0/1/2; `.sxie` apply keeps extracted `assets_dir` |
| `--job` JSON stdin/stdout | Done | Contract 1; `Edit` loads `PresetFile` and fails cleanly on missing file |
| Dark and light Blood Sheet themes, ShareX icon | Done | `app.rc` + `ShareX.ico` |

## Differences on purpose

- Same effect differences listed in `contracts/effects.md` (text shaping/hinting via `pkg/draw`, smooth-edge coverage on geometric edges, seeded RNG option for deterministic fixtures).
- Unknown effect types in a loaded preset are preserved when saving and skipped when rendering, matching Canary.
- Preset export writes short `$type` names (`"Canvas"`) in `Config.json`, matching Canary's `ImageEffectPackager`.

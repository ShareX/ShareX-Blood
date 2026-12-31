# Image editor contract 1

`image-editor` is the combined ShareX Blood image annotation and layered photo editor. It opens flat pictures and `.sxpe` layered projects in one Blood Sheet window with **Annotate** and **Layers** modes, and needs no running ShareX.

Reference: ShareX Canary (`crates/sharex-annotate`, `crates/sharex-nsh-editor`, `crates/sharex-render`, `crates/sharex-photo-editor`, `crates/sharex-nsh-photo-editor`). Drawing is `pkg/draw`; decoding and picture work is `pkg/imaging`.

## Started with

| Started with | What it does |
|---|---|
| No arguments | Start screen: Open image, Paste, New image, recent files (switchable to Layers mode) |
| `FILE` or `--file FILE` | Opens the picture (`.sxpe` opens directly in Layers mode; flat images open in Annotate mode) |
| `--clipboard` | Opens the picture on the clipboard |
| `new W H [--out FILE.sxpe]` | Creates a blank layered `.sxpe` project (or prints JSON info if `--out` omitted) |
| `flatten INPUT OUTPUT` | Composites all visible layers of an `.sxpe` (or flat image) and exports `OUTPUT` |
| `info INPUT [--json]` | Reports document dimensions and layer list |
| `adjust INPUT --kind KIND [--amount N] --out OUTPUT` | Applies a photo adjustment layer and saves `OUTPUT` |
| `--job` | Reads one JSON job on stdin (at most 1 MiB), writes one JSON reply on stdout. Takes no other arguments |
| `--version`, `-V` | Prints `image-editor 0.6.3 contract 1` |
| `--help`, `-h` | Shows usage |

Exit codes: `0` done, `1` the work failed, `2` bad arguments or a bad job.

## Job

Supports both annotation actions (`Edit`, `Apply`) and layered photo actions (`New`, `Info`, `Flatten`, `Adjust`, `Transform`) under `Contract: 1`:

| Field | Meaning |
|---|---|
| `Contract` | Must be `1` |
| `Action` | `Edit` opens the window. `Apply` draws and saves with no window |
| `File` | Picture to open |
| `Clipboard` | `true` opens the clipboard picture (`Edit` only). Use at most one of `File`, `New`, `Clipboard`; `Apply` needs `File` or `New` |
| `New` | `{"Width", "Height", "Background"}` for an empty picture. 1 to 32768 px a side, at most 64 MP |
| `Output` | Where the result goes. Required for `Apply`. `png jpg jpeg bmp gif tif tiff webp ico` |
| `Overwrite` | `true` allows `Apply` or `Edit` to replace an existing `Output` |
| `Marks` | Marks to draw (`Apply` only), at most 2000 |

Unknown fields (top level, in `New` and in a mark), wrong types and fields that do not go together are refused. A sample job is in `fixtures/image-editor/apply-job.json`.

Reply:

```json
{"contract":1,"ok":true,"action":"saved","path":"/path/to/result.png"}
{"contract":1,"ok":false,"error":{"code":"exists","message":"Output exists; set Overwrite to replace it"}}
```

`action` is `saved`, `copied` or `cancelled`; `path` is empty for the last two. Error codes: `bad-request`, `unsupported-contract`, `io-error` (exit 2 for the first two, and for stdin or JSON trouble), `exists`, `load-failed`, `bad-mark` (exit 1).

### Marks

`Type` is one of `Rectangle`, `Ellipse`, `Line`, `Arrow`, `Freehand`, `Text`, `Balloon`, `Step`, `Picture`, `Highlight`, `SmartEraser`, `Blur`, `Pixelate`, `Magnify`, `Spotlight`, `Eraser`. A field left out takes the tool's default.

| Field | Meaning |
|---|---|
| `X`, `Y`, `Width`, `Height` | The box, in picture pixels. A `Step` is a disc centred on `X`, `Y` (or `Start`) |
| `Start`, `End` | `[x, y]`, in place of the box |
| `Color`, `Fill`, `TextColor` | `#RRGGBB` or `#AARRGGBB` |
| `Thickness` | 0 to 100 |
| `Shadow`, `Bold`, `Italic`, `Underline`, `Ellipse` | true or false |
| `Radius` | Corner radius, 0 to 200 |
| `FontSize` | 1 to 500 |
| `Strength`, `Blur` | 0 to 200 |
| `Rotation` | Degrees |
| `Head` | Arrow head: `Classic`, `Modern`, `Double`, `Basic` or `Line` |
| `Text`, `Number` | Text of a Text or Balloon; number of a Step |
| `Points` | List of `[x, y]` for Freehand, at most 100000 |
| `Tail`, `Curve` | `[x, y]` |
| `File`, `Opacity` | For Picture, at most 16 pictures; opacity 0 to 1 |

## Limits

- Picture files up to 256 MiB; pixels up to `imaging.MAX_PIXELS`. The window shows pictures up to 8192 px a side.
- Text up to 16 KiB a mark.
- Undo: 100 steps and 384 MiB.
- File browser lists at most 2000 entries.

## Switching between Annotate and Layers

- Annotate shows the layered document flattened. Returning without a change keeps every layer as it was.
- Annotations come back as a new `Annotations` layer on top. What they cover, including blurred or pixelated areas, is still in the layers below and in a saved `.sxpe`.
- A change that a layer on top cannot hold (crop, resize, rotate, flip, effects, background) asks before merging the layers. Cancel stays in Annotate. Undo in Layers brings the layers back.
- A document that is a single plain picture is merged without asking.

## Saving

- Save writes to `Output`, or to the file that was opened. Replacing a file needs a visible choice.
- Closing with unsaved work asks: Save, Do not save, Cancel. When that save fails, the close or open is dropped and must be asked for again.
- Opening or dropping a file over unsaved work asks first, for a `.sxpe` project too. Cancel changes nothing.
- Unsaved layers count as unsaved work in Annotate. Saving there writes a flat picture, so the question offers Go to Layers, Do not save and Cancel.
- File drop works on Linux only; the Blood window shell delivers no drops on Windows or macOS.
- Settings (theme, last tool, style per tool, 10 recent files) live in `$XDG_DATA_HOME/sharex-blood/image-editor/state.json`. A broken file is never overwritten. Unknown keys are not kept.

## Keys

`V R E L A F T O N I H W B P M S C` pick tools as in Canary; `X` is the eraser. Ctrl+N, O, S, Shift+S, C, V, Z, Shift+Z, Y, D, P; Ctrl `+`, `-`, `0` zoom. Delete removes a mark, Shift+Delete clears all. Home, End, Page Up, Page Down change order. Arrows nudge (Shift: 10 px). Space turns hand panning on and off; middle drag pans; wheel zooms at the pointer, Shift+wheel moves sideways.

`IMAGE_EDITOR_TIMINGS=1` prints frame and input times to stderr.

## Feature list against Canary

Estimates are build time for one agent, including a test.

### Done

| Area | What |
|---|---|
| Open | File, argument, `--file`, clipboard, `--job`, drag and drop (not tried), new empty picture, recent files |
| Canvas | Fit, 100 percent, wheel zoom at the pointer, pan, redraw only on change |
| Tools | Select, rectangle, ellipse, line, arrow, freehand, text (outline, background), balloon, step, picture from file, highlight, smart eraser, blur, pixelate, magnify, spotlight, crop, eraser |
| Effects | Apply any of the 51 `pkg/effects` effects (by category) directly with undo, or open the picture in `image-effects` from the same folder |
| Background | Image Beautifier via `pkg/effects`: padding, margin, rounded corners, drop shadow, solid color, gradient, or transparent backdrop (single undo step) |
| Styles | Colour, fill, border, thickness, corner, line style, shadow on or off, arrow head, smooth, font size, bold, italic, underline, align, step numbering, tail, strength, ellipse shape; remembered per tool |
| Edit a mark | Move, resize, rotate, curve and tail handles, edit text in place with a caret, duplicate, delete, order, undo and redo |
| Picture | Crop, canvas size, resize, rotate, flip |
| Output | Save, save as, copy, pin (starts `pin-to-screen` from the same folder), unsaved-work question |
| Look | Blood Sheet light and dark, icon |

### Left

| Feature | Estimate | Note |
|---|---|---|
| Image effects favourites and recent | 1 to 2 h | Applying any of the 51 effects and launching `image-effects` are enabled |
| Background image backdrop and smart padding | 1 h | Margin, padding, rounded corners, shadow, solid, gradient and transparent are enabled |
| Upload | 1 h | Needs an uploader in ShareX Blood |
| Emoji stickers and picker | 3 h | Needs colour emoji in `pkg/draw` |
| Cursor stickers | 1 h | Button shown, disabled |
| Toolbar customising, movable and hidden toolbars (Ctrl+H) | 3 h | Button shown, disabled |
| Clone region | 1 h | |
| Cut out | 1 h | |
| Flatten (Ctrl+Shift+F) | 20 min | |
| Copy, cut and paste of a mark | 40 min | Duplicate works today |
| Shadow colour, blur, offset, opacity | 40 min | On or off today |
| Font family choice | 1 h | |
| Screen colour picker and free colour entry in the panel | 1 h | Check what the colour control offers first |
| Canvas size by dragging edges, auto expand, canvas fill option | 1.5 h | |
| Options: quick crop, right click deletes, exit question, zoom to fit on open, auto copy, auto close, window state | 1.5 h | |
| Print | 30 min | `pkg/print` |
| Load from URL, new from screenshot (start screen) | 1 h | |
| After-capture Continue and Cancel buttons | 40 min | `--job` answers on close today |
| Pinch zoom | 30 min | Depends on the toolkit |

## Changes wanted elsewhere

- Toolkit: Linux `ui.desktop.open_files` and `save_file` are stubs (`pkg/ui/desktop/desktop_stub.c`). `image-editor` has its own file browser. A portal based patch is about 3 to 4 h.
- `pkg/draw`: colour emoji (about 3 h) for emoji stickers. Nothing else is needed for the list above.

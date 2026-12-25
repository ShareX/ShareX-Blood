# Photo Editor contract 1

`photo-editor` is a standalone layered raster photo editor with blend modes, adjustment layers, painting/selection tools, transforms, undo/redo history, `.sxpe` project files, CLI, `--job` JSON mode, and its own Blood Sheet window. It requires no running `sharex` process.

Reference: ShareX Canary (`crates/sharex-photo-editor`, `crates/sharex-nsh-photo-editor`).

## Modes

| Command | What it does |
| --- | --- |
| `photo-editor [FILE]` | Opens the Blood Sheet window with `FILE` (`.sxpe` project or flat image), or a blank document. |
| `photo-editor new W H [--out FILE.sxpe]` | Creates a blank layered `.sxpe` project (or prints info if `--out` omitted). |
| `photo-editor flatten INPUT OUTPUT` | Composites all visible layers of an `.sxpe` (or flat image) and exports `OUTPUT` (PNG/JPEG/BMP/WebP/GIF). |
| `photo-editor info INPUT [--json]` | Reports document dimensions, resolution, and layer list. |
| `photo-editor adjust INPUT --kind KIND [--amount N] --out OUTPUT` | Applies a photo adjustment (`BrightnessContrast`, `Exposure`, `HueSaturation`, `Invert`, `Posterize`, `Threshold`, `Desaturate`, `BlackAndWhite`, `PhotoFilter`, `Levels`, `Vibrance`, `ColorBalance`) and saves `OUTPUT`. |
| `photo-editor --job` | Reads one JSON request on stdin, writes one JSON response on stdout. |
| `photo-editor --version`, `-V` | Prints `photo-editor 0.1.0 contract 1`. |

Exit codes: `0` ok, `1` failure, `2` usage/contract error.

## `.sxpe` project archive

A ZIP archive containing `document.json` (`Version: 1`, `Application: "ShareX Photo editor"`, `Width`, `Height`, `Resolution`, `ActiveLayerIndex`, `Layers[]`) and PNG files under `layers/` for pixel layers and masks.

- Entries may be stored or Deflate compressed. Length and CRC are checked.
- Limits: 512 MiB file, 260 MiB per entry, 768 MiB of entries in total, 16 MiB of JSON, 1 GiB of decoded pixels, 256 layers, sides 1 to 32768 and at most 67108864 pixels.
- Offsets, font size, opacity and adjustment values are clamped on load.
- Saving replaces the file atomically, so a failed save keeps the old one.
- Projects made by ShareX Canary use a different, richer `document.json` and cannot be opened yet.

## Window

- Tools: Move, Brush, Eraser, Fill bucket, Gradient (linear or radial, with dithering), Rectangle selection, Text, Eyedropper, Rectangle, Ellipse and Pen shapes.
- Shapes stay vector and combine with New, Add, Subtract, Intersect and Exclude.
- Layers: add, duplicate, delete, reorder, merge down, flatten, lock, show, opacity, blend mode, mask (from the selection, paint, invert, remove).
- Adjustment layers with their settings, crop to selection, resize (keeps the shape or not), rotate, flip, zoom.
- New, Open and dropping a file ask twice when there are unsaved changes.

## Job mode (`--job`)

Actions (`Contract: 1`):
- `New`: `{ "Contract": 1, "Action": "New", "Width": 800, "Height": 600, "Out": "/tmp/doc.sxpe" }`
- `Info`: `{ "Contract": 1, "Action": "Info", "File": "/tmp/doc.sxpe" }`
- `Flatten`: `{ "Contract": 1, "Action": "Flatten", "File": "/tmp/doc.sxpe", "Out": "/tmp/out.png" }`
- `Adjust`: `{ "Contract": 1, "Action": "Adjust", "File": "/tmp/in.png", "Kind": "Invert", "Amount": 0.0, "Out": "/tmp/out.png" }`
- `Transform`: `{ "Contract": 1, "Action": "Transform", "File": "/tmp/in.png", "Op": "Rotate90"|"Rotate180"|"Rotate270"|"FlipH"|"FlipV"|"Resize", "Width": 400, "Height": 300, "Out": "/tmp/out.png" }`

## Canary feature matrix

Hours are rough estimates of agent work.

| Canary feature | State | Hours left |
| --- | --- | --- |
| Layered document: opacity, visibility, lock, offset, reorder, duplicate, merge down, flatten, undo and redo | Implemented | 0 |
| All 30 `LayerBlendMode`s | Implemented | 0 |
| Twelve adjustment layers listed under Modes | Implemented, simpler settings than Canary (no curves, no per channel controls) | 4 |
| Solid fill layers | Implemented | 0 |
| Text layers through `pkg/draw` | Partial: one line, one font, no alignment or per letter styles | 6 |
| Layer masks | Implemented | 0 |
| Shapes with boolean operations | Partial: rectangle, ellipse and polygon fills; no stroke, no shape editing | 4 |
| Pen and vector paths | Partial: the pen makes a freehand polygon; no Bezier anchors or node editing | 8 |
| Brushes | Partial: round brush with size, hardness and strength; no presets, tips, pressure, pencil or mixer | 8 |
| Gradients with dithering | Partial: two colours, linear or radial; no multi stop editor | 3 |
| Selection | Partial: rectangle only; no ellipse, lasso, magic wand, quick or object selection, no feather or modify | 10 |
| Crop, resize, rotate 90/180/270, flip | Partial: no free transform, perspective crop, canvas size or resample choice | 6 |
| `.sxpe` save and load, flat export | Partial: own schema only, Canary projects do not open | 8 |
| Other file formats and save options (quality, TIFF, PSD if Canary has it) | Partial | 3 |
| Compositing off the UI thread | Not built: big pictures can stall the window | 4 |
| Warning when the window is closed with unsaved changes | Not built | 1 |
| Layer groups, alignment, linking | Not built | 6 |
| Layer styles | Not built | 8 |
| Smart objects and smart filters | Not built | 12 |
| Filters (blur, sharpen, noise, distort, stylise and more) | Not built | 16 |
| Retouch tools (clone, healing, patch, smudge, dodge, burn, sponge, red eye) | Not built | 14 |
| Inpainting, colour match, 3D LUT, HDR toning | Not built | 10 |
| Frames, artboards, slices, ruler, notes, counts, samplers, alpha channels, patterns | Not built | 12 |
| Menus, dockable panels, thumbnails, preferences, clipboard, several documents | Not built | 20 |

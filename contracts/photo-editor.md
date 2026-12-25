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

A ZIP archive containing `document.json` (`Version: 1`, `Application: "ShareX Photo editor"`, `Width`, `Height`, `Resolution`, `ActiveLayerIndex`, `Layers[]`) and PNG files under `layers/`, `masks/`, and preserved asset folders.

- Reads and saves **ShareX Canary's `.sxpe` schema** (both C# and Rust golden fixtures in `fixtures/photo-editor/project_cs.sxpe` and `project_rs.sxpe`), and still opens older Blood v1 `.sxpe` files (`Kind: "Pixel"`, `File`, `OpacityPct`, `Shapes`).
- Unknown top-level and per-layer JSON fields (e.g. `Selection`, `Channels`, `Guides`, `Notes`, `Counts`, `CountGroups`, `Samplers`, `Slices`, `Paths`, `WorkPath`, `FontFamily`, `SmartFilters`, `Source`, `Frame`, `Content`) are preserved verbatim via `std.json.DocNode.raw_bytes()`.
- Extra ZIP entries (`smart/*`, `frames/*`, `patterns/*`, `selection/*`, `channels/*`, etc.) are preserved verbatim on round-trip save.
- Entries may be stored or Deflate compressed. Length and CRC are checked.
- Limits: 512 MiB file, 260 MiB per entry, 768 MiB of entries in total, 16 MiB of JSON, 1 GiB of decoded pixels, 256 layers total (including nested group children), group nesting depth up to 32, sides 1 to 32768 and at most 67108864 pixels.
- Masks are unified to document coordinates (`mask_doc = true`) across creation, loading (legacy layer-local masks are shifted to document coordinates), painting, flood fill, and saving.
- Boolean-combined shape layers serialize via `"Shapes"` when no single `vector_path` represents them, and `Nodes` refuses destructive conversion when non-Union boolean operations are present.
- Scalar adjustment layers (`BrightnessContrast`, `Exposure`, `Vibrance`, `HueSaturation`, `Posterize`, `Threshold`, `PhotoFilter`) sync edits into `Adjustment.Values` on edit, save, and load.
- Offsets, font size, opacity and adjustment values are clamped on load.
- Saving replaces the file atomically, so a failed save keeps the old one.

## Window

- Tools: Move, Brush, Pencil (aliased hard edge), Mixer brush (wet/load/mix pigment blending), Eraser, Fill bucket, Gradient (multi-stop with 5 types, reverse, presets and dithering), Rectangle selection, Text, Eyedropper, Rectangle, Ellipse, Pen (Bezier anchors and handles), and Nodes (`PathEdit` anchor/handle/segment editing).
- Shapes keep Bezier curves and boolean ops (`New`, `Add`, `Subtract`, `Intersect`, `Exclude`), plus fill toggle and stroke color, width, alignment (`Outside`, `Center`, `Inside`), and dashed toggle.
- Layers: add pixel/fill/gradient-fill/group, duplicate, delete, reorder, merge down, flatten, group/ungroup/expand/move-into-group (nested child groups and layers are expandable, visibility-toggleable, selectable, and editable in the tree), link/unlink (moves together), clipping mask (clips both regular and adjustment layers to the base layer's alpha), alignment (`L`/`CH`/`R`/`T`/`CV`/`B`), lock, show, opacity, blend mode, mask (from selection, paint, enable/disable, invert, remove), and layer styles (`fx`: Drop Shadow with Dist/Size/Opacity/Color, Stroke with Size/Alignment/Color, Outer Glow, Color Overlay, Inner Shadow with its own Dist/Size/Opacity/Color row).
- Sub-panels (`Add an adjustment layer`, `Brushes`, `Gradient Editor`, `Layer Styles (fx)`, `Curves Editor`) include a visible `Close` button so switching layers never traps a panel open.
- Zoom runs from 10% to 1600% (so small pixel documents are usable with `Nodes`) and resets to 100% on `New`.
- Adjustments: all 12 original adjustments plus Curves (Fritsch-Carlson monotone cubic spline LUT across `RGB`/`R`/`G`/`B`, live preview plot, presets, add/move/delete points), per-channel Levels (`RGB`/`R`/`G`/`B`), Color Balance tonal ranges (`Shadows`/`Midtones`/`Highlights` + preserve luminosity), Channel Mixer (`Red`/`Green`/`Blue` + monochrome), and Gradient Map.
- Brush presets & tip settings panel: 9 built-in presets, tip shape (`Round`, `Square`, `Flat`, `Chisel`, `Speckle`), spacing, roundness, angle, size jitter, scatter, flow, and pressure toggles (live stylus pressure awaiting `pkg/ui` support).
- Compositing runs on a background worker thread with generation coalescing and a live `rendering...` indicator so large images do not stall the window.
- Closing the window with unsaved changes intercepts close (`Shell.on_close`) and shows Save & Close, Discard & Close, and Cancel.
- New, Open and dropping a file ask twice when there are unsaved changes.

## Job mode (`--job`)

Actions (`Contract: 1`):
- `New`: `{ "Contract": 1, "Action": "New", "Width": 800, "Height": 600, "Out": "/tmp/doc.sxpe" }`
- `Info`: `{ "Contract": 1, "Action": "Info", "File": "/tmp/doc.sxpe" }` (reports total layer count including nested groups)
- `Flatten`: `{ "Contract": 1, "Action": "Flatten", "File": "/tmp/doc.sxpe", "Out": "/tmp/out.png" }`
- `Adjust`: `{ "Contract": 1, "Action": "Adjust", "File": "/tmp/in.png", "Kind": "Invert", "Amount": 0.0, "Out": "/tmp/out.png" }`
- `Transform`: `{ "Contract": 1, "Action": "Transform", "File": "/tmp/in.png", "Op": "Rotate90"|"Rotate180"|"Rotate270"|"FlipH"|"FlipV"|"Resize", "Width": 400, "Height": 300, "Out": "/tmp/out.png" }`

## Canary feature matrix

Milestone 1 items are implemented unless a platform/UI limit is noted. Hours are rough estimates of agent work left for Milestone 2.

| Canary feature | State | Hours left |
| --- | --- | --- |
| Layered document: opacity, fill opacity, visibility, lock, offset, reorder, duplicate, merge down, flatten, clipping masks, undo and redo | Implemented | 0 |
| All 30 `LayerBlendMode`s | Implemented | 0 |
| Layer groups (PassThrough/isolated, nested tree, expand/collapse, group/ungroup, move into group), linking (linked move), alignment (`L`/`CH`/`R`/`T`/`CV`/`B`) | Implemented | 0 |
| Layer styles (`fx`: Drop Shadow, Stroke Outside/Center/Inside, Outer Glow, Color Overlay, Inner Shadow) | Implemented | 0 |
| Adjustment layers with Curves (RGB/R/G/B spline + editor), per-channel Levels, Color Balance tonal ranges, Channel Mixer, Gradient Map | Implemented | 0 |
| Solid fill and gradient fill layers | Implemented | 0 |
| Shapes with boolean operations, stroke (color, width, alignment, dashed), and Bezier editing | Implemented | 0 |
| Pen and vector paths (Bezier anchors, smooth/corner mirroring, handle drag, insert on segment, delete anchor, open/close) | Implemented | 0 |
| Brushes (9 presets, 5 tip shapes, spacing, roundness, angle, jitter, scatter, flow, aliased Pencil, Mixer brush, pressure toggles) | Implemented; live stylus pressure waits on `pkg/ui` `InputEvent` | 0 |
| Gradients with multi-stop editor, 5 types (`Linear`, `Radial`, `Angle`, `Reflected`, `Diamond`), presets, reverse, and 8x8 Bayer dithering | Implemented | 0 |
| Layer masks (create from selection, paint, enable/disable, invert, delete, Canary doc-coordinate masks) | Implemented | 0 |
| `.sxpe` save and load (Canary C#/Rust + legacy v1, lossless unknown JSON fields & extra ZIP entries) | Implemented (verified against `project_cs.sxpe` and `project_rs.sxpe`) | 0 |
| Compositing off the UI thread | Implemented (background worker thread + coalescing) | 0 |
| Warning when the window is closed with unsaved changes | Implemented (`Shell.on_close` + Save & Close / Discard & Close / Cancel) | 0 |
| Text layers through `pkg/draw` | Partial: one line, one font, no alignment or per-letter styles | 6 |
| Selection | Partial: rectangle only; no ellipse, lasso, magic wand, quick or object selection, no feather or modify | 10 |
| Crop, resize, rotate 90/180/270, flip | Partial: no free transform, perspective crop, canvas size or resample choice | 6 |
| Other file formats and save options (quality, TIFF, PSD if Canary has it) | Partial | 3 |
| Smart objects and smart filters | Preserved in `.sxpe` round-trip only; not rendered or edited yet | 12 |
| Filters (blur, sharpen, noise, distort, stylise and more) | Not built | 16 |
| Retouch tools (clone, healing, patch, smudge, dodge, burn, sponge, red eye) | Not built | 14 |
| Inpainting, colour match, 3D LUT, HDR toning | Not built | 10 |
| Frames, artboards, slices, ruler, notes, counts, samplers, alpha channels, patterns | Preserved in `.sxpe` round-trip only; not rendered or edited yet | 12 |
| Menus, dockable panels, thumbnails, preferences, clipboard, several documents | Not built | 20 |

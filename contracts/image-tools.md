# Image tools contract 1

`image-tools` bundles ShareX's seven image utility tools into one standalone Blood Sheet window (seven pages), one CLI with a subcommand per tool, and one `--job` contract 1 stdin/stdout protocol. Loading, saving, and image transforms come from `pkg/imaging` (`contracts/imaging.md`), and watermark text drawing comes from `pkg/draw` (`contracts/draw.md`). Neither package is modified by this binary. It needs no running ShareX.

Reference: ShareX Canary (`09326ec4872f3ad53250a39ade933405d2e6ea6a`), `crates/sharex-tools/src/{image_resizer,image_converter,image_combiner,image_splitter,image_thumbnailer,image_watermark,icon_converter}.rs` and their windows in `crates/sharex-nsh-app/src/{tool_image_batch,tool_image_compose}.rs`.

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens the Blood Sheet window with all seven pages (starts on Image Resizer) |
| `--tool resizer\|converter\|combiner\|splitter\|thumbnailer\|watermark\|icon` | Opens the window directly on that tool page |
| `resizer [FILES...] [FLAGS]` | Headless batch resize |
| `converter [FILES...] [FLAGS]` | Headless batch format conversion |
| `combiner FILES... --output PATH [FLAGS]` | Headless combine of 2+ images |
| `splitter FILES... [FLAGS]` | Headless grid split to PNG pieces |
| `thumbnailer [FILES...] [FLAGS]` | Headless cover-cropped JPEG thumbnails |
| `watermark [FILES...] [FLAGS]` | Headless text or image watermark batch |
| `icon FILE --output PATH [FLAGS]` | Headless multi-size `.ico` conversion |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `image-tools 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

Exit codes: `0` done (all succeeded, or batch finished with reported results in `--job`), `1` total failure or any failed item in CLI batch mode or cancelled/window error, `2` bad arguments or bad job request. Diagnostics go to stderr.

## Safety and batch rules

- **Never overwrite a source file silently:** Every tool checks whether the resolved output path equals the source file path (normalized). Unless `--overwrite` (or the visible `Overwrite source` switch) is enabled, that item is skipped and reported as failed.
- **Fault isolation in batches:** A missing, unreadable, corrupt, or refused file is recorded with its error message and the batch continues to the remaining files.
- **Worker thread with progress and cancel:** In the window, batch jobs and previews run on a `fork` worker thread that wakes the UI via a non-blocking socket pair and reports `done / total`, current file, and cancel state.

## Canary options and defaults

### 1. Image Resizer (`resizer`)

| Option | Default | CLI flag | Notes |
|---|---|---|---|
| Mode | `Fit` | `--mode fill\|fit\|stretch` | `Fill`, `Fit`, `Stretch` |
| Width | `1920` | `--width N` | `1..=10000` |
| Height | `1080` | `--height N` | `1..=10000` |
| Format | `Png` | `--format png\|jpg` | `Png`, `Jpeg` |
| JPEG quality | `90` | `--quality N` | `1..=100` |
| Background color | `#FFFFFF` | `--bg #RRGGBB` | Used to flatten JPEG |
| Output folder | First input's folder | `--output-dir PATH` | Created if missing on save |
| Filename template | `$filename_resized` | `--template STR` | Extension forced to `.png`/`.jpg` |
| Overwrite source | `false` | `--overwrite` | Safety rule |

### 2. Image Converter (`converter`)

| Option | Default | CLI flag | Notes |
|---|---|---|---|
| Format | `Png` | `--format png\|jpg\|webp\|gif\|bmp` | `Png`, `Jpeg`, `Webp`, `Gif`, `Bmp` |
| Quality | `90` | `--quality N` | `1..=100` (JPEG, lossy WebP) |
| WebP lossless | `false` | `--webp-lossless` | Lossless vs lossy WebP |
| WebP compression effort | `75` | `--webp-effort N` | `0..=100`; accepted, not exposed by `pkg/imaging` |
| PNG compression level | `1` | `--png-level N` | `0..=9`; `pkg/imaging` offers fast (`0`/no filter) vs adaptive |
| PNG filter | `AllFilters` | `--png-filter all\|none\|sub\|up\|avg\|paeth` | `None` maps to `PngFast`; others to `Png` (limit in `pkg/imaging`) |
| PNG bit depth | `Automatic` | `--png-depth auto\|32\|24` | `Bit24` flattens onto background color |
| BMP bit depth | `Bit24` | `--bmp-depth auto\|32\|24` | `pkg/imaging` writes 32-bit V4 BMP with alpha mask (no 24-bit option yet) |
| JPEG subsampling | `420` | `--jpeg-subsampling 420\|422\|444` | Accepted; `pkg/imaging` has no subsampling knob |
| GIF quality | `Adaptive` | `--gif-quality default\|8bit\|4bit\|grayscale\|adaptive` | `pkg/imaging` uses median-cut 256-color quantizer |
| Background color | `#FFFFFF` | `--bg #RRGGBB` | Used when flattening |
| Output folder | First input's folder | `--output-dir PATH` | |
| Filename template | `$filename_converted` | `--template STR` | Extension forced to format |
| Overwrite source | `false` | `--overwrite` | Safety rule |

### 3. Image Combiner (`combiner`)

| Option | Default | CLI flag | Notes |
|---|---|---|---|
| Orientation | `Vertical` | `--orientation vertical\|horizontal` | |
| Alignment | `LeftOrTop` | `--align start\|center\|end` | Cross-axis; integer division centering matching Canary |
| Spacing | `0` | `--space N` | `0..=1000` |
| Wrap after | `0` | `--wrap N` | `0..=1000` (`0` = no wrapping) |
| Auto fill background | `true` | `--no-auto-fill` | Clears canvas to bottom-right pixel of first image |
| Overwrite source | `false` | `--overwrite` | Safety rule; checked against every input (`OverwriteSource` in `--job`) |
| Output file | Required in CLI | `--output PATH` | Format from extension |

### 4. Image Splitter (`splitter`)

| Option | Default | CLI flag | Notes |
|---|---|---|---|
| Rows | `2` | `--rows N` | `1..=100`; requires `rows > 1 \|\| cols > 1` |
| Columns | `2` | `--cols N` | `1..=100` |
| Output folder | First input's folder | `--output-dir PATH` | Pieces written as `{stem}{i+1}.png` (1-based row-major) |

Truncated integer division (`w / cols`, `h / rows`), leftover right/bottom pixels dropped. Finer-than-image grid fails cleanly with an error instead of creating 0x0 bitmaps.

### 5. Image Thumbnailer (`thumbnailer`)

| Option | Default | CLI flag | Notes |
|---|---|---|---|
| Width | `150` | `--width N` | `1..=10000` |
| Height | `150` | `--height N` | `1..=10000` |
| JPEG quality | `90` | `--quality N` | `1..=100` |
| Output folder | First input's folder | `--output-dir PATH` | |
| Filename template | `$filename_th` | `--template STR` | Extension forced to `.jpg`, flattened on `#FFFFFF` |
| Overwrite source | `false` | `--overwrite` | Safety rule |

Enlarges smaller sources (matching Canary `Math.Max` cover scale, no never-upscale rule here).

### 6. Image Watermark (`watermark`)

| Option | Default | CLI flag | Notes |
|---|---|---|---|
| Type | `Text` | `--type text\|image` | |
| Text | `""` (`"Watermark"` in UI) | `--text STR` | Carriage returns stripped |
| Watermark image | `""` | `--image PATH` | Loaded once per batch |
| Position | `BottomRight` | `--position tl\|tc\|tr\|ml\|c\|mr\|bl\|bc\|br` | 9 positions, C# integer division centering |
| Margin | `24` | `--margin N` | Pixels |
| Opacity | `70` | `--opacity N` | `0..=100` percent |
| Text size | `48` | `--text-size N` | `>= 1` pt |
| Text color | `#FFFFFF` | `--color #RRGGBB` | RGB only; alpha comes from `opacity` |
| Image scale | `25` | `--scale N` | `1..=100` percent of target canvas |
| Rotation | `0` | `--rotate DEG` | Degrees clockwise |
| Format | `Png` | `--format png\|jpg` | |
| JPEG quality | `90` | `--quality N` | `1..=100` |
| Background color | `#FFFFFF` | `--bg #RRGGBB` | Used to flatten JPEG |
| Output folder | First input's folder | `--output-dir PATH` | |
| Filename template | `$filename_watermarked` | `--template STR` | |
| Overwrite source | `false` | `--overwrite` | Safety rule |

### 7. Icon Converter (`icon`)

| Option | Default | CLI flag | Notes |
|---|---|---|---|
| Sizes | `16,32,48,64,128,256` | `--sizes 16,32,...` | Sorted, deduplicated, subset of supported sizes |
| Bit depth | `TrueColor32` | `--depth 32\|8` | `pkg/imaging.encode_icon` supports 32-bit; 8-bit palette limit noted |
| Output file | `{stem}.ico` or `icon.ico` | `--output PATH` | |

## Feature table (updated after verification)

| Tool | Feature | Status |
|---|---|---|
| Resizer | Fill/Fit/Stretch, size, PNG/JPEG, quality, bg, template, batch, CLI, `--job` | Done (CLI, batch fault isolation, overwrite safety, Dark/Light UI seen) |
| Converter | PNG/JPEG/WebP/GIF/BMP, options, template, batch, CLI, `--job` | Done (all 5 output formats verified with `file`, Light UI seen; encoder option gaps below) |
| Combiner | Vertical/Horizontal, alignment, spacing, wrap, auto-fill, reorder, CLI, `--job` | Done (unit tests + CLI 108x48 verified + Light UI seen) |
| Splitter | Rows/cols 1..100, row-major PNG naming, uneven truncate, error on 0px, CLI, `--job` | Done (unit tests + CLI 2x2 + `--job` 2x3 verified + Light UI seen) |
| Thumbnailer | Cover crop (upscales), white flatten, JPEG quality, `$filename_th`, CLI, `--job` | Done (unit tests + CLI 48x48 JPEG verified + Light UI seen) |
| Watermark | Text via `pkg/draw`, image via `pkg/imaging`, 9 positions, margin, opacity, rotation, CLI, `--job` | Done (unit tests + CLI text & image PNG verified + Dark/Light UI seen) |
| Icon Converter | 6 sizes, fit square, save `.ico`, CLI, `--job` (`Palette8` gap in `pkg/imaging`) | Done for 32-bit (CLI 4-entry `.ico` verified + Light UI seen; `Palette8` fails clearly) |
| Shared UI | 7-page Blood Sheet window, Dark/Light, min `740 x 540`, worker progress/cancel, file dialogs + typed path + drag/drop | Done (all 7 pages seen; live portal dialogs, drag/drop, and `740 x 540` window resize not interactively tested) |

## Known limits in `pkg/imaging` / `pkg/draw` (not modified)

- `pkg/imaging`: PNG writer supports `PngFast` (no filter) and `Png` (adaptive), without arbitrary zlib level `0..=9` or explicit `Sub`/`Up`/`Avg`/`Paeth` filter selection.
- `pkg/imaging`: JPEG encoder has no chroma subsampling selector (`4:2:2` / `4:4:4`).
- `pkg/imaging`: BMP writer outputs 32-bit V4 BMP with alpha mask (verified with `file`), without a 24-bit selector.
- `pkg/imaging`: GIF encoder uses one median-cut 256-color quantizer (no `Bit4`, `Grayscale`, or `Adaptive` Sierra Lite choice).
- `pkg/imaging`: WebP encoder has no effort knob for lossless WebP.
- `pkg/imaging`: `encode_icon` supports 32-bit entries only (no 8-bit `Palette8` 6x7x6 cube + indexed 256 PNG).
- `pkg/draw`: Text uses Fontconfig/HarfBuzz/FreeType without Skia hinting, so glyph positions can differ slightly from Canary.

## Job request and response

Request (`stdin`, JSON, max 64 KiB):

```json
{ "Contract": 1, "Tool": "resizer", "Files": ["/abs/a.png"], "OutputDir": "/abs/out", "Width": 800, "Height": 600, "Mode": "fit", "Format": "png" }
```

Tools: `resizer`, `converter`, `combiner`, `splitter`, `thumbnailer`, `watermark`, `icon`.

Response (`stdout`, JSON):

```json
{ "Contract": 1, "Ok": true, "Tool": "resizer", "Succeeded": 1, "Failed": 0, "Outputs": ["/abs/out/a_resized.png"], "Errors": [] }
```

Error response (exit `2` bad request, exit `1` total failure):

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

# Image viewer contract 1

`image-viewer` opens, navigates, inspects, transforms (in memory), copies, saves, and prints images in a standalone Blood Sheet window or via CLI/`--job`. It loads all pictures through `pkg/imaging` (`contracts/imaging.md`) and prints through `pkg/print` (`contracts/print.md`). It needs no running ShareX.

Reference: ShareX Canary (`crates/sharex-nsh-app/src/tool_metadata_viewer.rs`, `flow_quick_actions.rs`, `crates/sharex-core/src/files.rs`) and ShareX-GPUI (`crates/sharex-app/src/image_viewer.rs`, `image_viewer/model.rs`, `print.rs`, `print_window.rs`).

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens the Blood Sheet window with a balanced empty state (`Open image`, `Paste from clipboard`, drag-and-drop prompt, shortcuts reference) |
| `PATH` or `--file PATH` | Opens `PATH` and loads all image files in its folder as the playlist |
| `PATH PATH...` or `--files PATH... [--index N]` | Opens the given image list starting at index `N` (clamped after filtering missing or non-image entries) |
| `--clipboard` | Opens the picture currently on the clipboard (PNG, BMP, WebP, JPEG, GIF) |
| `--fullscreen` | Starts the window in fullscreen mode |
| `--print` | Opens directly into the Print & Print Preview view for the loaded image |
| `--print-to-file OUT` | Renders the loaded image onto a printable page and writes PDF (or PNG for `.png`) atomically without opening a window |
| `--info PATH` | Prints image dimensions, format, file size, folder position, and total count (no window) |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `image-viewer 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

Print-to-file flags: `--paper Letter|A4|Legal|A3|Tabloid`, `--orientation Auto|Portrait|Landscape`, `--margin N` (`0..=1000`), `--copies N` (`1..=999`), `--no-auto-rotate`, `--no-auto-scale`, `--enlarge`, `--center`, `--printer NAME`.

Exit codes: `0` done, `1` failed or cancelled, `2` bad arguments or bad job request. Diagnostics go to stderr.

## Folder ordering and supported formats

Supported extensions (case-insensitive): `jpg`, `jpeg`, `png`, `gif`, `bmp`, `ico`, `webp`, plus `tif` and `tiff` (supported by `pkg/imaging`).

- **Playlist ordering:** Matches NTFS `Directory.GetFiles` behavior deterministically across Linux, Windows, and macOS by sorting file names case-insensitively (ASCII fold, ordinal tie-break). Only regular files are included (directories named like images are skipped).
- **End behavior:** Stops at the first and last image (no wrap, matching Canary/GPUI `SupportWrap = false`).
- **Missing or unlisted target:** Opening a file whose folder cannot be read keeps just that file as a single-item playlist.

## Feature parity against ShareX Canary and ShareX-GPUI

| Feature | Reference | Status in `image-viewer` 0.1.0 |
|---|---|---|
| Open file and folder playlist | Canary, GPUI | Done |
| Open file list on selected index | GPUI | Done |
| Open from clipboard | Canary, GPUI | Done |
| Open file picker | Canary, GPUI | Done (`Open`, `Ctrl+O`) |
| Drag and drop image file | Canary | Done (`UI_EV_FILE_DROP`) |
| Next / Previous / First / Last | GPUI | Done (`Left`/`Right`, `Home`/`End`, `PageUp`/`PageDown`, wheel without Ctrl, `<`/`>` overlay buttons) |
| Zoom fit (down-only), 100%, +, - | Canary, GPUI | Done (`Fit`/`F`/`0`, `1:1`/`1`, `+`/`=`, `-`) |
| Wheel zoom around pointer (1.2x, 10% to 1000%) | GPUI | Done (`Ctrl+wheel`) |
| Middle-click reset zoom | GPUI | Done |
| Pan zoomed image | New on top of GPUI | Done (left-drag, GPU UV-cropped with zero re-upload) |
| Rotate 90 left/right and Flip H/V (in memory) | New on top of GPUI | Done (`R`, `Shift+R`, toolbar; never modifies source file) |
| Fullscreen toggle | GPUI | Done (`F11`, `Escape` leaves fullscreen) |
| Checkerboard / Dark / Light canvas backdrop | GPUI | Done (toolbar toggle) |
| Info / status line (`3 / 10  |  name  |  W x H`) | Canary, GPUI | Done (128-char cap matching GPUI, plus format, size, zoom) |
| Copy image to clipboard | Standard viewer | Done (`Copy`, `Ctrl+C`, PNG via `clipboard_write_png` while window open) |
| Copy file path to clipboard | Standard viewer | Done (`Copy path`, `Ctrl+Shift+C`) |
| Open containing folder | Standard viewer | Done (`Folder`, `reveal_file`) |
| Save As (never overwrites silently) | Standard viewer | Done (`Save as`, `Ctrl+S`, `imaging.save` atomic write) |
| Print & live Print Preview | Canary, GPUI | Done (`Print`, `Ctrl+P`, via `pkg/print` with CUPS + PDF/PNG file export) |
| Pin to screen | ShareX tool | Done when sibling `pin-to-screen` exists, else disabled with reason |
| Inspect metadata | ShareX tool | Done when sibling `metadata` exists, else disabled with reason |
| Scan QR code | ShareX tool | Done when sibling `qr-code` exists, else disabled with reason |
| Edit image | ShareX tool | `Edit` starts `image-editor` from the same folder with the shown file; disabled when it is missing |
| Image effects | ShareX tool | Visible, disabled: `image-effects is not built yet` |
| OCR / recognize text | ShareX tool | Visible, disabled: `ocr is not built yet` |
| Upload image | ShareX tool | Visible, disabled: `uploaders are not built yet` |
| Animated GIF / WebP playback | GPUI | First frame shown via `pkg/imaging`; badge notes animation is pending |
| Blood Sheet Obsidian (dark) & Parchment (light) | ShareX Blood | Done (`Dark | Light` tabs) |

## Intentional differences from GPUI overlay

- **Windowed chrome by default:** Uses a Blood Sheet desktop window (`1280 x 800` default, usable down to `740 x 540`) with every action on a visible control rather than a borderless click-to-close overlay. Left-click drags/pans instead of closing; `Escape` leaves fullscreen; `Ctrl+W` or `Q` closes.
- **Deterministic folder sort:** Uses case-insensitive alphabetical order instead of raw filesystem `read_dir` order so navigation is predictable on Linux.
- **Non-destructive:** Never edits or deletes user image files. Rotate/Flip apply only in memory (Save As writes a chosen path).

## Performance and memory bounds

- **Background decode and neighbor preload:** A dedicated worker task decodes off the UI thread so large images never freeze the window, then wakes `Window.poll` immediately via a non-blocking Unix socket pair (`std.sys.Unix.pair_nonblocking`) registered with `Window.watch_fd` (`window/worker.blood`). After showing index `i`, it preloads `i + 1`, `i - 1`, and `i + 2` in the background.
- **Bounded LRU cache:** Holds decoded `image.Image` entries up to `192 MiB` of pixel data (always keeping at least the current image), evicting the entry farthest from the current index first.
- **Zero-upload 4K pan and zoom:** The current image uploads once to a GPU texture (downscaled only if a side exceeds the GPU limit of 8192 px). Panning and zooming adjust the `ImageInst` screen rect and normalized UV coordinates directly with zero CPU resampling or re-upload.
- **Idle CPU:** When nothing is loading, animating, or showing a timed toast, the event loop sleeps in `Window.poll` until input or a worker completion event arrives.

## Settings storage

Saved atomically in `$XDG_DATA_HOME/sharex-blood/image-viewer/state.json` (fallback `$HOME/.local/share/sharex-blood/image-viewer/state.json`): theme (`Dark`/`Light`), canvas backdrop (`Checker`/`Dark`/`Light`), and print settings (`Margin`, `AutoRotateImage`, `AutoScaleImage`, `AllowEnlargeImage`, `CenterImage`, `PaperSize`, `Orientation`, `Copies`, `Printer`). Unknown JSON fields are preserved verbatim. A broken `state.json` is reported and never overwritten.

## Job request and response

Request (`stdin`, JSON, max 64 KiB):

```json
{ "Contract": 1, "Action": "OpenFile", "File": "/abs/path/photo.png" }
```

Actions:
- `OpenFile` (`File`, optional `Fullscreen`, `Print`)
- `OpenFiles` (`Files`, optional `Index`, `Fullscreen`)
- `OpenClipboard` (optional `Fullscreen`)
- `GetInfo` (`File`)
- `PrintToFile` (`File`, `Output`, optional `PaperSize`, `Orientation`, `Margin`, `Copies`, `AutoRotateImage`, `AutoScaleImage`, `AllowEnlargeImage`, `CenterImage`)

Response (`stdout`, JSON):

```json
{ "Contract": 1, "Ok": true, "Action": "GetInfo", "File": "/abs/path/photo.png", "Width": 1920, "Height": 1080, "Format": "png", "FileBytes": 123456, "Position": 3, "Total": 10 }
```

Error response:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

Error codes:
- Exit `1`: `load-failed`, `clipboard-empty`, `open-failed`, `io-error`, `print-failed`, `no-printer`, `unsupported`
- Exit `2`: `bad-request`, `unsupported-contract`

## Platform and toolkit notes

- `clipboard_read_png` and `clipboard_write_png` work only while a window is open on Linux. Before opening a window, `--clipboard` reads named formats (`image/png`, `image/bmp`, `image/webp`, `image/jpeg`, `image/gif`) via `clipboard_formats` / `clipboard_read_format`.
- Zero-upload UV cropping writes the `ImageInst` directly into `win.core.fb.images` before `win.present`. An optional Blood fork patch can expose `View.image_uv` so views declare UV crops directly.
- Optional Blood fork patch for nearest-neighbor magnification above 200% (`wgpu_linux.c` already creates a `nearest` sampler).
- Multi-frame GIF/WebP animation requires multi-frame decoding in `pkg/imaging`.
- Windows `app.rc` embeds `docs/assets/ShareX.ico`.

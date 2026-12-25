# QR Code contract 1

`qr-code` turns UTF-8 text into a QR code image (PNG, JPEG, BMP, or SVG) and scans images for QR codes and linear (1D) and 2D barcodes.

| Started with | What it does |
|---|---|
| No arguments | Opens its standalone Blood Sheet window |
| `--scan-screen` | Opens the window and immediately scans the full screen |
| `--scan-region` | Opens the window and picks a screen region to scan |
| `--scan-file FILE` | Opens the window and immediately scans image `FILE` |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `qr-code 0.1.0 contract 1` |
| `generate ...` | Generates a QR code from text and writes PNG/JPEG/BMP/SVG (to `--output FILE` or stdout) |
| `scan FILE` | Scans an image file for QR codes and barcodes and writes decoded texts to stdout (one per line, or JSON with `--json`) |
| `check ...` | Checks whether text fits Canary's QR code limit (1 to 2952 UTF-8 bytes) |

All JSON is plain UTF-8 without a byte order mark. Diagnostics go to stderr and are for people. A closed stdout ends the program quietly.

## Canary reference features, inputs, limits, and barcode formats

Reference: `ShareX/ShareX-Canary` (`develop` commit `57405976191d4c0016de985d4dc45705eb9aae6a`), files `crates/sharex-tools/src/qr_code.rs` and `crates/sharex-nsh-app/src/tool_qr_code.rs`, plus `ShareX/ShareX-GPUI` `crates/sharex-app/src/qr_code_window.rs`. Uses `rxing 0.9.4` with features `encoders`, `decoders`, `full_barcode_format_support`, `multi_barcode_readers`, `encoding_rs`. The barcode scan goldens were captured later from commit `eeed78a2729cb8668c70b5257b222263434f28da`, where both files are unchanged.

### Features, inputs, and limits

| Canary feature | Input / limit | Status in `qr-code` 0.1.0 |
|---|---|---|
| `check_content(text)` | Non-empty UTF-8, `1..=2952` bytes (bytes, not characters; Version 40-L with ECI 26 UTF-8 header fits 2952 bytes) | Done |
| `generate(text, size)` | `QR_CODE`, error correction `L`, `CharacterSet: UTF-8` (emits ECI 26 for Byte mode; Numeric/Alphanumeric omit ECI), `Margin: 1` module, black `#000000` on white `#FFFFFF` | Done |
| Output scaling | `qr = modules + 2 * margin`, `out = max(size, qr)`, `multiple = out / qr`, `pad = (out - modules * multiple) / 2` | Done |
| Window size control | `0` = auto (`360` px output, clamped up to `modules + 2 * margin`), or `64..=2048` step `64` px | Done |
| Save as PNG, JPEG, BMP, SVG | Suggested filename: first 80 chars, control and `< > : " / \ \| ? *` replaced with `_`, trimmed, fallback `qr-code.png`. Confirms before overwriting an existing file; rejects mismatched extension/format (e.g. `.svg` with PNG selected). | Done |
| `scan(image)` luminance | `BGRA/RGBA` to luma: `(19562*R + 38550*G + 7424*B) >> 16`, blended onto white by alpha | Done |
| `scan(image)` multiple & inverted | Multiple codes per image, rotated codes, `AlsoInverted`, non-empty, deduplicated, rxing's order | Done (all 19 formats Canary returns, including Kanji/Shift-JIS, Big5, GB18030, EUC-KR, and QR Hanzi mode) |
| Window `Scan image...` | Open PNG, JPEG, BMP, GIF, WebP, QOI, PPM via bounded pure-Blood decoder (`pkg/image`) | Done (scrolling in-window browser with Home, Up, Show hidden) |
| Window `Scan screen` | Full desktop capture | Done (`ui.read_screen`, Blood fork patch 10; says so when the desktop cannot be captured) |
| Window `Scan region...` | Interactive region capture | Done (frozen picture over each display; drag to pick, Escape cancels) |
| Window `Copy image` | Copy rendered QR image to clipboard | Done (PNG, Blood fork patches 5 and 11) |
| Window `Upload` | Upload rendered QR image | Done (saves PNG to temp file and launches `uploader FILE --start` detached) |
| Window `Copy text` / `Paste text` | Copy or paste UTF-8 text via `pkg/ui` clipboard | New convenience on top of Canary |
| Window `Dark` / `Light` theme | Blood Sheet Obsidian / Parchment palettes | New (matches `docs/theme.md`) |

### Barcode formats accepted by Canary's `scan`

Canary calls `rxing::helpers::detect_multiple_in_luma_with_hints` with `full_barcode_format_support` enabled:

| Group | Format | Status in `qr-code` 0.1.0 |
|---|---|---|
| 2D | `QR_CODE` (Model 2, versions 1–40, normal, rotated, inverted, mirrored, Kanji mode 8, Hanzi mode 13, ECI 20/28/29/30/32, unlabelled Shift-JIS) | Done |
| 2D | `MICRO_QR_CODE` | Done |
| 2D | `RECTANGULAR_MICRO_QR_CODE` | Done |
| 2D | `DATA_MATRIX` | Done |
| 2D | `AZTEC` | Done |
| 2D | `PDF_417` | Done |
| 2D | `MAXICODE` | Done |
| 1D | `EAN_13` | Done |
| 1D | `EAN_8` | Done |
| 1D | `UPC_A` | Done |
| 1D | `UPC_E` | Done |
| 1D | `UPC_EAN_EXTENSION` | Not returned by Canary (see evidence below); an add-on beside EAN/UPC leaves the main number unchanged |
| 1D | `CODE_39` | Done |
| 1D | `CODE_93` | Done |
| 1D | `CODE_128` | Done |
| 1D | `ITF` | Done |
| 1D | `CODABAR` | Done |
| 1D | `RSS_14` | Done |
| 1D | `RSS_EXPANDED` | Done |
| 1D | `TELEPEN` | Done |
| 1D | `DXFilmEdge` | Not returned by Canary (see evidence below) |

Every barcode format returned by Canary's `scan` is now implemented and tested against golden fixtures.

Evidence for what Canary returns: a temporary program outside the repo ran Canary's `scan` (same luminance, `TryHarder` and `AlsoInverted`, no format list) on images made with zint 2.16.0. It returned text for all 19 formats marked Done above (RSS forms stacked and unstacked). It returned nothing for 24 DXFilmEdge variants, although the same images decode when `PossibleFormats` names DXFilmEdge, so Canary's call never reaches that reader. A UPC/EAN extension on its own returned nothing. Micro PDF417, Aztec runes, RSS Limited, Code 11 and MSI also returned nothing and are not listed.

Text forms match Canary: Codabar without start and stop letters, Code 39 without extended mode, EAN/UPC without the add-on, RSS-14 as 14 digits (15 when rxing's own value overflows 14), RSS Expanded as GS1 element text.

## `--job` JSON protocol

Read one JSON object on stdin (at most 1 MiB). Unknown fields are rejected so typos never pass silently. The job never reads or writes `QRCode.json`.

### Generate request

```json
{
  "Contract": 1,
  "Action": "generate",
  "Text": "https://getsharex.com",
  "Size": 256,
  "Format": "png",
  "OutputPath": "/tmp/qr.png"
}
```

- `Contract` (required, integer `1`), `Action` (required, `"generate"` | `"scan"` | `"check"`).
- `Text` (required for `generate` and `check`, UTF-8 string).
- `Size` (optional, default `360`; `0` means `360`; otherwise clamped to `64..=2048` unless smaller than the QR matrix + quiet zone, in which case output expands to `modules + 2 * margin`).
- `Format` (optional, default derived from `OutputPath` extension, else `"png"`; one of `"png"`, `"jpg"`, `"jpeg"`, `"bmp"`, `"svg"`).
- `OutputPath` (optional for `generate`; if present, writes atomically and returns `OutputPath`; if absent, returns `Content` for `"svg"` or `ContentBase64` for raster formats). Explicit known image extension in `OutputPath` that disagrees with `Format` is rejected with `unsupported-format` (exit code `2`).

### Generate response

```json
{
  "Contract": 1,
  "Ok": true,
  "Action": "generate",
  "Format": "png",
  "Width": 256,
  "Height": 256,
  "Version": 2,
  "Modules": 25,
  "Mask": 3,
  "ErrorCorrection": "L",
  "Margin": 1,
  "SuggestedName": "https___getsharex.com.png",
  "OutputPath": "/tmp/qr.png"
}
```

When `OutputPath` is omitted, `ContentBase64` (for PNG/JPEG/BMP) or `Content` (for SVG) replaces `OutputPath`.

### Scan request

```json
{
  "Contract": 1,
  "Action": "scan",
  "ImagePath": "/tmp/photo.png"
}
```

### Scan response

```json
{
  "Contract": 1,
  "Ok": true,
  "Action": "scan",
  "Results": ["https://getsharex.com"],
  "Count": 1
}
```

### Check request / response

```json
{ "Contract": 1, "Action": "check", "Text": "hello" }
```

```json
{ "Contract": 1, "Ok": true, "Action": "check", "Valid": true, "ByteLength": 5, "MaxBytes": 2952 }
```

### Error response

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "invalid-content", "Message": "Text must be between 1 and 2952 UTF-8 bytes" } }
```

## Typed CLI

```text
qr-code                                  # Open standalone window
qr-code --version                        # Print "qr-code 0.1.0 contract 1"
qr-code --job                            # One JSON request on stdin, JSON response on stdout
qr-code generate TEXT [--size N] [--format png|jpg|jpeg|bmp|svg] [--output FILE]
qr-code scan FILE [--json]
qr-code check TEXT
```

Option `--personal-folder DIR` selects the settings folder for window mode (default: path in `Documents/ShareX/PersonalPath.cfg`, else `Documents/ShareX`).

## Exit codes

| Exit code | Error codes | Meaning |
|---|---|---|
| `0` | | Done |
| `1` | `invalid-content`, `encode-failed`, `image-not-found`, `image-invalid`, `image-too-large`, `write-failed` | The requested operation failed |
| `2` | `bad-request`, `unsupported-contract`, `unsupported-action`, `unsupported-format` | The request or CLI arguments are invalid |

No QR code found in a valid image is **exit code `0`** with `Results: []`, `Count: 0` (matching Canary's empty `Vec<String>`).

## Pixel comparison note

Generate parity against ShareX Canary is verified by comparing **decoded RGBA pixels** (and QR version, module count, mask pattern, margin, and dimensions), **not raw PNG file bytes**, because PNG compression levels and encoder metadata differ between Rust's `image` crate and Blood's `pkg/image`.

## Input safety limits

Image files are untrusted input:
- Max encoded file size: **32 MiB** (`33,554,432` bytes).
- Max decoded dimensions: **16,777,216 pixels** (e.g. `4096 × 4096`), checked in the header before pixel allocation via `image.Caps`.
- Only regular files are opened for image scanning and settings reads (checked with `stat_follow_os` before `open_os`), so named pipes (FIFOs), sockets, devices, and folders fail cleanly with `image-invalid` (exit code `1`) instead of hanging.
- Damaged or truncated files fail cleanly with `image-invalid` (exit code `1`), never crashing.
- Finder pattern candidate sets are capped so adversarial noise images finish promptly. One QR search samples at most 400 finder triples from the picture.
- A MaxiCode circle check stops at a run longer than twice the radius.
- The search for further codes stops after 4 levels of sub-regions.
- RSS Expanded keeps at most 64 candidate pairs and 25 partial rows, and spends at most 20,000 search steps.
- Data Matrix scan lines run from the middle of the picture to its edges; line trace iterations stop at 2,000, and gap trace steps at 2,000; MaxiCode caps circle candidates at 128 and tries the top 8.
- A 16 megapixel noise picture finishes promptly (see verification notes); the window shows no progress while it scans.

## Settings file and single instance

The window shares `QRCode.json` in ShareX's personal folder (`{ "QRCodeSize": 0 }`). One window runs per personal folder using `QRCode.window.lock`; starting a second prints a line to stderr and exits `0`. CLI and `--job` are not locked.

## Intentional differences from Canary

1. Output PNG comparison is on decoded pixels, not compressed PNG file bytes.
2. `Upload` stays visible but disabled with a plain reason until the Wave 5 `uploader` lands.
3. `Copy text` and `Paste text` buttons use Blood's existing UTF-8 text clipboard API.
4. `qr-code` provides a standalone window, `--job`, typed CLI, `--version`, and `QRCode.json` single-instance locking.
5. The window content editor is a pure multi-line editor preserving `\n` and `\r\n` verbatim across typing, pasting, navigation, deletion, and live QR regeneration, with vertical scrolling for long text.
6. Saving checks extension/format agreement (refusing e.g. `.svg` with PNG selected), keeps errors visible inside the save dialog (not behind the dimmed backdrop), and asks confirmation before overwriting an existing file.
7. The window renders the live QR preview as an uploaded GPU image (`View.image`) so large codes (up to version 40, 177×177 modules) never hit the 128-triangle canvas limit.
8. The disabled `Upload` button shows its reason as visible text in the footer.
9. `Scan region` picks a rectangle inside one display, does not snap to windows, and ignores a drag smaller than 4 pixels on either side. Neither program hides its own window before reading the screen.
10. A desktop picture over 67,108,864 pixels is refused with a message.
11. The text editor wraps long lines and has undo and redo (the usual command key with `z` and `y`), drag selection, Shift+click, and Ctrl+Home / Ctrl+End to jump to the start or end of the whole text.
12. When the reference search finds nothing at all, one extra QR try uses a single threshold for the whole picture.
13. 16 bit images are reduced to 8 bits by `pkg/image` by keeping the high byte, while Canary's image library rounds. Pixels can differ by one level, which only matters for borderline pictures such as pure noise.
14. Big5 (ECI 28, including combining marks and HKSCS astral characters), GB18030 (ECI 29 and 32, including GBK/GB2312 and 4-byte astral characters, plus QR Hanzi mode 13), and EUC-KR (ECI 30, including CP949 Hangul extensions) decode via compact tables generated from `encoding_rs` 0.8.44.
15. MaxiCode searches rotated orientation triads across 2-degree increments (`0..358` degrees) and 5 estimated scale factors (`0.065, 0.069, 0.07, 0.075, 0.08`), filters and deduplicates bullseye center candidates (matching rxing's center std-dev and area variance), and keeps an unrotated + bounding-box fallback.
16. **New behaviour (reads more valid codes than Canary):** in two measured 248-image zint comparison sets (seeds 7 and 42), `qr-code` matched every code Canary read in those two sets, invented no text in them, and also decoded additional valid symbols that Canary missed: inverted large Aztec (`aztec_1500_inv`), rotated and scaled-down MaxiCode (`maxi_10_rot180`, `maxi_15_rot180`, `maxi_80_scale60`, `maxi_85_scale60`), and blurred/tilted/scaled-down rMQR (9 images in seed 7, 12 images in seed 42).
17. **Window scan status & save errors:** after scanning an image, screen, or region, the status line counts `code` or `codes` (singular/plural) instead of `QR code(s)`. Save validation and write errors appear only inside the save dialog (not duplicated in the footer). Text above 2952 UTF-8 bytes shows a "Text is too long" message in the preview pane.
18. Damaged PDF417 symbols are read less well than in Canary. The reader does not retry error correction with other values for uncertain codewords.

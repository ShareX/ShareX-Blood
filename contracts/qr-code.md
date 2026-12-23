# QR Code contract 1

`qr-code` turns UTF-8 text into a QR code image (PNG, JPEG, BMP, or SVG) and scans images for QR codes.

| Started with | What it does |
|---|---|
| No arguments | Opens its standalone Blood Sheet window |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `qr-code 0.1.0 contract 1` |
| `generate ...` | Generates a QR code from text and writes PNG/JPEG/BMP/SVG (to `--output FILE` or stdout) |
| `scan FILE` | Scans an image file for QR codes and writes decoded texts to stdout (one per line, or JSON with `--json`) |
| `check ...` | Checks whether text fits Canary's QR code limit (1 to 2952 UTF-8 bytes) |

All JSON is plain UTF-8 without a byte order mark. Diagnostics go to stderr and are for people. A closed stdout ends the program quietly.

## Canary reference features, inputs, limits, and barcode formats

Reference: `ShareX/ShareX-Canary` (`develop` commit `57405976191d4c0016de985d4dc45705eb9aae6a`), files `crates/sharex-tools/src/qr_code.rs` and `crates/sharex-nsh-app/src/tool_qr_code.rs`, plus `ShareX/ShareX-GPUI` `crates/sharex-app/src/qr_code_window.rs`. Uses `rxing 0.9.4` with features `encoders`, `decoders`, `full_barcode_format_support`, `multi_barcode_readers`, `encoding_rs`.

### Features, inputs, and limits

| Canary feature | Input / limit | Status in `qr-code` 0.1.0 |
|---|---|---|
| `check_content(text)` | Non-empty UTF-8, `1..=2952` bytes (bytes, not characters; Version 40-L with ECI 26 UTF-8 header fits 2952 bytes) | Done |
| `generate(text, size)` | `QR_CODE`, error correction `L`, `CharacterSet: UTF-8` (emits ECI 26 for Byte mode; Numeric/Alphanumeric omit ECI), `Margin: 1` module, black `#000000` on white `#FFFFFF` | Done |
| Output scaling | `qr = modules + 2 * margin`, `out = max(size, qr)`, `multiple = out / qr`, `pad = (out - modules * multiple) / 2` | Done |
| Window size control | `0` = auto (`360` px output, clamped up to `modules + 2 * margin`), or `64..=2048` step `64` px | Done |
| Save as PNG, JPEG, BMP, SVG | Suggested filename: first 80 chars, control and `< > : " / \ \| ? *` replaced with `_`, trimmed, fallback `qr-code.png`. Confirms before overwriting an existing file; rejects mismatched extension/format (e.g. `.svg` with PNG selected). | Done |
| `scan(image)` luminance | `BGRA/RGBA` to luma: `(19562*R + 38550*G + 7424*B) >> 16`, blended onto white by alpha | Done |
| `scan(image)` multiple & inverted | Multiple codes per image, rotated and mirrored codes, `AlsoInverted`, non-empty, deduplicated in first-seen order | Partial (QR Code Model 2; Kanji mode and Shift-JIS decoding missing) |
| Window `Scan image...` | Open PNG, JPEG, BMP, GIF, WebP, QOI, PPM via bounded pure-Blood decoder (`pkg/image`) | Done (scrolling in-window browser with Home, Up, Show hidden) |
| Window `Scan screen` | Full desktop capture | Missing (disabled with plain reason; no desktop capture API in Blood `pkg/ui` or `std`) |
| Window `Scan region...` | Interactive region capture | Missing (disabled with plain reason; no desktop capture API in Blood `pkg/ui` or `std`) |
| Window `Copy image` | Copy rendered QR image to clipboard | Missing (disabled with plain reason; Blood `pkg/ui` clipboard is UTF-8 text only) |
| Window `Upload` | Upload rendered QR image | Missing (disabled with plain reason; Wave 5 `uploader` not built yet and TLS is unaudited) |
| Window `Copy text` / `Paste text` | Copy or paste UTF-8 text via `pkg/ui` clipboard | New convenience on top of Canary |
| Window `Dark` / `Light` theme | Blood Sheet Obsidian / Parchment palettes | New (matches `docs/theme.md`) |

### Barcode formats accepted by Canary's `scan`

Canary calls `rxing::helpers::detect_multiple_in_luma_with_hints` with `full_barcode_format_support` enabled:

| Group | Format | Status in `qr-code` 0.1.0 |
|---|---|---|
| 2D | `QR_CODE` (Model 2, versions 1–40, normal, rotated, inverted, mirrored) | Partial (Kanji mode 8 and Shift-JIS decoding missing: Kanji mode and ECI 20 return no result, unlabelled Shift-JIS bytes come back as wrong Latin-1 text) |
| 2D | `MICRO_QR_CODE` | Missing |
| 2D | `RECTANGULAR_MICRO_QR_CODE` | Missing |
| 2D | `DATA_MATRIX` | Missing |
| 2D | `AZTEC` | Missing |
| 2D | `PDF_417` | Missing |
| 2D | `MAXICODE` | Missing |
| 1D | `EAN_13` | Missing |
| 1D | `EAN_8` | Missing |
| 1D | `UPC_A` | Missing |
| 1D | `UPC_E` | Missing |
| 1D | `UPC_EAN_EXTENSION` | Missing |
| 1D | `CODE_39` | Missing |
| 1D | `CODE_93` | Missing |
| 1D | `CODE_128` | Missing |
| 1D | `ITF` | Missing |
| 1D | `CODABAR` | Missing |
| 1D | `RSS_14` | Missing |
| 1D | `RSS_EXPANDED` | Missing |
| 1D | `TELEPEN` | Missing |
| 1D | `DXFilmEdge` | Missing |

Every missing format is named explicitly here and will remain tracked until implemented.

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
- Finder pattern candidate sets are capped so adversarial noise images finish promptly.

## Settings file and single instance

The window shares `QRCode.json` in ShareX's personal folder (`{ "QRCodeSize": 0 }`). One window runs per personal folder using `QRCode.window.lock`; starting a second prints a line to stderr and exits `0`. CLI and `--job` are not locked.

## Intentional differences from Canary

1. Output PNG comparison is on decoded pixels, not compressed PNG file bytes.
2. Only `QR_CODE` Model 2 is decoded in `0.1.0`; the 20 other barcode formats accepted by Canary's `rxing` are listed as missing above.
3. Screen capture, region capture, image clipboard copy, and upload buttons remain visible but disabled with plain reasons until Blood adds desktop capture / image clipboard APIs and Wave 5 `uploader` lands.
4. `Copy text` and `Paste text` buttons use Blood's existing UTF-8 text clipboard API.
5. `qr-code` provides a standalone window, `--job`, typed CLI, `--version`, and `QRCode.json` single-instance locking.
6. The window content editor is a pure multi-line editor preserving `\n` and `\r\n` verbatim across typing, pasting, navigation, deletion, and live QR regeneration, with vertical scrolling for long text.
7. `QR_CODE` decoding supports normal, rotated, inverted, and mirrored codes; Kanji mode (mode 8) and Shift-JIS are not yet implemented. Kanji mode and bytes labelled ECI 20 return no result. Unlabelled Shift-JIS bytes are not detected: they are not valid UTF-8, so they are read as ISO-8859-1 and come back as wrong text.
8. Saving checks extension/format agreement (refusing e.g. `.svg` with PNG selected), keeps errors visible inside the save dialog (not behind the dimmed backdrop), and asks confirmation before overwriting an existing file.
9. The window renders the live QR preview as an uploaded GPU image (`View.image`) so large codes (up to version 40, 177×177 modules) never hit the 128-triangle canvas limit.
10. Disabled footer actions (`Copy image`, `Upload`) display their disabled reasons as visible text in the footer.
11. Known editor limits in `0.1.0`: a very long single line is cut off with `...` instead of wrapping or scrolling sideways (the QR code still holds the full text), a partial selection highlights the whole line, and undo, mouse drag selection and Shift+click are not implemented yet.

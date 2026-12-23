# Metadata fixtures

Expected outputs captured by building and running ShareX Canary's unmodified `sharex-tools` metadata code from commit `574059761` (`crates/sharex-tools/src/metadata/*.rs`, plus `replace_file`, `restore_file_times_and_attributes`, `open_exclusive`, and `LINE_ENDING = "\n"` from `crates/sharex-tools/src/sys/unix.rs`) in a scratch Cargo crate under `/tmp/canary-meta-capture` (with `chrono = "=0.4.46"`, `flate2 = "=1.1.11"`, `roxmltree = "=0.21.3"`, `serde_json = "=1.0.157"`).

Timezone was pinned with `TZ=UTC` when running the capture. `File System` rows (`Created`, `Modified`) depend on the host filesystem copy timestamps, so each `*.expected.json` records all non-`File System` rows in `read`, the matching `build_text` output in `text`, `can_strip`, `strip_ok`, `strip_error`, and `stripped_file` (relative to `fixtures/metadata/`).

No private data is included: `full.jpg` and `full.png` are copied from ShareX Canary's own `crates/sharex-tools/tests/fixtures/metadata/`, and every other file is synthetically constructed byte-by-byte.

## Files

| File | Format / case | Strippable |
|---|---|---|
| `full.jpg` | JPEG with EXIF, GPS, XMP, IPTC, Adobe APP14, comment, ICC profile | Yes (`stripped/full.jpg`) |
| `full.png` | PNG with eXIf, tEXt/zTXt/iTXt, XMP, ICC profile, pHYs, tIME | Yes (`stripped/full.png`) |
| `sample.gif` | GIF89a with NETSCAPE2.0 loop, XMP DataXMP, empty comment, comment, plain text, 1 frame | Yes (`stripped/sample.gif`) |
| `sample.bmp` | 2 x 2 top-down 24-bit BMP (`BITMAPINFOHEADER`) | No |
| `sample.tif` | Little-endian TIFF with `Make = Canon` | No |
| `sample.ico` | Windows icon with 16 x 16 and 256 x 256 entries | No |
| `sample.cur` | Windows cursor with 16 x 16 and 256 x 256 entries | No |
| `sample.webp` | Lossless VP8L WebP with VP8X, ANIM, ANMF, EXIF, XMP | Yes (`stripped/sample.webp`) |
| `lossy.webp` | Lossy VP8 WebP (no metadata to remove) | Yes (`stripped/lossy.webp`) |
| `sample.avi` | RIFF AVI with `LIST INFO INAM` | Yes (`stripped/sample.avi`) |
| `sample.mp4` | ISO BMFF MP4 (`isom`) with `moov/udta/©nam` | Yes (`stripped/sample.mp4`) |
| `sample.mov` | QuickTime MOV (`qt  `) with `moov/udta/©nam` | Yes (`stripped/sample.mov`) |
| `sample.heic` | HEIF still image (`heic`) with `moov/udta/©nam` | No |
| `sample.webm` | Matroska/WebM EBML with Info Title and Muxing Application | Yes (`stripped/sample.webm`) |
| `sample.wmv` | ASF/WMV with Content Description Title | Yes (`stripped/sample.wmv`) |
| `notes.txt` | Unknown format | No |
| `bad_len.jpg` | Damaged JPEG: APP1 segment length 65535 past EOF | Strip fails |
| `bad_len.png` | Damaged PNG: `tEXt` chunk length `u32::MAX` past EOF | Strip fails |
| `bad_len.webp` | Damaged WebP: `EXIF` chunk length `u32::MAX` past EOF | Strip fails |
| `cut_comment.gif` | Damaged GIF: comment sub-block truncated past EOF | Strip fails |
| `oversized.ico` | Damaged ICO: claims 65535 images, lists 1 | No |
| `short.bmp` | Damaged BMP: truncated to 30 bytes | No |
| `truncated.jpg` | Damaged JPEG: `full.jpg` truncated to 120 bytes | Strip fails |

`manifest.txt` lists all 23 fixture filenames in capture order.

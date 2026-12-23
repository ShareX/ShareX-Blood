# Metadata contract 1

`metadata` reads, groups, searches, copies and strips the metadata of images and videos, using the
same container readers, strippers, formatting and copied-text layout as ShareX Canary. It needs no
running ShareX.

| Started with | What it does |
|---|---|
| No arguments, or `FILE` | Opens its window (and reads `FILE` immediately if given) |
| `--print FILE [--search TEXT]` | Writes the copied metadata text of `FILE` on stdout, filtered by `TEXT` if given |
| `--strip FILE` | Strips metadata from `FILE` in place, opens no window |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `metadata 0.1.0 contract 1` |

Diagnostics go to stderr.

## Command line

| Argument | Meaning |
|---|---|
| `FILE` | Image or video path (raw OS bytes preserved via `std.os.args_bytes()` and `std.path.OsPath`) |
| `--print` | Print metadata text on stdout, open no window |
| `--search TEXT` | With `--print`, keep only rows whose group, tag or value contains `TEXT` (trimmed, case-insensitive) |
| `--strip` | Remove non-essential metadata from `FILE`, open no window |
| `--job` | Read one JSON request on stdin and write one JSON response on stdout; takes no other arguments |

`--print` and `--strip` require `FILE` and cannot be combined. `--search` requires `--print`.

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | The file could not be found, is not a regular file (folder, named pipe, device), could not be read/stripped, stdout could not be written, or the window could not open |
| 2 | Invalid command-line arguments or invalid `--job` request |

## Job request

```json
{ "Contract": 1, "Action": "Read", "Path": "/home/me/photo.jpg", "Search": "gps" }
```

- `Contract` is required and must be `1`. An unknown field is an error (`deny_unknown_fields`).
- `Action` is optional: `"Read"` (default) or `"Strip"`.
- `Path` is required (UTF-8; non-UTF-8 paths must use the command line).
- `Search` is optional and only valid when `Action` is `"Read"`.
- The request is at most 1 MiB.

## Job response

Read success:

```json
{
  "Contract": 1,
  "Ok": true,
  "CanStrip": true,
  "Count": 85,
  "Items": [ { "Group": "File", "Tag": "File Name", "Value": "photo.jpg" } ],
  "Text": "# File\n    File Name: photo.jpg"
}
```

Strip success:

```json
{ "Contract": 1, "Ok": true }
```

Error (exit code 1 or 2):

```json
{
  "Contract": 1,
  "Ok": false,
  "Error": { "Code": "read-failed", "Message": "The selected file could not be found." }
}
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `read-failed` | Reading failed (missing file, non-regular file, or I/O error) |
| 1 | `strip-failed` | Stripping failed (unsupported format, locked file, damaged structure, non-regular file, or I/O error) |
| 2 | `bad-request`, `unsupported-contract` | Malformed JSON, missing/unknown/mistyped field, wrong `Action`, `Search` with `Strip`, or `Contract` other than `1` |

JSON is UTF-8 without a byte order mark.

## Safe writes, streaming and untrusted input

- **Regular files only:** `open_regular` stats the path (following symlinks), requires a regular file, opens with `ReadNonBlock` so a named pipe cannot hang `open`, and re-stats the open descriptor. Folders, named pipes and devices fail cleanly with `This is not a regular file. Folders, pipes and devices cannot be opened.`
- **Streaming:** `core.Source` reads through a 64 KiB sliding window and seeks past pixel/media payloads (`mdat`, `IDAT`, `ANMF`, JPEG scan, GIF sub-blocks, Matroska clusters). Large videos and images are not loaded whole. Verified on 32 MiB MP4/MKV/AVI and 16 MiB PNG/JPEG (peak RSS 15.70 to 15.83 MiB, 2 to 7 ms).
- **Rewrite formats (JPEG, PNG, GIF):** First pass validates the structure and checks whether anything would be removed (leaving clean files untouched). If changes are needed, kept spans are streamed to `.name.<32 hex>.tmp` created with `CreateNew`, synced to disk, renamed over the original, and permissions restored with `set_file_mode`. On any error before the rename the temp file is deleted and the original is untouched. If only restoring the permissions fails, the file is already stripped and a failure is reported, as in Canary.
- **In-place formats (WebP, AVI, ISO video, Matroska, ASF):** Opens read-write with a non-blocking exclusive `flock` (fails with `The file is being used by another process.` if another process holds a lock). Runs a full read-only validation pass before overwriting metadata ranges with same-size padding (`JUNK`, `free`, EBML `Void`, ASF padding) and syncing.
- **Bounds and depth:** Lengths, offsets, integer additions and loop counts are checked before allocating or indexing. Nesting is capped at 64 for AVI lists, ISO boxes and Matroska tag recursion, and 1024 for XMP XML elements. TIFF and EXIF reading stops at 4,096 directories, 65,536 entries, 8 MiB of numbers and text, and 32 MiB of embedded XMP and colour profiles per file; XMP at 1,024 attributes per element and 256 namespace scopes. Canary has no such limits, so output differs beyond them. PNG compressed text inflation is capped at 32 MiB and collector output at 2,048 distinct entries (4,096 UTF-16-equivalent units per value).

## Reuse check against ShareX/blood

Before relying on custom readers in `binaries/metadata/core/`, we checked `pkg/image` and `pkg/xml` in the pinned Blood fork:

- `pkg/image` decodes/encodes raster pixels (`decode`, `png_encode`, `bmp_encode`) rather than streaming container metadata tags or rewriting JPEG/PNG/GIF segments without decoding pixels.
- `pkg/xml` is a general scanner without Canary's exact XMP rules (first `<` to last `>`, attributes before leaves, 256-value cap, strict reject-all on DTD/unknown entity/prefix/duplicate attribute).

Parity with Canary decided keeping dedicated pure-Blood readers and strippers in `binaries/metadata/core/`.

## Canary parity

Reference: ShareX Canary commit `574059761` (`crates/sharex-tools/src/metadata/*.rs`, `crates/sharex-nsh-app/src/tool_metadata_viewer.rs`). Second reference: ShareX-GPUI commit `d1a69977d` (`crates/sharex-app/src/metadata_window.rs`). Fixtures in `fixtures/metadata/` were captured directly from Canary `574059761` with `TZ=UTC`.

| Feature | Status | Notes |
|---|---|---|
| Format detection (11 formats + Unknown, incl. `.mov` fallback) | Done | Verified on all 23 fixtures in `fixtures/metadata/` |
| Reading JPEG, PNG, GIF, BMP, TIFF, WebP (lossless & lossy), ICO, CUR | Done | Exact match to Canary `574059761` on all fixtures |
| Reading ISO BMFF (MP4, MOV, HEIF/HEIC), Matroska/WebM, AVI, ASF/WMV | Done | Exact match to Canary `574059761` on all fixtures |
| EXIF, GPS (+ Map URL), ICC Profile, XMP, IPTC, JFIF, Adobe groups | Done | All 25 group names match Canary exactly; `full.jpg` and `full.png` match byte-for-byte |
| Number, duration, file-size and date formatting | Done | `.NET` invariant double, custom rounding, `m:ss.fff` / `h:mm:ss.fff`, binary sizes, `YYYY-MM-DD HH:MM:SS.mmm Z/+hh:mm` |
| Grouping (order of first appearance, first spelling) | Partial | Uses `std.text.upper` instead of Canary's simple case mapping (`ordinal_upper`), which only differs on characters whose uppercase expands (such as `ß`) |
| Search filter (trimmed, case-insensitive over group/tag/value) | Done | Verified in unit tests, `--print --search`, and `--job` (not interactively clicked in headless Sway) |
| Copied text format (`# Group`, 4-space indented `Tag: Value`) | Done | Matches Canary `574059761` on all 23 fixtures |
| Stripping JPEG, PNG, GIF, WebP, AVI, MP4, MOV, WebM/MKV, WMV/ASF | Done | All 10 stripped fixture outputs match Canary `574059761` byte-for-byte; second strip is idempotent |
| HEIF/HEIC, AVIF, BMP, TIFF, ICO/CUR, Unknown refused for stripping | Done | `CanStrip: false` and explicit error on `--strip` / `--job` |
| Safe writes (temp+sync+rename+chmod; `flock` + validate-first padding) | Done | Verified damaged files untouched with no `.tmp` left, and `flock` refusal verified on WebP |
| Large-file streaming without loading whole file | Done | Verified on 32 MiB MP4/MKV/AVI and 16 MiB PNG/JPEG (peak RSS <= 15.83 MiB) |
| Hostile-input limits (lengths, offsets, depth, loops, FIFO, folder) | Done | Verified on damaged fixtures, 200-deep MP4/AVI, FIFO and directory |
| Standalone Blood Sheet window (960x680, usable at 740x540, Dark/Light) | Done | Verified off-screen on headless Sway; title strip matches Folder Indexer |
| Open by typed path, Enter, Browse button, `Ctrl+O`, file drop | Partial | Typed path, Enter, `Ctrl+O` and file browser verified off-screen; drag-and-drop (`ui.dropped_paths`) covered by state tests only (not live compositor drag) |
| Copy all (`Ctrl+Shift+C`) and Strip confirmation dialog with inline error | Done | State/unit tests cover confirm, Cancel, failure kept inside dialog; live clipboard write not tested on headless Sway |
| File browser dialog scrolling past 10 rows (wheel + keys) | Done | 11 visible rows; `Enter`, `PageDown` and `Down` verified live on headless Sway (16 files, `file-03.txt` to `file-13.txt`). Wheel scrolling covered in unit tests only |
| Clickable `http://`/`https://` links (GPUI feature) | Missing | Plain text shown (matches Canary's `tool_metadata_viewer.rs`) |
| Per-row selectable value text (GPUI feature) | Missing | Values wrap cleanly so full text is readable; `Copy all` copies all rows |
| Native OS file dialog on Linux | Missing | Uses the in-window scrollable file browser (`Blood` has no native Linux dialog) |
| Persisted Dark/Light theme preference | Missing | No settings file; starts in Dark |
| `ActionCompleted` sound after strip (GPUI feature) | Missing | Not implemented |
| Windows/macOS builds and runtime behaviour | Missing | Not built or tested on Windows or macOS; Linux only |
| `StripDone` `@derive(Copy)` lint advice | Partial | Omitted because stacking `@derive(std.Json)` and `@derive(Copy)` hits a Blood compiler limitation (`rejected not_built_yet: trait_call`); `blood lint` exits 0 with 1 advice |

## Intentional differences

- **Named pipes and folders refused with a dedicated message:** Canary returns `FileNotFound` for non-files. Here `open_regular` refuses any non-regular file with `This is not a regular file. Folders, pipes and devices cannot be opened.`
- **Blood Sheet window:** Obsidian Dark and Parchment Light themes with Folder Indexer's title strip (3 pt crimson bar, drop mark, `Metadata` / `ShareX Blood`, `Dark` / `Light` tabs), `960 x 680` default and `740 x 540` minimum, uppercase primary stamp buttons (`OPEN`, `STRIP METADATA`).
- **Visible reasons for disabled controls:** A hint line below the tool row explains why `Copy all` or `Strip metadata...` cannot be pressed.
- **Clear old results on path change:** Editing the path field or starting a load immediately clears the previous file's rows, errors and open confirmation.
- **Inline strip errors:** If stripping fails, the confirmation dialog stays open and shows the error inside the dialog.
- **Full wrapped values:** Both tags and values wrap cleanly in the list without truncating with `...`. The path header shows up to 3 wrapped lines (the full path stays in the field), and the file browser shows up to 4 wrapped lines of the selected name.
- **English only.**
- **CLI and `--job` mode:** Added for standalone scripting and ShareX multi-process orchestration.
- **In-window file browser:** Replaces the native file dialog on Linux.
- **Keyboard shortcuts:** `Ctrl+O` (browse), `Ctrl+Shift+C` (copy all), `Ctrl+Shift+T` (Dark/Light), `Up`/`Down`/`PageUp`/`PageDown`/`Ctrl+Home`/`Ctrl+End` (scroll), `Esc` (close dialog). Blood maps Linux Ctrl to `cmd: true`.
- **File drops:** Handled through `ui.dropped_paths`; picks the first regular file (or falls back to the first path to show why it cannot be opened). Ignored while busy or under an open dialog.
- **Strict nesting depth cap in Matroska tags and AVI/ISO strippers:** Canary walks nested Matroska tags without a depth limit; here recursion stops at 64.

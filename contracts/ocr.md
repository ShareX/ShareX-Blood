# OCR contract 1

`ocr` reads the text in a picture or in a region of the screen, on this computer. Nothing leaves the computer unless the
user opens a web service with the text.

| Started with | What it does |
|---|---|
| No arguments, or `FILE` | Opens the window, and reads `FILE` |
| `--region` | Opens the window and starts by picking a region of the screen |
| `read FILE [--single-line] [--no-paragraphs] [--json] [--save]` | Prints the text |
| `--job` | One JSON request on stdin, one JSON answer on stdout |
| `--version` | Prints `ocr 0.1.0 contract 1` |

`--personal-folder DIR` chooses the settings folder of the window. Otherwise it is the path in
`Documents/ShareX/PersonalPath.cfg`, or `Documents/ShareX`.

## Files beside the program and downloaded models

- ONNX Runtime 1.24.4 (1.23.2 on Intel Macs), included in the release packages: `libonnxruntime.so`, `libonnxruntime.dylib` or `onnxruntime.dll`. `SHAREX_ONNX_LIB` names another one.
- **No OCR models are bundled in release packages.** All models download only when the user clicks **Download and retry** in the window:
  - Basic PP-OCRv6 small models (required before OCR can run): `PP-OCRv6_small_det` (`PaddlePaddle/PP-OCRv6_small_det_onnx`) and `PP-OCRv6_small_rec` (`PaddlePaddle/PP-OCRv6_small_rec_onnx`), about 31 MB together, matching the exact files shipped by `ShareX-GPUI` (`origin/rust`).
  - Optional script recognition models: `cyrillic_PP-OCRv5_mobile_rec` (about 8 MB, 11 common Cyrillic languages plus 22 under **More**) and `korean_PP-OCRv5_mobile_rec` (about 13.5 MB).
  - Every model is pinned to a Hugging Face commit revision, verified by exact byte size and SHA-256 checksum, downloaded in 256 KiB ranged HTTPS chunks into a staging folder under a per-model lock file, and renamed into place. Existing user files, subdirectories, and symlinks are never removed.
- Downloaded models live in `<personal-folder>/Models` (overridden by `--personal-folder DIR`), which stays writable per user and survives updates. Existing models beside the binary, user-installed `medium`/`small`/`tiny` models, and `SHAREX_OCR_MODELS` keep working as higher-priority overrides.
- `ocr --job` and `ocr read` load already-installed base and script models from both folders and never start a download. Without the base models, they exit 1 with `models-missing` and a message explaining how to download them in the OCR window or set `SHAREX_OCR_MODELS`.
- PaddleOCR license notice: `binaries/ocr/PaddleOCR-LICENSE.txt` (Apache-2.0).

While the window reads, a blood scan runs over the picture; when the text arrives a last pass of about
0.3 s uncovers its boxes. The text, the copy buttons and saving never wait for it, and nothing is drawn
again once it has ended. With `SHAREX_REDUCED_MOTION=1` (or, on Linux, GNOME animations switched off)
the scan is a still picture; `SHAREX_REDUCED_MOTION=0` keeps the motion.

## Canary features

Reference: `ShareX/ShareX-Canary` commit `09326ec4872f3ad53250a39ade933405d2e6ea6a`, `crates/sharex-ocr` and
`crates/sharex-nsh-app/src/tool_ocr.rs`.

| Canary feature | State |
|---|---|
| Text detection and recognition with PP-OCRv6 small, turned text included | Done, same text |
| Single line; Separate paragraphs; the result changes at once | Done |
| Select region | Done: a frozen picture on each display, drag, Esc cancels |
| Select image; drop a picture | Done |
| Picture with a box around each text; click a text to copy it | Done: the texts are buttons under the picture (the first 24) |
| Edit the result, Copy all | Done |
| Copy recognized text automatically | Done |
| Web services: choose, open, add, remove, reset, close after opening | Done |
| Text saved as `.txt` beside the picture, UTF-8 with byte order mark | Done: Save as text, `--save`, `SaveText` |
| Model discovery (`medium`/`small`/`tiny`) and `SHAREX_OCR_MODELS` override | Done |
| On-demand base PP-OCRv6 small (~31 MB), Cyrillic (~8 MB) and Korean (~13.5 MB) models (**Download and retry**, **Retry scan in**, progress, cancel, failed retry, confirm before replacing edited text) | Done (download-only, no models bundled. Pinned PaddlePaddle Hugging Face commit revisions, exact size + SHA-256, staging + rename, inter-process lock, safe user-file handling, per-user `<personal-folder>/Models`. CLI and `--job` never download.) |
| OCR as a task after a capture | Part of `sharex`, which calls `ocr --job`. Not wired yet |
| Position and panel width kept in the settings | Not kept |

Platform status: Linux x86-64 verified against live ONNX Runtime and PP-OCRv6 small models; Windows (`LoadLibraryExW`) and macOS (`dlopen`) loaders are implemented in `pkg/onnx` and `program_folder()` uses `std.sys.Process.self_path()`, not yet live-tested on Windows/macOS.

## `--job`

```json
{ "Contract": 1, "Action": "Read", "File": "/tmp/a.png", "SingleLine": false, "SeparateParagraphs": true, "SaveText": false }
```

`SingleLine`, `SeparateParagraphs` and `SaveText` may be left out (`false`, `true`, `false`). Answer:

```json
{ "Contract": 1, "Ok": true, "Action": "Read", "Text": "Hello", "Regions": [ { "Text": "Hello", "Score": 0.998, "Points": [ { "X": 25.3, "Y": 22.2 } ] } ], "SavedAs": "/tmp/a.txt" }
```

`Points` are the four corners in pixels of the picture, clockwise from the start of the text. `SavedAs` is only there
after `SaveText`. A picture without text is `Ok` with an empty `Text`. A failure is
`{ "Contract": 1, "Ok": false, "Error": { "Code": "...", "Message": "..." } }`.

| Exit code | Error codes |
|---|---|
| 0 | |
| 1 | `bad-file`, `models-missing`, `engine-failed`, `io-error` |
| 2 | `bad-request`, `unsupported-contract`, `unsupported-action` |

## Settings

`OCR.json` in the personal folder, with Canary's names: `SingleLine`, `SeparateParagraphs`, `Silent`, `AutoCopy`,
`ServiceLinks` (`Name`, `Url`), `CloseWindowAfterOpeningServiceLink`, `SelectedServiceLink`, `Dark`, and
`OcrRetryLanguage` (last language chosen in **Retry scan in**). A file that can't be read is reported and left alone.
One window for each personal folder (`OCR.window.lock`).

## Notes on differences from ShareX Rust

- ShareX Blood does not bundle any OCR models in packages; the PP-OCRv6 small base models download on click from the official PaddlePaddle Hugging Face repositories (exact byte-for-byte match with `ShareX-GPUI`), alongside Cyrillic and Korean.
- Uses Blood's pure `http.Client` ranged HTTPS downloader (same pattern as `pkg/ffmpeg_setup`, with relative redirect
  resolution restricted to `https://`). App proxy settings from `OCR.json` are not yet wired.
- In-window language picker and replace confirmation use Blood Sheet modal overlays instead of native dropdown/message-box controls.

## Service addresses

`{0}` is the text, percent coded; `{{` and `}}` are braces. An address with any other `{...}` is refused. Only `http`
and `https` addresses are opened.

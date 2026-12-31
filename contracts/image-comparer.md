# Image comparer contract 1

`image-comparer` compares two images pixel by pixel, displays their similarity and pixel counts, and offers a split slider, side by side view, and difference preview in a standalone Blood Sheet window or via CLI/`--job`. It loads and saves pictures through `pkg/imaging` (`contracts/imaging.md`). It needs no running ShareX.

Reference: ShareX Canary (`09326ec4872f3ad53250a39ade933405d2e6ea6a`, `crates/sharex-tools/src/image_comparer.rs`, `crates/sharex-nsh-app/src/tool_image_compose.rs`) and ShareX-GPUI (`crates/sharex-app/src/image_comparer_window.rs`, `comparison_slider.rs`).

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens the Blood Sheet window with two empty image slots |
| `PATH1 PATH2` | Opens the window and loads both images on a background worker |
| `--file1 PATH`, `--file2 PATH` | Opens the window and preloads one or both slots |
| `--mode slider\|side-by-side\|diff` | Sets the starting view mode in the window |
| `--compare PATH1 PATH2` | Runs comparison headless and prints similarity, pixel counts, and dimensions |
| `--diff-out PATH` | Used with `--compare`: saves the difference preview image atomically (format from extension) |
| `--max-preview N` | Caps the difference preview's longest side (`1..=8192`, default `2048`) |
| `--json` | Used with `--compare`: prints JSON output on stdout |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `image-comparer 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

Exit codes: `0` done, `1` load/IO/window failure, `2` bad arguments or bad job request. Diagnostics go to stderr.

## Comparison semantics (parity with Canary)

- Images are compared as straight RGBA8 converted to premultiplied RGBA8 using Canary's formula (`((c * a + 128) + ((c * a + 128) >> 8)) >> 8`). Fully transparent pixels (`alpha == 0`) match regardless of RGB.
- Both images align at top-left `(0, 0)` on a canvas of `max(w1, w2) x max(h1, h2)`.
- Pixels outside either image never match and are white (`[255, 255, 255, 255]`) in the difference preview.
- Matching pixels are black (`[0, 0, 0, 255]`) in the difference preview; differing pixels are white.
- Preview size scales down proportionally (`round_ties_even`, minimum `1`) when the longest side exceeds `max_preview` (default `2048`).
- `Similarity` is `matching_pixels * 100.0 / total_pixels` (or `100.0` when `total_pixels == 0`).
- `Identical` is `abs(similarity - 100.0) < 0.0001`.
- An empty (`0 x 0`) image pair yields a `1 x 1` black diff with `1 / 1` matching.

## Feature parity against ShareX Canary and ShareX-GPUI

| Feature | Reference | Status in `image-comparer` 0.1.0 |
|---|---|---|
| Choose Image 1 and Image 2 via file dialog | Canary, GPUI | Wired (`ui.desktop.open_files`; dialog not clicked on real portal) |
| Typed path input and `Load` button per slot | New | Done |
| Drag and drop image file(s) onto window | New | Wired (`EV_FILE_DROP`; not tested via desktop drop) |
| Premultiplied RGBA8 pixel comparison | Canary | Done (8/8 unit tests + fixture `a.png`/`b.png` verified) |
| Difference preview (`max_preview = 2048`) | Canary | Done (seen in Diff View) |
| Similarity percentage (`0.##%`) and green identical color | Canary, GPUI | Done (`84.38%` seen in window; identical color tested in code) |
| Matching / differing / total pixel counts and sizes | New | Done (seen in footer) |
| Split slider view with 12 px checkerboard and draggable handle | Canary, GPUI | Done (top-left proportional alignment for mismatched sizes) |
| Side by side view | Requested addition | Done (seen in window) |
| Diff View mode | Canary, GPUI | Done (seen in window) |
| Swap Image 1 and Image 2 | New | Done (re-queues in-flight loads instead of stalling on `Loading...`) |
| Save difference preview image | New | Wired (`ui.desktop.save_file`; headless `--diff-out` verified) |
| Background worker thread (`fork`) for load and compare | GPUI | Done (UI stays alive while loading) |
| Version/generation check to drop stale loads | GPUI | Done |
| Non-blocking error display per slot | GPUI | Done |
| Headless CLI `--compare` and `--job` contract 1 | ShareX Blood | Done (verified with `fixtures/image-comparer`) |
| Blood Sheet Dark (Obsidian) and Light (Parchment) themes | ShareX Blood | Done (both seen in window) |

## Intentional differences from Canary

- **Side by side mode:** Added alongside Slider and Diff View.
- **Typed path, drag/drop, Swap, Save diff, pixel counts:** Added as visible controls without removing any Canary behavior.
- **Keyboard slider nudge:** `Left`/`Right` arrow keys move the split slider by 2% (`Shift` for 10%) when in Slider mode; `1`/`2`/`3` switch modes. A path field that has the keyboard, by click or `Tab`, keeps all of these keys.
- **Window minimum size:** `740 x 540` (default `1100 x 720`); image cards stack vertically when narrow so no controls clip.
- **Light mode identical color:** Uses Blood Sheet `sage` (`#356e43`, 5.49:1 contrast) in light mode and `#10b981` in dark mode.

## Job request and response

Request (`stdin`, JSON, max 64 KiB):

```json
{ "Contract": 1, "Action": "Compare", "File1": "/abs/a.png", "File2": "/abs/b.png", "DiffOutput": "/abs/diff.png", "MaxPreview": 2048 }
```

Actions:
- `Compare` (`File1`, `File2`, optional `DiffOutput`, `MaxPreview`)
- `Open` (optional `File1`, `File2`, `Mode`)

Response (`stdout`, JSON):

```json
{
  "Contract": 1,
  "Ok": true,
  "Action": "Compare",
  "File1": "/abs/a.png",
  "File2": "/abs/b.png",
  "Width1": 64,
  "Height1": 48,
  "Width2": 64,
  "Height2": 48,
  "DiffWidth": 64,
  "DiffHeight": 48,
  "MatchingPixels": 3000,
  "DifferingPixels": 72,
  "TotalPixels": 3072,
  "Similarity": 97.65625,
  "Identical": false
}
```

Error response:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

Error codes:
- Exit `1`: `load-failed`, `save-failed`, `open-failed`, `io-error`
- Exit `2`: `bad-request`, `unsupported-contract`

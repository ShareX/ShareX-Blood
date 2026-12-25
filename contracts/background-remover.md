# Background Remover contract 1

`background-remover` cuts the subject out of a picture with a model the user has downloaded, on this computer. The result
is the picture with a transparent background.

| Started with | What it does |
|---|---|
| No arguments, or `FILE` | Opens the window, with `FILE` in it |
| `remove FILE [--model FILE] [--device Auto\|GPU\|CPU] [--out FILE]` | Saves the result and prints its path |
| `models` | Lists the models in the models folder |
| `--job` | One JSON request on stdin, one JSON answer on stdout |
| `--version` | Prints `background-remover 0.1.0 contract 1` |

`--personal-folder DIR` chooses the settings folder. Otherwise it is the path in `Documents/ShareX/PersonalPath.cfg`, or
`Documents/ShareX`. Without `--out` the result is `NAME_nobg.png` beside the picture. A name that ends in `.webp` gives
lossless WebP.

## Files it needs

- ONNX Runtime 1.24.4 (1.23.2 on Intel Macs) beside the program, included in the release packages: `libonnxruntime.so`, `libonnxruntime.dylib` or `onnxruntime.dll`.
  `SHAREX_ONNX_LIB` names another one.
- At least one `.onnx` model in `Models/BackgroundRemover` in the personal folder. The program downloads nothing: the
  window opens the guide page and the models folder.

## Canary features

Reference: `ShareX/ShareX-Canary` commit `09326ec4872f3ad53250a39ade933405d2e6ea6a`, `crates/sharex-background-remover`
and `crates/sharex-nsh-app/src/tool_background_remover.rs`.

| Canary feature | State |
|---|---|
| Models with either layout (channels first or last), any input size, plain or sigmoid output | Done, same pixels |
| List of models with their sizes, Refresh, Open models folder, Open guide page | Done |
| Device: Automatic, GPU, CPU | Done, but see Differences |
| Choose a picture, drop a picture | Done |
| Before and after with a divider to drag | Done, and buttons for Before, Half and After |
| Save beside the picture, Save as PNG or WebP | Done |
| Remove background as a task after a capture | Part of `sharex`, which calls `background-remover --job`. Not wired yet |

## Differences

- There is no graphics card path. Canary uses DirectML on Windows only. Here Automatic always runs on the processor and
  says so, and GPU answers `no-gpu` on every system.
- JPEG pictures are read by this project's own decoder, so their pixels can differ slightly from Canary's (see
  `contracts/imaging.md`). PNG pictures give the same result byte for byte.
- Platform status: Linux x86-64 verified against live ONNX Runtime and Canary fixtures; Windows (`LoadLibraryExW`) and
  macOS (`dlopen`) loaders are implemented in `pkg/onnx` and `library_path()` uses `std.sys.Process.self_path()`, not
  yet live-tested on Windows/macOS.

## `--job`

```json
{ "Contract": 1, "Action": "Remove", "File": "/tmp/a.png", "Model": "u2net.onnx", "Device": "Auto", "SaveAs": "/tmp/b.png", "PersonalFolder": "/tmp/p" }
```

Only `Contract`, `Action` and `File` are needed. Answer:

```json
{ "Contract": 1, "Ok": true, "Action": "Remove", "SavedAs": "/tmp/b.png", "Model": "u2net.onnx", "Device": "CPU (GPU unavailable)" }
```

A failure is `{ "Contract": 1, "Ok": false, "Error": { "Code": "...", "Message": "..." } }`.

| Exit code | Error codes |
|---|---|
| 0 | |
| 1 | `bad-file`, `model-missing`, `no-gpu`, `library-missing`, `engine-failed`, `io-error` |
| 2 | `bad-request`, `unsupported-contract`, `unsupported-action` |

## Settings

`BackgroundRemover.json` in the personal folder: `Device`, `Model`, `Dark`. One window for each personal folder
(`BackgroundRemover.window.lock`).

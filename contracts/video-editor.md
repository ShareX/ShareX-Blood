# Video editor contract 1

`video-editor` is ShareX's **Video editor**, **Video trimmer** and **Video player**: it cuts videos, sounds and pictures on a timeline, puts texts, shapes, effects and zooms over them, and makes a new video. FFmpeg reads and makes every picture. It needs no running ShareX.

Reference: ShareX Canary commit `09326ec4872f3ad53250a39ade933405d2e6ea6a` (`crates/sharex-video-editor`, `crates/sharex-nsh-app/src/video_editor.rs`).

## Processes

- **The window** draws, plays and edits. Small pictures, loudness and FFmpeg's questions are answered on other threads.
- **An export** is a second `video-editor --job` with FFmpeg below it. Cancel, or closing the window, ends both and leaves no file.
- **FFmpeg** is found, or downloaded when this computer has none, through `contracts/ffmpeg.md`. The window opens at once; a waiting file opens when FFmpeg is ready.

## Started with

| Started with | What it does |
|---|---|
| `[FILE]` | Opens the editor, with a video, sound, picture or `.sxve` project |
| `--trim [FILE]` | Opens the trimmer |
| `--play [FILE]` | Opens the player |
| `info FILE` | Prints kind, size, length and frame rate |
| `export INPUT --out FILE` | Makes a video of a project or a file |
| `trim INPUT --keep FROM-TO … --out FILE` | Keeps only these parts, joined. At most 1000 |
| `frame INPUT --at TIME --out FILE.png` | Saves one picture |
| `--job` | Reads one JSON request on stdin (at most 64 KiB) and writes one JSON answer on stdout |
| `--version`, `-V` | Prints `video-editor 0.1.0 contract 1` |
| `--help`, `-h` | Shows the usage |

Times are seconds (`12.5`) or clocks (`1:02.5`), at most 24 hours.

| Option | Meaning |
|---|---|
| `--format mp4\|hevc\|webm\|gif` | Default: from the file name |
| `--quality small\|balanced\|high` | Default `balanced` |
| `--height PIXELS` | `16..8192`; only makes it smaller |
| `--fps N` | `1..240`; only makes it fewer |
| `--hardware` | Encode on the graphics card when it can |

An existing output file is replaced. Exit codes: `0` done, `1` failed or cancelled, `2` bad arguments or a bad request.

## Project files

`.sxve`, version 1, is ShareX's own format, byte for byte (`fixtures/video-editor/canary-all.sxve`). Files in the project's folder are named relative to it. A path that leads out of the folder, or a newer version, is refused. Numbers outside what the window can set (an opacity above 1, a speed above 16) are refused too; Canary takes them.

## Feature parity

| Feature | Reference | Status |
|---|---|---|
| Tracks: add, remove, hide, mute, lock; the main track stays packed | Canary | Done |
| Clips: add, move, split, trim, delete with or without a gap, copy, speed 0.1 to 16; undo and redo | Canary | Done |
| Snapping, timeline zoom, small pictures and sound bars on clips | Canary | Done |
| Place, size, turn, crop, flip, opacity; rounded corners, border, shadow | Canary | Done |
| Colour correction and vignette | Canary | Done, by FFmpeg filters. Colours can differ slightly from Canary's shader |
| Transitions fade, slide, push, wipe, grow | Canary | Done. A wipe does not cut the click rings and the drawn pointer |
| Text with every font of the computer, bold, italic, outline, shadow, background, several lines | Canary | Done; the font list is on Linux only so far |
| Rectangle, ellipse, line, arrow | Canary | Done |
| Blur, pixelate, spotlight | Canary | Done |
| Zoom, also following the pointer; zooms from clicks | Canary | Done |
| Click rings, click sound, drawn pointer | Canary | Done for recordings with a pointer track (`contracts/pointer.md`) |
| Sound: volume, fades, mute, noise removal, even loudness, take the sound off a video | Canary | Done |
| Backdrop: colour, gradient, picture, blur of the video | Canary | Done |
| Export MP4 (H.264, H.265), WebM, GIF, quality, size, frame rate, graphics card | Canary | Done; graphics card not tested |
| Save one picture | Canary | Done |
| Trimmer and player | Canary | Done |
| CLI and `--job` | New | Done |

Pictures are made by FFmpeg, not by Canary's graphics shaders, so an exported video looks the same but is not equal byte for byte.

## Window

At least 900 x 620 points, light and dark. **Keys** (or `F1`) lists the shortcuts; each of them also has a button. Closing with unsaved changes asks first. Settings are in `$XDG_DATA_HOME/sharex-blood/video-editor/state.json`.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused. File paths must be absolute.

| Action | Fields |
|---|---|
| `Open` | `File`, `Mode` (`Editor`, `Trimmer`, `Player`) |
| `Info` | `File` |
| `Export` | `File`, `Output`, `Keep`, `Format`, `Quality`, `Height`, `Fps`, `Hardware`, `Progress` |
| `Frame` | `File`, `Output`, `At` |

An error is `{"Contract":1,"Ok":false,"Error":{"Code":…,"Message":…}}` with one of `bad-request`, `unsupported-contract`, `bad-file`, `export-failed`, `cancelled`, `io-error`, `missing-tool` (FFmpeg is missing and could not be set up).

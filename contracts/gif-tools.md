# GIF tools contract 1

`gif-tools` holds the two GIF tools of ShareX: the **Animated GIF maker** (pictures in, one animated GIF out) and the **Animated GIF trimmer** (cut, crop and resize an existing GIF). Both live in one Blood Sheet window with two tabs, and both work from the command line and through `--job`. It needs no running ShareX. The GIF format itself is `pkg/gif_file` (`contracts/gif.md`), pictures come through `pkg/imaging` (`contracts/imaging.md`).

Reference: ShareX Canary (`crates/sharex-tools/src/animated_gif_maker.rs`, `animated_gif_trimmer.rs`, `crates/sharex-nsh-app/src/tool_video_gif.rs`) and ShareX-GPUI (`animated_gif_maker_window.rs`, `animated_gif_trimmer_window.rs`, `trimmer_timeline.rs`). Canary wins where they differ.

## Started with

| Started with | What it does |
|---|---|
| No arguments, or `--maker` | Opens the window on the maker |
| `--trimmer` | Opens the window on the trimmer |
| `FILE.gif` | Opens that GIF in the trimmer |
| `FILE FILE...`, or one picture that is no GIF | Opens the maker with these pictures |
| `make --out FILE [options] FILE FILE...` | Writes an animated GIF, no window |
| `trim FILE --out FILE [options]` | Writes a trimmed GIF, no window |
| `info FILE` | Prints size, frames, length and repeat count |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `gif-tools 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

`make` options: `--delay MS` (10 to 655350, default 100), `--repeat N` (0 to 65535, default 0 = for ever), `--once` (no repeating).

`trim` options: `--start T`, `--end T` (`H:M:S.mmm` or seconds, snapped to the nearest frame), `--crop X,Y,W,H`, `--size WxH`, `--width N` or `--height N` (one side, the other follows), `--reencode`. A crop or a new size always encodes again.

Exit codes: `0` done, `1` failed or cancelled, `2` bad arguments or bad job request. Diagnostics go to stderr. A finished command prints the path of the written file.

## Rules

**Maker.** At least two pictures. The first one sets the size; the others are scaled to fit into it and centred on a transparent ground. A repeat block is written only when the animation repeats. The whole file is written or nothing.

**Trimmer.** Times snap to frame boundaries, the end boundary included for the end of the selection; at least one frame stays selected. Without crop or resize the frames are copied as they are, bit for bit (**Lossless**). Some cuts cannot be copied because the first picture needs earlier frames; the tool finds out by drawing the frames and asks for **Re-encode**. Delays and the repeat count are kept in both ways. The source file is never overwritten, also not through a link or another spelling of its path. A cancelled export leaves nothing behind, and an existing output file as it was.

## Feature parity

| Feature | Reference | Status in `gif-tools` 0.1.0 |
|---|---|---|
| Add pictures (dialog, several at once) and drop | Canary, GPUI | Done |
| Remove a picture | Canary, GPUI | Done |
| Move a picture up or down | GPUI | Done |
| Frame delay, loop, repeat count | Canary, GPUI | Done |
| Live animated preview | Canary, GPUI | Done, at the chosen delay |
| Create GIF with Save as, default `Animation.gif` | Canary, GPUI | Done |
| Open or drop a GIF | Canary, GPUI | Done |
| Play, pause, frame steps, first and last | Canary, GPUI | Done |
| Timeline with thumbnails, two handles and playhead | GPUI | Done |
| Start and end as typed times, set at the playhead, reset | Canary, GPUI | Done |
| Crop by dragging on the preview, reset crop | Canary, GPUI | Done, plus moving an existing crop |
| Output width and height, kept in proportion | Canary, GPUI | Done |
| Lossless and Re-encode | Canary, GPUI | Done, same choices refused |
| Progress and cancel | Canary, GPUI | Done, for the maker too |
| Show the output folder | Canary, GPUI | Done |
| Command line and `--job` | New | Done |

## Differences from the reference

- Canary writes mostly black frames for opaque pictures with more than 256 colours when the palette is full (see `contracts/gif.md`); this tool does not.
- One picture at a time is held while a GIF is made, so the number of pictures is not limited by memory.
- The maker's own output file is not refused as an input; the save dialog asks before it replaces a file.

## Window

960 x 680 points, at least 740 x 540. Keys in the trimmer: `Space` plays and pauses, `Left` and `Right` step one frame (ten with `Shift`), `Home` and `End` go to the first and last selected frame, `I` and `O` set the start and end here. `Ctrl+O` opens or adds, `Ctrl+S` creates or exports, `Escape` cancels running work.

The theme, frame delay, loop switch and repeat count are kept in `$XDG_DATA_HOME/sharex-blood/gif-tools/state.json` (else `~/.local/share/...`). A file that cannot be read is reported and left alone.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused. File paths must be full paths (on Windows with a drive, as `C:\...`, or a share).

| Action | Fields |
|---|---|
| `Make` | `Files` (2 or more), `Output`, `Delay` (100), `Loop` (true), `Repeat` (0) |
| `Trim` | `File`, `Output`, `Start`, `End` (seconds), `Crop` (`{X, Y, Width, Height}`), `Width`, `Height`, `Reencode` (false) |
| `Info` | `File` |
| `Open` | `Tool` (`Maker` or `Trimmer`), `Files` |

```json
{"Contract":1,"Action":"Trim","File":"/tmp/in.gif","Output":"/tmp/out.gif","Start":0.5,"End":2}
{"Contract":1,"Ok":true,"Action":"Trim","File":"/tmp/out.gif","Width":320,"Height":200,"Frames":15,"Duration":1.5,"Repeat":0}
{"Contract":1,"Ok":false,"Error":{"Code":"needs-reencode","Message":"This cut needs earlier frames and cannot be saved losslessly. Select Re-encode trim mode and save again."}}
```

`Make`, `Trim` and `Info` answer with the same fields; `Repeat` is `null` when the file does not repeat. `Open` answers `{"Contract":1,"Ok":true,"Action":"Open"}` once the window is there.

Error codes: `bad-request`, `unsupported-contract`, `invalid-gif`, `invalid-image`, `too-large`, `same-file`, `needs-reencode`, `io-error`, `open-failed`.

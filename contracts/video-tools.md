# Video tools contract 1

`video-tools` holds ShareX's two batch FFmpeg video utilities in one standalone Blood Sheet window with two tabs: **Video Converter** (all 15 Canary encoders, CRF/quality or target bitrate, exact FFmpeg arguments, live progress and cancel) and **Video Thumbnailer** (even or random frame sampling, individual frames or combined contact sheet with WhiteSmoke background, optional 3 px drop shadow, 1 px black border, video info header and per-frame timestamps). It runs without ShareX and exposes CLI and `--job` JSON modes.

Reference: ShareX Canary (`crates/sharex-tools/src/video_converter.rs`, `video_thumbnailer.rs`, `crates/sharex-nsh-app/src/tool_video_gif.rs`).

File information and thumbnails are made inside the program (`contracts/media.md`), in the window, on the command line and as a job. No FFmpeg is started or downloaded for them. A file that is not read there goes to FFmpeg, with the same output. If a later picture of a film is not read inside the program, the files written so far are removed and FFmpeg does the whole run.

Single WebP and JPG thumbnails made inside the program are larger files than the ones from FFmpeg: the WebP files are lossless, and the JPG files are written at quality 90.

AVI, WMV, FLV and MPEG-2 files are refused by `info` and `thumbnails` (`contracts/media.md`): the message names the type and says that it is not supported, on the command line, in the window and in the job reply, which has the code `unsupported-format`. FFmpeg is not started or downloaded for them. The Video Converter still takes them.

A file that cannot be opened or read (missing, locked by another program, no permission) gives `Could not open this video: REASON` in `info`, in `thumbnails` and in the window, with the job code `io-error`. FFmpeg is not started or downloaded for it.

A file that neither the program nor FFmpeg can read gives `This video cannot be read: WHAT IS WRONG`, in the window as soon as the file is chosen, and in `info` and `thumbnails` (job code `ffmpeg-failed`). A file that FFmpeg reads and that is known to be incomplete is reported as such when it is chosen. No message about a damaged file names FFmpeg.

A thumbnail run that is cancelled never starts the download of FFmpeg, also when the file turns out not to be read inside the program at that moment.

Converting to H.264 (`x264`), H.265 (`x265`), GIF, WebP and APNG is done inside the program (`contracts/media.md`, Converting), in the window, on the command line and as a job, for the files that are converted there. No FFmpeg is started or downloaded for them. A failure of this route (a full disk, for one) has the job code `io-error`.

| Codec | Route |
|---|---|
| `x264`, `x265`, `gif`, `webp`, `apng` | Inside the program; FFmpeg for a file that is not converted there |
| `h264_nvenc`, `hevc_nvenc`, `h264_amf`, `hevc_amf`, `h264_qsv`, `hevc_qsv`, `vp8`, `vp9`, `av1`, `xvid` | FFmpeg |

An output that is the input file is refused for every codec, also under another spelling or through a link.

The name of the output decides what kind of file FFmpeg makes, so its ending is looked at before anything runs: `x264`, `x265` and the graphics card codecs take `.mp4`, `.mkv`, `.mov` or `.m4v` (`x264` and `x265` into `.mkv` go to FFmpeg); `vp8` and `vp9` `.webm` or `.mkv`; `av1` `.mkv`, `.webm` or `.mp4`; `xvid` `.avi` or `.mkv`; `gif` `.gif`; `webp` `.webp`; `apng` `.apng` or `.png`. Another ending is refused with a message that names the ones that work, with the job code `bad-request` and exit code `2`.

FFmpeg writes to `.sharex-SEED.part.EXT` next to the output, which is renamed when it is whole. A cancel or a failure removes it and leaves an older file of the output name as it was. A damaged file that FFmpeg cannot open is reported as unreadable, not in FFmpeg's words.

A missing FFmpeg is downloaded and set up first (`contracts/ffmpeg.md`) when something needs it, not when the window opens; `ffmpeg-missing` means that this failed.

## Started with

| Started with | What it does |
|---|---|
| No arguments, or `--converter` | Opens the window on Video Converter |
| `--thumbnailer` | Opens the window on Video Thumbnailer |
| `FILE` | Opens the window with `FILE` preloaded in Video Converter |
| `convert INPUT --out FILE [options]` | Converts `INPUT`, no window |
| `thumbnails INPUT --out-dir DIR [options]` | Extracts frames and optionally builds a contact sheet, no window |
| `info INPUT` | Prints ShareX's video info summary for `INPUT` |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `video-tools 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

`convert` options:
- `--codec NAME`: `x264` (default), `x265`, `h264_nvenc`, `hevc_nvenc`, `h264_amf`, `hevc_amf`, `h264_qsv`, `hevc_qsv`, `vp8`, `vp9`, `av1`, `xvid`, `gif`, `webp`, `apng`
- `--quality N`: constant quality/CRF clamped to the codec's range (`x264`/`x265`: 0..51, `vp8`: 4..63, `vp9`/`av1`: 0..63, `xvid`: 1..31; default 23)
- `--bitrate KBPS`: switches rate control to target bitrate (kb/s, default 3000)

`thumbnails` options:
- `--count N` (default 9, 1..100), `--columns N` (default 3, 1..20), `--max-width N` (default 512, 0..4096, 0 = original)
- `--padding N` (default 10, 0..200), `--spacing N` (default 10, 0..200), `--ext png|jpg|jpeg|webp` (default `png`), `--suffix TEXT` (default `_Thumbnail`; path separators and `..` refused)
- `--random`, `--keep`, `--no-combine`, `--no-shadow`, `--no-border`, `--no-info`, `--no-timestamp`

Exit codes: `0` done, `1` failed or cancelled, `2` bad arguments or bad job request.

A thumbnail run that fails leaves no pictures behind, unless `keep` was asked for. A picture is written under a temporary name and renamed into place when it is whole, also the ones from FFmpeg, so a failed write (a full disk, for one) leaves no half-written picture and no older file is damaged. A contact sheet run without `keep` writes only the sheet, so a file that has a single picture's name is left alone.

## Differences from Canary

- The length in the video info line and on a contact sheet has two digits for the seconds (`00:00:02`, `00:01:00`). Canary writes `00:00:2` and `00:01:0`.

## Feature parity

| Feature | Reference | Status in `video-tools` 0.1.0 |
|---|---|---|
| All 15 Video Converter codecs & exact FFmpeg args | Canary | Done |
| `-protocol_whitelist file,pipe` & leading-`-` path guard on every local input/output | Canary | Done |
| Constant quality vs bitrate, per-codec quality limits, HEVC `hvc1` tag | Canary | Done |
| Animation-only input skips audio encoder | Canary | Done |
| Output extension rule (`output_file_path`) | Canary | Done |
| Progress bar, Cancel (`q` then kill; cancels thumbnail loops too), output size/bitrate/resolution report | Canary | Done |
| Even and random frame slice calculation (`frame_times`) | Canary | Done |
| Contact sheet (`WhiteSmoke`, columns, padding, spacing, shadow, border, info, timestamps) | Canary | Done |
| Keep individual screenshots or delete after combining | Canary | Done |
| Open/Save dialogs & Show output folder | Canary | Done |
| CLI (`convert`, `thumbnails`, `info`) and `--job` JSON | New | Done |

Note on issue #1 wording: Canary's Video Converter and Video Thumbnailer operate on one selected video file at a time (multi-file queue batching is not in Canary).

## Window

A chosen file is read once, away from the window's thread, so the window stays usable with any file. Until the answer is there the status line says so and Create Thumbnails is off. An answer about an earlier choice is dropped.

960 x 640 points, minimum 740 x 540. Persists theme, codec, rate control, quality, bitrate and thumbnailer options in `$XDG_DATA_HOME/sharex-blood/video-tools/state.json`. Damaged settings are reported and left untouched.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused. File paths must be absolute (POSIX `/...`, Windows `X:\...` or `X:/...`, or UNC `\\...`).

| Action | Fields |
|---|---|
| `BuildArgs` | `Input`, `Output`, `Codec`, `UseBitrate`, `Quality`, `Bitrate` |
| `Info` | `File` |
| `Convert` | `Input`, `Output`, `Codec`, `UseBitrate`, `Quality`, `Bitrate` |
| `Thumbnails` | `File`, `OutputDir`, `Count`, `Columns`, `MaxWidth`, `Padding`, `Spacing`, `Extension`, `Suffix`, `Random`, `Keep`, `Combine`, `Shadow`, `Border`, `AddInfo`, `AddTimestamp` |
| `Open` | `Tool` (`"Converter"` or `"Thumbnailer"`), `File` (optional) |

Error codes: `bad-request`, `unsupported-contract`, `ffmpeg-missing`, `ffmpeg-failed`, `unsupported-format`, `cancelled`, `io-error`, `open-failed`.

# FFmpeg shared library contract 1

`pkg/ffmpeg` provides FFmpeg discovery, safe local-input argument building, report parsing, frame extraction, audio PCM decoding, and cancellable progress-reporting execution for `video-tools`, `screen-recorder`, `video-editor`, and `audio-editor`.

Reference: ShareX Canary (`crates/sharex-tools/src/video_converter.rs`, `video_thumbnailer.rs`, `crates/sharex-media/src/ffmpeg_info.rs`).

## Security invariant

Every local-file FFmpeg invocation prepends `-protocol_whitelist file,pipe` before `-i <path>` so crafted playlists or containers cannot make FFmpeg open remote URLs. Relative paths starting with `-` are prefixed with `./` via `safe_path_arg` so FFmpeg never parses input or output filenames as CLI options.

## Public API (`namespace ffmpeg`)

| Item | Purpose |
|---|---|
| `installed()` | The FFmpeg to use, or `.None`: `$SHAREX_FFMPEG`, the file beside the program, ShareX's own download, standard system paths, then `PATH` |
| `find_ffmpeg()` | `installed()`, or the name `"ffmpeg"` |
| `find_ffplay(ffmpeg)` | The `ffplay` beside that FFmpeg, else ShareX's own download, else the name `"ffplay"` |
| `own_folder()`, `OWN_VERSION` | Where ShareX's own download goes, and its version |
| `SetupChild`, `Readiness`, `SetupNews` | The setup of a missing FFmpeg as another process, for a window that must stay usable |
| `safe_path_arg(path)` | Prefixes relative paths starting with `-` with `./` to prevent FFmpeg flag injection |
| `push_local_input(args, input)` | Appends `-protocol_whitelist file,pipe -i <safe_path_arg(input)>` |
| `parse_clock(s)` | Parses finite `hh:mm:ss[.ff]` into seconds |
| `parse_video_info(path, stderr)` | Parses `Duration:`, bitrate, video stream (`codec`, `WxH`, `fps`) and audio stream from `ffmpeg -i` |
| `parse_output_info(stderr, file_size)` | Parses converted file bitrate (falling back to `size * 8 / 1000 / duration`) and video resolution |
| `VideoInfo.summary(summary, video, audio)` | Formats Canary's video info header line (`format_duration_summary`, `format_timestamp`, `format_fps`). One difference on purpose: the length has two digits for the seconds (`00:01:00`), where Canary writes `00:01:0` |
| `Progress.feed(line)` | Tracks `Duration:` and `time=... bitrate=` to report `0..=100`% encode progress |
| `probe(ffmpeg, path)` | Runs `ffmpeg -protocol_whitelist file,pipe -i <path>` (15 s timeout) |
| `extract_frame(ffmpeg, video, time_s, out, stop)` | Extracts one frame at `time_s` seconds. FFmpeg is ended when `stop` becomes true, and after 30 s |
| `run_with_progress(ffmpeg, args, stop, percent)` | Runs FFmpeg with piped stdin/stderr and null stdout, updates `percent` (`0..=100`), drains stderr to EOF, caps lines at 4 KiB, sends `q` then kills on `stop` |
| `decode_audio_pcm(ffmpeg, path, rate, channels)` | Decodes audio stream to signed 16-bit little-endian PCM samples; fails closed if truncated past `MAX_PCM_BYTES` (64 MB) or timed out |

## A missing FFmpeg is set up by itself

`pkg/ffmpeg_setup` finds out the system and the processor, downloads one fixed FFmpeg build and installs it for this user. There is nothing to choose and no administrator right is needed. A computer that has FFmpeg downloads nothing.

| System | x64 | arm64 | From |
|---|---|---|---|
| Windows (packages already hold FFmpeg) | 92 MB | 66 MB | `BtbN/FFmpeg-Builds`, FFmpeg 9.1, GPL, shared |
| Linux | 55 MB | 47 MB | `BtbN/FFmpeg-Builds`, FFmpeg 9.1, GPL, shared |
| macOS | 69 MB | 58 MB | `ffmpeg.martin-riedl.de`, FFmpeg 9.1, `ffmpeg` and `ffplay` |

- **When:** the four FFmpeg programs before a command that needs FFmpeg and when their window opens; `sharex` when it starts, through `screen-recorder --setup-ffmpeg`. `video-tools` is narrower: `info` and `thumbnails` need FFmpeg only for a file that `pkg/media` does not read, and its window starts the setup on the Video Converter tab or for such a file.
- **Where:** `ffmpeg/9.1/` in `<data>/sharex-blood`, with `LICENSE.txt` when the archive has one, and `SOURCE.txt`, which names the addresses and SHA-256 values. FFmpeg stays a separate program under its own license.
- **Safety:** addresses, sizes and SHA-256 values are fixed in `builds.blood`; other bytes are refused before anything is written. Only the known programs and libraries are taken from an archive, by plain file name, so it cannot write anywhere else. The folder gets its final name only when every file is written, so there is never half an install. A new FFmpeg that does not start is removed again.
- **Two programs at once:** `setup.lock` lets one download; the others wait and use the same copy.
- **Failure:** one sentence that says why. The next use tries again.
- **A new version** needs new addresses, sizes and SHA-256 values in `builds.blood` and a new `OWN_VERSION`. From BtbN take the last build of a month: the others are deleted after two weeks.

`PROGRAM --setup-ffmpeg` writes one line per message on stdout: `percent N`, then `ready PATH` (exit 0) or `failed SENTENCE` (exit 1).

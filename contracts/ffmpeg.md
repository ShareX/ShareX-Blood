# FFmpeg shared library contract 1

`pkg/ffmpeg` provides FFmpeg discovery, safe local-input argument building, report parsing, frame extraction, audio PCM decoding, and cancellable progress-reporting execution for `video-tools`, `screen-recorder`, `video-editor`, and `audio-editor`.

Reference: ShareX Canary (`crates/sharex-tools/src/video_converter.rs`, `video_thumbnailer.rs`, `crates/sharex-media/src/ffmpeg_info.rs`).

## Security invariant

Every local-file FFmpeg invocation prepends `-protocol_whitelist file,pipe` before `-i <path>` so crafted playlists or containers cannot make FFmpeg open remote URLs. Relative paths starting with `-` are prefixed with `./` via `safe_path_arg` so FFmpeg never parses input or output filenames as CLI options.

## Public API (`namespace ffmpeg`)

| Item | Purpose |
|---|---|
| `find_ffmpeg()` | Resolves FFmpeg path (`$SHAREX_FFMPEG`, the file beside the program, standard system paths, or `"ffmpeg"`) |
| `safe_path_arg(path)` | Prefixes relative paths starting with `-` with `./` to prevent FFmpeg flag injection |
| `push_local_input(args, input)` | Appends `-protocol_whitelist file,pipe -i <safe_path_arg(input)>` |
| `parse_clock(s)` | Parses finite `hh:mm:ss[.ff]` into seconds |
| `parse_video_info(path, stderr)` | Parses `Duration:`, bitrate, video stream (`codec`, `WxH`, `fps`) and audio stream from `ffmpeg -i` |
| `parse_output_info(stderr, file_size)` | Parses converted file bitrate (falling back to `size * 8 / 1000 / duration`) and video resolution |
| `VideoInfo.summary(summary, video, audio)` | Formats Canary's exact video info header line (`format_duration_summary`, `format_timestamp`, `format_fps`) |
| `Progress.feed(line)` | Tracks `Duration:` and `time=... bitrate=` to report `0..=100`% encode progress |
| `probe(ffmpeg, path)` | Runs `ffmpeg -protocol_whitelist file,pipe -i <path>` (15 s timeout) |
| `extract_frame(ffmpeg, video, time_s, out)` | Extracts one frame at `time_s` seconds (30 s timeout) |
| `run_with_progress(ffmpeg, args, stop, percent)` | Runs FFmpeg with piped stdin/stderr and null stdout, updates `percent` (`0..=100`), drains stderr to EOF, caps lines at 4 KiB, sends `q` then kills on `stop` |
| `decode_audio_pcm(ffmpeg, path, rate, channels)` | Decodes audio stream to signed 16-bit little-endian PCM samples; fails closed if truncated past `MAX_PCM_BYTES` (64 MB) or timed out |

# Audio editor contract 1

`audio-editor` is ShareX Blood's standalone multi-track waveform audio editor, effects rack, ringtone finder and exporter. It opens audio files or `.sxae` projects in its own Blood Sheet window with no ShareX running, and provides CLI and `--job` JSON modes.

Reference: ShareX Canary (`crates/sharex-audio-editor`, `crates/sharex-nsh-audio-editor`).

## Started with

| Started with | What it does |
|---|---|
| No arguments | Opens an empty Audio Editor window |
| `FILE` | Opens the window and loads `FILE` (audio file or `.sxae` project) |
| `info FILE` | Decodes `FILE` via FFmpeg and prints duration, sample rate, channels, peak dBFS and BS.1770 LUFS loudness |
| `export INPUT --out FILE [options]` | Applies edits and effects to `INPUT` (audio file or `.sxae` project) and writes `FILE` |
| `ringtone INPUT [--limit 30\|40] [--out FILE]` | Finds up to 3 best ringtone cuts (loopable or best phrase) and optionally exports the top cut to `FILE` |
| `--job` | Reads one JSON request on stdin (max 64 KiB) and writes one JSON response on stdout |
| `--version`, `-V` | Prints `audio-editor 0.1.0 contract 1` |
| `--help`, `-h` | Prints usage |

`export` options:
- `--format mp3|m4a|m4r|wav|flac|ogg|opus` (default inferred from `--out` extension, else `mp3`)
- `--quality small|balanced|high` (lossy formats; default `balanced`)
- `--depth 16|24|float` (lossless formats: `wav` allows 16/24/float, `flac` allows 16/24; default `16`)
- `--rate 44100|48000|88200|96000` (clamped to format's supported rates; default project rate)
- `--mono` (mix stereo to mono)
- `--from MS`, `--to MS` (export a time range in milliseconds)
- `--volume DB` (-60..+24 dB), `--fade-in MS`, `--fade-out MS`, `--speed X` (0.25..4.0, keeps the pitch), `--pitch SEMITONES` (-12..12, keeps the length), `--tape` (speed changes the pitch too, like a tape), `--reverse`
- `--effect NAME` (repeatable; adds one of the 15 Canary effects with default or preset settings, e.g. `normalize`, `loudness:podcast`, `compressor:medium`, `equalizer:voice`, `reverb:hall`, `hum_removal:mains50`, `noise_reduction:medium`, `noise_gate:medium`, `filter`, `limiter`, `echo:short`, `chorus`, `distortion:light`, `stereo_width`, `vocal_remover`)

Exit codes: `0` done, `1` failed or cancelled, `2` bad arguments or bad job request.

## Feature parity

| Feature | Reference | Status in `audio-editor` 0.1.0 |
|---|---|---|
| Non-destructive multi-track project (`.sxae` v1 JSON) with undo/redo | Canary | Done |
| Clip editing: split, trim, delete, ripple delete, keep selection, silence, duplicate, fades, speed, pitch, reverse | Canary | Done |
| Track controls: mute, solo, volume (-60..+24 dB), pan (-1..+1), reorder, duplicate, 8 track colours | Canary | Done |
| Timeline markers | Canary | Done |
| Waveform display (peaks, RMS body, clipping red markers, playhead, selection, zoom/fit) | Canary | Done |
| All 15 effects with Canary parameters, ranges and all 30 presets | Canary | Done |
| ITU-R BS.1770 LUFS loudness measurement & peak measurement | Canary | Done |
| Ringtone finder (30 s / 40 s limits, up to 3 candidates, loop check, shorten, M4R save) | Canary | Done |
| All 7 export formats (`mp3`, `m4a`, `m4r`, `wav`, `flac`, `ogg`, `opus`) with exact bitrates & depths | Canary | Done |
| Atomic export and refusal to overwrite an active source file | Canary | Done |
| Audio playback preview (`ffplay` / `pw-play` / `aplay`) & mic recording (`ffmpeg`) | Canary | Done (Linux FFmpeg/PipeWire subprocess; clean error if missing) |
| CLI (`info`, `export`, `ringtone`) and `--job` JSON | New | Done |

## Intentional differences from Canary

- Decoding and lossy/FLAC encoding shell out to `ffmpeg` through `pkg/ffmpeg` with `-protocol_whitelist file,pipe` rather than linking libav in-process; a missing FFmpeg is set up first (`contracts/ffmpeg.md`); WAV 16/24/float writing is native pure Blood.
- Playback and recording use system audio tools (`ffplay`/`pw-play`/`aplay` and `ffmpeg`) on Linux so the binary requires no extra C audio library; `ffplay` is the one beside the FFmpeg in use; headless CLI and `--job` runs never require an audio device.
- Speed and pitch use a built-in overlap-add time stretch and a windowed-sinc resampler instead of Rubber Band. Large changes on dense music can sound rougher than Canary with Rubber Band.
- Noise reduction lowers sound below a measured quiet floor over time. Canary removes noise per frequency band, so steady hiss under speech is reduced less here.
- Clips move, trim and join with buttons at the playhead; they cannot be dragged on the timeline yet.

## Window

1080 x 720 points, minimum 740 x 540. Dark and Light themes persisted in `$XDG_DATA_HOME/sharex-blood/audio-editor/state.json`. Every action is reachable from visible buttons; no right-click-only actions.

## Job

Every request has `Contract: 1` and an `Action`. Unknown fields are refused. File paths must be absolute.

| Action | Fields |
|---|---|
| `Info` | `File` |
| `Export` | `Input`, `Output`, `Format`, `Quality`, `Depth`, `SampleRate`, `Mono`, `FromMs`, `ToMs`, `VolumeDb`, `FadeInMs`, `FadeOutMs`, `Speed`, `Pitch` (-12..12), `Tape`, `Reverse`, `Effects` |
| `Ringtone` | `Input`, `LimitSeconds` (30 or 40), `Output` (optional `.m4r` path) |
| `Open` | `File` (optional) |

Error codes: `bad-request`, `unsupported-contract`, `ffmpeg-missing`, `ffmpeg-failed`, `source-overwrite`, `too-short`, `silent`, `io-error`, `open-failed`.

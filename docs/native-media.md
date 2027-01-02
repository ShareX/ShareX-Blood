# Native video and audio

ShareX Blood reads, converts, edits and records through the FFmpeg program today. We are replacing that, one tool at a time, with Blood packages from [ShareX/ffmpeg-blood](https://github.com/ShareX/ffmpeg-blood), called inside our own programs. At the end no program starts, downloads or ships `ffmpeg` or `ffplay`.

- Starting another media program, such as `smear`, is not a replacement. Neither is linking FFmpeg's C libraries.
- The FFmpeg route stays for everything that has not moved yet. `main` stays releasable after every step.
- No format or feature disappears without the owner's yes. The owner's decisions so far are listed below.
- Only `pkg/media` talks to the fork. The other programs use `pkg/media`.

State: 2 January 2027, fork commit `be064ff0`. Moved: file information and thumbnails in Video tools, and its converter for H.264, H.265, GIF, WebP and APNG, for the files that `contracts/media.md` lists, which also names the types that they refuse. Everything else still uses FFmpeg.

## What each tool needs

**Ready** means that the package exists and its tests pass on Linux x64. It does not mean that it works in our tool.

| Tool | FFmpeg is used for | Package in the fork | State | Gap |
|---|---|---|---|---|
| Video tools | File information | `mp4`, `mkv`, `hls` (TS) | Ready | No AVI, WMV, FLV or MPEG-PS. GIF through our own `imaging` |
| Video tools | Thumbnails | `thumbs`, `h264`, `hevc`, `vp9`, `av1` | Ready for H.264 in MP4 | `thumbs` takes H.264 in MP4 and MOV only. The others need our own seek and decode. `av1` does not read WebM |
| Video tools | H.264 and H.265 | `h264enc`, `hevcenc` | Moved | 8 bit 4:2:0 with even sides (`hevcenc` also 10 bit). H.264 uses the fast encoder; `--final` is not used yet |
| Video tools | VP9 and AV1 | `vp9enc`, `av1enc` | Ready | `av1enc` has no target bitrate, and its largest picture is about 4096 x 2304 |
| Video tools | VP8 | none | **Missing** | No encoder. No decoder either, so old VP8 files cannot be read |
| Video tools | Xvid in AVI | none | **Missing** | No MPEG-4 Part 2 encoder or decoder, no AVI reader or writer |
| Video tools | NVENC, AMF, Quick Sync | none that fits | **Missing** | `nvidia` has NVENC for one Linux job only |
| Video tools | GIF, animated WebP | `gif`, `webp` | Moved | Our own package is now `gif_file` |
| Video tools | APNG | `frames` | Moved | |
| Video tools | AAC, Opus, MP3 sound | `aac`, `opus`, `mp3` | Ready | One or two channels. AAC at 44.1 and 48 kHz only, and HE-AAC is not read |
| Video tools, Audio Editor | Vorbis sound | `vorbis` reads | **Missing** | No Vorbis encoder |
| Audio Editor | Reading any sound | `aac`, `mp3`, `opus`, `vorbis`, `flac`, `ac3`, `dts`, `resample` | Ready | No WMA, ALAC or AIFF. No HE-AAC |
| Audio Editor | Export to MP3, M4A, M4R, FLAC, OGG, Opus | as above | Ready except OGG | OGG needs a Vorbis encoder. Writers take WAV files or raw samples |
| Audio Editor, Video Editor | Playing sound (`ffplay`) | none | **Missing** | Our own sound output for each system |
| Audio Editor | Recording a microphone | `capture.border` (PulseAudio) | Linux only | Windows and macOS are not covered today either |
| Video Editor | Pictures and sound for the preview | decoders above | Ready | Seeking and staying in step with the sound is our work |
| Video Editor | Filters: crop, scale, overlay, blend, colour, blur, perspective, speed | `edit`, `scale`, `titles` cover some | **Partly** | Blend modes, blur, perspective and colour correction are our work, in RGBA |
| Video Editor | Export to MP4, H.265, WebM, GIF | encoders above | Ready | The same limits as above |
| Screen Recorder | Encoding and writing the file | `h264enc`, `aac`, `mp4` | Ready | Must hold 1080p at 60 pictures a second on Windows before the old route goes |
| Screen Recorder | Reading the screen | our own reader on Wayland, `capture` for X11 | Linux | **Windows and macOS are missing**: FFmpeg reads the screen there today |
| Screen Recorder | Reading sound | `capture.border` (PulseAudio) | Linux | **Windows and macOS are missing** |
| Screen Recorder | Cameras and other devices on Windows (DirectShow) | none | **Missing** | |
| Screen Recorder | Own FFmpeg arguments and command line | not possible | **Cannot be replaced** | The setting is an FFmpeg command line |

## Systems

| System | State |
|---|---|
| Linux x64 | 240 tests in `thumbs`, `h264`, `jpeg`, `mkv`, `frames`, `webp`, `vp9`, `mp4`, `hevc` and `av1` pass. A trial program opened a film through the pinned fork |
| Windows x64 | Upstream builds its programs here since 1 January 2027. Our trial program compiled for Windows but was not linked or started. Some library tests do not link with Blood 0.0.25 |
| Linux arm64, Windows arm64 | Not tried |
| macOS arm64, x64 | arm64 is used by upstream. Not tried by us |

Blood itself already needs AVX2 on x64, so the fork adds no new demand on the processor.

## First measurements

One run on Linux, 12 cores, while other work used the computer. The clip is a generated 1920 x 1080 test picture, 90 pictures. These figures show that the encoders are usable, not which one is better: the quality settings of the two sides do not mean the same. SSIM compares the pictures one by one with the original; 1 is equal.

| Format | FFmpeg: time, size, SSIM | Fork: time, size, SSIM |
|---|---|---|
| H.264, kept files | 1.7 s, 2.40 MB, 0.9956 (x264 medium, 23) | 1.4 s, 2.75 MB, 0.9973 (`--final`, 23) |
| H.264, live | 0.35 s, 5.85 MB, 0.9988 (x264 ultrafast, 23) | 0.48 s, 3.71 MB, 0.9887 (28) |
| H.265 | 4.6 s, 1.83 MB, 0.9925 (x265 medium, 28) | 2.7 s, 2.46 MB, 0.9967 (28) |
| VP9 | 8.6 s, 2.71 MB, 0.9965 (32, speed 4) | 3.0 s, 1.42 MB, 0.9901 (32, speed 5) |
| AV1 | 3.2 s, 2.38 MB, 0.9931 (SVT-AV1, 35) | 0.8 s, 1.50 MB, 0.9904 (140) |

Compare decoded pictures as raw frames. FFmpeg's `ssim` filter converts colours when only one file names its colour space, which made our files look worse than they are.

## Using the fork

- Pin the full commit in `package.blood`. `package.lock` records it.
- A fetched package only gets the permissions we name. Its own dependencies need a `Grant` in `workspace.blood`, for example `Grant { via: ["thumbs", "mp4"], caps: [.Env, .Fs, .Scheduler, .Stdio] }`.
- `blood check` and `blood lint` without a name also check the fetched packages, so the fork keeps its programs in packages of their own.
- Most decoders take the whole file as bytes. Read large films in parts, as `thumbs` does.

## Decisions

The owner's answers of 2 January 2027. They are final.

| Subject | Decision |
|---|---|
| VP8 output | Dropped. VP9 stays for WebM. Reading old VP8 files is still built |
| Xvid in AVI output | Dropped. H.264 in MP4 replaces it |
| Own FFmpeg arguments and command line in the Screen Recorder | Dropped |
| AVI, WMV, FLV and MPEG-2 inputs | Refused, with a message that names the file type and says that it is not supported |
| Graphics card encoders | Kept, through the system's own interfaces (Media Foundation, VideoToolbox, VA-API) |

- An option goes only in the step that moves its tool to the new packages. Until then it keeps working through FFmpeg.
- Saved settings that use a dropped option must still load: switch to the replacement and tell the user once, never silently.
- None of this is a yes for a release.

Vorbis, APNG, reading VP8, playing sound, and reading the screen and sound on Windows and macOS are to be built.

## Order

1. File information and thumbnails in Video tools, with `pkg/media`.
2. Converter and GIF. The converter is partly moved: VP9, AV1, graphics card encoders and several input kinds are left.
3. Audio Editor: reading and export.
4. Video Editor: preview and export.
5. Screen Recorder.
6. Remove `pkg/ffmpeg`, `pkg/ffmpeg_setup`, the download, and `ffmpeg.exe` and `ffplay.exe` from the packages. The installer deletes those it installed earlier, never a user's own.

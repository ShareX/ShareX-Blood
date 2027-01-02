# Media shared library contract 1

`pkg/media` reads video files inside the program, with the packages of [ShareX/ffmpeg-blood](https://github.com/ShareX/ffmpeg-blood). It is the only package that uses them. It starts no program and does not use the network. `video-tools` uses it for file information and thumbnails.

## Public API (`namespace media`)

| Item | Purpose |
|---|---|
| `Film.open(path)` | Reads the headers of a regular file. Fails with `Unread` |
| `Film.info` | `Info`: length, bit rate, video codec, stored size, pictures a second and audio codec, with the numbers and names that FFmpeg gives |
| `Film.picture(time_ms, width, stop)` | The first picture shown at or after `time_ms`, as `-ss` takes it, made smaller to `width` (0 keeps its size). `.None` when the film has no picture there. Fails with `Unread`, or with `Cancelled` when `stop` became true |
| `Unread { why, refused, closed }` | This file is not read here. The caller may give it to FFmpeg, unless `refused` or `closed` is true. `closed`: the file could not be opened or read at all, and `why` is the reason |

- A film with a turned track header (phones) gives a turned picture. `Info` keeps the stored size, as FFmpeg does.
- `stop` is looked at before each packet and inside the decoders before each picture that they begin, wait for or pass over, also one that is never shown. Reading the places of the packets of a Matroska file is not interrupted.
- The colour matrix and the range come from the video, else from the container. H.264 that names no matrix in either is read as BT.601. For H.265, VP9 and AV1 that name none in either, `Film.info` is still given, and `Film.picture` fails with `Unread`, so that FFmpeg makes the pictures.
- The pictures are not equal to FFmpeg's byte for byte: the colours are converted by our own code.

## Refused types

ShareX Blood does not take these. `Film.open` fails with `refused: true` and `why` names the type. They are known by what the file holds, never by its name:

| Type | Known by |
|---|---|
| AVI | `RIFF` … `AVI ` at the start |
| WMV (any ASF file) | The ASF header identifier at the start |
| FLV | `FLV` and version 1 at the start |
| MPEG program stream (MPG, VOB), MPEG-1 ones too | The pack header `00 00 01 BA` at the start |
| MPEG-2 video in MP4, MOV, Matroska or WebM | The codec of the video track |

MPEG-2 video in an MPEG transport stream, or without any container, is not looked for: it is `Unread` like any other such file.

## What is read

H.264, H.265, VP9 and AV1 in MP4, MOV, Matroska and WebM, without sound or with AAC, MP3, Opus, Vorbis, FLAC, AC-3, E-AC-3 or ALAC.

Everything else is `Unread`, among it:

1. Other video codecs (MPEG-4 Part 2, VP8 and so on)
2. Other containers (MPEG-TS, GIF and so on), and files without video
3. Other sound (PCM, DTS and so on)
4. MP4 in fragments
5. MP4 with an edit list of several parts
6. Files that are cut off or damaged
7. Matroska that crops, turns or mirrors its pictures, strips the start of packets, or names no picture rate or length
8. Video that changes its form on the way (several sample entries)
9. Lossless H.264, and interlaced or 4:2:2 H.264
10. Pictures that are not 4:2:0, or with a side over 8192 pixels
11. Pictures of H.265, VP9 or AV1 that name no colour matrix, neither in the video nor in the container (the file information is read)
12. A picture that needs more than 256 MB of packets, or a packet over 32 MB
13. A film that does not begin with a key frame

## Limits

- A film is never read whole. One picture reads the packets from the key frame before it, so a film with few key frames is slow.
- A damaged file is `Unread` or gives a damaged picture, never a crash.

## Permissions

`.Env`, `.Fs`, `.Scheduler` and `.Stdio`, because the fork's packages ask for them. A program that calls `Film.picture` provides `std.tasks.Tasks`; the decoders use up to 32 threads.

## The pin

Every package of the fork is pinned to one full commit in `package.blood`, recorded in `package.lock`. `pkg/media/pin_tests.blood` fails when one differs. To move the pin, change `package.blood` and the test, then run `blood pkg lock`.

# Media shared library contract 1

`pkg/media` reads and converts video files inside the program, with the packages of [ShareX/ffmpeg-blood](https://github.com/ShareX/ffmpeg-blood). It is the only package that uses them. It starts no program and does not use the network. `video-tools` uses it for file information, thumbnails and converting.

## Public API (`namespace media`)

| Item | Purpose |
|---|---|
| `Film.open(path)` | Reads the headers of a regular file. Fails with `Unread` |
| `Film.info` | `Info`: length, bit rate, video codec, stored size, pictures a second and audio codec, with the numbers and names that FFmpeg gives |
| `Film.picture(time_ms, width, stop)` | The first picture shown at or after `time_ms`, as `-ss` takes it, made smaller to `width` (0 keeps its size). `.None` when the film has no picture there. Fails with `Unread`, or with `Cancelled` when `stop` became true |
| `convert(input, output, wish, seed, stop, percent)` | The whole film as `Wish.target`: `H264`, `Hevc`, `Gif`, `Webp` or `Apng`, with `Wish.bitrate` in bits a second or else `Wish.quality`. Gives `Converted` (size on screen, bytes, length, kb/s). Fails with `Unread`, `Cancelled` or `Failed { why }` |
| `is_same_file(a, b)` | Whether both paths name one file that exists; links are followed |
| `Unread { why, refused, closed }` | This file is not read here. The caller may give it to FFmpeg, unless `refused` or `closed` is true. `closed`: the file could not be opened or read at all, and `why` is the reason |

- A film with a turned track header (phones) gives a turned picture. `Info` keeps the stored size, as FFmpeg does.
- `stop` is looked at before each packet and inside the decoders before each picture that they begin, wait for or pass over, also one that is never shown. Reading the places of the packets of a Matroska file is not interrupted.
- The colour matrix and the range come from the video, else from the container. H.264 that names no matrix in either is read as BT.601. For H.265, VP9 and AV1 that name none in either, `Film.info` is still given, and `Film.picture` fails with `Unread`, so that FFmpeg makes the pictures.
- The pictures are not equal to FFmpeg's byte for byte: the colours are converted by our own code.

## Converting

| Subject | Rule |
|---|---|
| H.264 and H.265 | MP4 with the headers in front, H.265 as `hvc1`. 8 bit 4:2:0; H.265 keeps 10 bit. H.264 takes a quality from 12 to 51, H.265 from 8 to 51; a number outside gives the nearest |
| Quality and size | The fork's H.264 encoder is its fast one. At the same quality number its files are larger and a little less sharp than x264's |
| Odd sides | H.264 and H.265 need even ones: the last column or row is cut. FFmpeg's route stops with an error for such a film |
| GIF, WebP, APNG | No sound, loop forever. A changing picture rate is sampled at the shortest step, GIF at no more than 50 pictures a second, the others 100 |
| Turned films | Come out upright |
| Colours | The matrix, range, primaries and transfer go into the new file. GIF, WebP and APNG convert with our own code, which repeats the colour samples instead of smoothing them |
| Pixel shape | Kept in H.264 and H.265, from MP4 `pasp` or the Matroska display size |
| Sound | The first sound track, as AAC-LC at 128 kbit/s, at 44.1 or 48 kHz with one or two channels (others are resampled or mixed down). Read here: AAC in MP4, MOV and Matroska, and Opus in Matroska and WebM |
| Output | Written under `.sharex-SEED.*` names next to the output and renamed when whole. A cancel or a failure leaves an older file of that name as it was. The input is never written over |
| Length of the sound | Sound that the file puts late or long is cut 2 seconds after the end of the film. A track longer than the film by more than a tenth and 10 seconds is `Failed`, as the file is damaged. One that would need more than 8 GiB of raw samples is `Unread`. Both are worked out before it is unpacked |
| Far times | A picture more than a month after the start of the film is `Failed`. A GIF, WebP or APNG that would have more than 1,000,000 pictures is `Unread` |
| A killed program | Can leave its `.sharex-*` files behind |

`convert` is `Unread` for everything that `What is read` leaves out, and also for other sound (MP3, Vorbis, FLAC, AC-3, E-AC-3, ALAC, Opus in MP4), 6 channels of 96 kHz AAC, and GIF, WebP or APNG from H.265, VP9 or AV1 without a named colour matrix. The refused types are `Unread` with `refused` true; the converter hands them to FFmpeg all the same.

`stop` is looked at between pictures and while the sound is decoded, resampled and written. The run needs disk space next to the output for a copy of the video packets and for the sound as raw samples.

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

`.Env`, `.Fs`, `.Scheduler` and `.Stdio`, because the fork's packages ask for them. A program that calls `Film.picture` or `convert` provides `std.tasks.Tasks`; the decoders use up to 32 threads.

## The pin

Every package of the fork is pinned to one full commit in `package.blood`, recorded in `package.lock`. `pkg/media/pin_tests.blood` fails when one differs. To move the pin, change `package.blood` and the test, then run `blood pkg lock`.

# Screen recorder contract 1

`screen-recorder` records the screen to a video, an animated picture or a sound file through FFmpeg. It needs no running ShareX.

Reference: ShareX Canary (`crates/sharex-record/src/{ffmpeg,clock,lib}.rs`, `crates/sharex-nsh-app/src/{screen_recording,settings_task_recorder}.rs`).

## Processes

- **The window** never records itself. It starts `screen-recorder --job` for every recording, hides while that runs, and shows the result. A recording that crashes takes no window with it.
- **The recording process** shows the strip with the buttons, reads the screen on a second thread and feeds FFmpeg.
- **FFmpeg** is its own process, found through `contracts/ffmpeg.md`: beside the program on Windows, else on the system, else ShareX's own download, which is set up at once when there is none. When that fails the answer is `missing-tool`.
- **Picking an area** is done by the `capture` program next to this one (`--job`, action `PickRegion`).

A running recording listens on a private Unix socket (folder `0700`, socket `0600`, other users refused). `--stop`, `--pause`, `--restart` and `--abort` go there. Only one recording runs at a time.

## Started with

| Started with | What it does |
|---|---|
| No arguments, `--record` | Opens the window on Record, or shows the open one. While that window records, it stops the recording |
| `--options` | Opens the window on Options |
| `record [options]` | Records without the window and prints the path. When a recording runs already it stops that one and answers `busy` |
| `args [options]` | Prints the FFmpeg command line |
| `devices` | Lists picture and sound sources |
| `--stop`, `--pause`, `--restart`, `--abort` | Tells the running recording. `--pause` also goes on. Exit `1` when none runs |
| `--job` | Reads one JSON request on stdin (at most 64 KiB) and writes one JSON answer on stdout |
| `--version`, `-V` | Prints `screen-recorder 0.1.0 contract 1` |
| `--help`, `-h` | Shows the usage |

`Ctrl`+`C` and `SIGTERM` stop and save. Exit codes: `0` done, `1` failed or cancelled, `2` bad arguments or a bad request.

What to record, one of:

| Flag | Meaning |
|---|---|
| `--display N` | A whole display. Default: `0`, the first |
| `--area X,Y,W,H` | A place on the desktop in logical points |
| `--pick` | Choose the area on the screen |
| `--last` | The area of the last recording |
| `--active-window` | The window with the focus. On Windows and Hyprland |

How:

| Flag | Meaning |
|---|---|
| `--out FILE` | Default: a new file in ShareX's Screenshots folder. The ending always follows the codec |
| `--codec NAME`, `--gif` | `libx264` (default), `libx265`, `libvpx`, `libvpx-vp9`, `libxvid`, `h264_nvenc`, `hevc_nvenc`, `h264_amf`, `hevc_amf`, `h264_qsv`, `hevc_qsv`, `gif`, `libwebp`, `apng` |
| `--audio SRC` | `none` (default), `pulse`, `pulse:DEVICE`, `alsa:DEVICE` |
| `--audio-codec NAME` | `aac` (default), `opus`, `vorbis`, `mp3` |
| `--video SRC` | `none` records only sound |
| `--fps N` | `1..120`, default 30, animated pictures 15 |
| `--duration SEC`, `--delay SEC` | Stop after, wait before. `0` is off |
| `--crf N`, `--bitrate KBPS`, `--preset NAME` | Quality `0..51` (default 28), or `100..100000`; default preset `ultrafast` |
| `--two-pass` | Record without loss, encode afterwards |
| `--command LINE`, `--user-args LINE` | Own FFmpeg arguments, or more of them, with ShareX's placeholders |
| `--no-cursor`, `--no-bar` | Leave out the pointer, or the strip |
| `--platform NAME`, `--template` | Only for `args`: another system's command, or placeholders in place of values |

## Recording

- Every pause ends a part; the parts are joined without loss at the end, so sound and picture stop together. Restart throws all parts away, abort also leaves no file.
- GIF, WebP and APNG are recorded without loss to a temporary MP4 first and encoded afterwards.
- The film keeps real time. When reading the screen takes longer than a picture may last, the last picture is repeated.
- Codecs with 4:2:0 colors need even sides; the area loses one pixel row or column when needed.
- The strip (pause, restart, stop, abort, time) is never placed over the area when there is a free place on a display. For a whole single display it is at the bottom centre and is in the picture; `--no-bar` leaves it out.

## Job

`Contract: 1` and an `Action`. Unknown fields are refused. File paths must be absolute.

| Action | Fields |
|---|---|
| `Record` | `Output`, `Target` (`Display`, `Pick`, `Last`, `ActiveWindow`), `Display`, `Area` (`X`, `Y`, `Width`, `Height`, in points), `Fps`, `Duration`, `StartDelay`, `Codec`, `AudioCodec`, `VideoSource`, `AudioSource`, `Crf`, `UseBitrate`, `Bitrate`, `Preset`, `DrawCursor`, `TwoPass`, `GifStatsMode`, `GifDither`, `CustomCommand`, `UserArgs`, `HideBar` |
| `BuildArgs` | The same, and `Platform`, `Template` |
| `Devices` | |
| `Open` | `Tab` (`Record` or `Options`) |
| `Stop`, `Pause`, `Restart`, `Abort` | |

`Record` answers `{"Contract":1,"Ok":true,"Action":"Record","Output":…,"Frames":…,"Bytes":…,"Duration":…,"Warning":…}`. `Warning` says why a recording ended early while its file is good. `Duration` is the length of the film: when FFmpeg reads the screen itself, it comes from FFmpeg's own report, so the moment it needs to start does not count.

An error is `{"Contract":1,"Ok":false,"Error":{"Code":…,"Message":…}}` with one of `bad-request`, `unsupported-contract`, `busy`, `not-running`, `no-target`, `pick-failed`, `cancelled`, `missing-tool`, `capture-failed`, `ffmpeg-failed`, `io-error`, `open-failed`.

## Files

`$XDG_DATA_HOME/sharex-blood/screen-recorder/state.json` holds the options and the theme, `last-area.json` the last area. The window is 800 x 600 points, at least 740 x 540.

## The pointer's track

While a film (`mp4`, `mkv`, `webm`, `mov`, `avi`) is made on Hyprland, a third thread asks Hyprland every 16 ms where the pointer is. The finished track goes to the shared folder of `contracts/pointer.md`, so Video Editor can draw the pointer and let a zoom follow it. Animated pictures and sound have no track. When the track can't be kept, the film is still good and nothing is said.

Clicks are not in the track: Hyprland does not tell a program about buttons that are pressed elsewhere. On other desktops, on Windows and on macOS no track is written yet.

## Feature parity

| Feature | Reference | Status in `screen-recorder` 0.1.0 |
|---|---|---|
| Screen recording (video codecs + two-pass GIF/WebP/APNG + audio-only) | Canary / Issue #1 | Done |
| FFmpeg Options configurator (Options tab, presets, custom command, user args) | Canary / Issue #1 | Done |
| Floating control strip (pause, restart, stop, abort, timer) | Canary / Issue #1 | Done |
| Click-through border overlay around recording region | Issue #1 | Not implemented (needs click-through transparent overlay window in Blood `pkg/ui`) |
| Single-source audio capture (`pulse`/`alsa`/`dshow`/`avfoundation`) | Canary / Issue #1 | Done |
| Dual-source audio mixer (system audio + microphone mixing) | Canary / Issue #1 | Not implemented |
| Webcam PiP overlay | Issue #1 | Not implemented |
| Pointer log (`.pointer.json` for Video Editor) | Canary / Issue #1 | Done on Hyprland (position only; clicks unavailable on Hyprland); not yet implemented on Windows/macOS/X11 |
| Single-instance window/options IPC (`SHOW`, `OPTIONS`) and recording control IPC (`--stop`/`--pause`/`--restart`/`--abort`) | Canary | Done (Unix sockets; a private folder of command files on Windows, `pkg/instance/mailbox.blood`) |

## Different from Canary

- Canary notes places and clicks on Windows and X11, and nothing on Wayland. This program notes places on Hyprland.

- On Wayland the pictures come from Blood's screen reader (`wlr-screencopy`) and go to FFmpeg's stdin, so no PipeWire portal is needed. Sway and Hyprland have it. GNOME and KDE only offer single screenshots, which is far too slow for a film.
- The area cannot be moved while paused.
- The mouse highlighter is not part of it.

## Checked

Live on Hyprland, one 3840 x 2160 display: 30 pictures a second at full size (117 of 120 pictures different in 4 s), areas, last area, active window, H.264, H.265, VP9, Xvid, GIF, WebP, APNG, two passes, own command, sound with and without picture, pause, restart, stop and abort. Live on Windows 11 (the x64 program on an ARM64 laptop, one 1920 x 1080 display): an area as H.264 and as GIF, from the command line and through the window with a picked area, a clip paused halfway and continued. Not tested live: macOS, X11 desktops, hardware codecs, several displays.

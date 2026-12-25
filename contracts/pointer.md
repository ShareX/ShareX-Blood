# Pointer track contract 1

`pkg/pointer` keeps where the mouse pointer was during a recording. `screen-recorder` writes a track, `video-editor` reads it. Neither needs the other to run.

Reference: ShareX Canary (`crates/sharex-video-editor/src/pointer.rs`, `crates/sharex-nsh-app/src/pointer_log.rs`).

## Where

One file per recording in `$XDG_DATA_HOME/sharex-blood/pointer` (`%LOCALAPPDATA%\sharex-blood\pointer` on Windows). ShareX's own folder is never written. At most 300 tracks are kept; the oldest go first.

The name is a fingerprint of the video, so a renamed or moved video keeps its track and a changed one has none: the first 16 bytes, in hex, of the SHA-256 of the length (8 bytes, little-endian), the first 256 KiB, and at most the last 256 KiB after that. The ending is `.json`.

## The file

`{"drawn":false,"moves":[[ms,x,y],…],"clicks":[[ms,x,y],…]}`

- `drawn`: the recording itself shows the pointer.
- `ms`: time in the finished video, pauses left out, never going back.
- `x`, `y`: parts of the picture's width and height; 0 is the left or top edge. A pointer outside the picture is at most 0.02 beyond its edge.

Between two moves the pointer goes in a straight line, so a writer notes the end of a rest too. A damaged mark is skipped; a damaged or missing file means no track, which is no error.

## Checked

Read, written and asked in `pkg/pointer` tests. Live on Hyprland: a recording with a pause and two moves made a track whose times fit the video. Not checked: Windows, macOS, X11.

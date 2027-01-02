# GIF library contract 1

`pkg/gif_file` writes animated GIF files with ShareX's own colours, reads the blocks of a GIF without decoding it, and shows its frames as a viewer does.

Reference: ShareX Canary `09326ec4`, `crates/sharex-tools/src/image_converter.rs` (`mod gif`) and `animated_gif_trimmer.rs`.

Use it with `Dep { name: "gif" }`, and with `imaging` and `image` at the workspace pin.

## Writing

| Function | What it does |
|---|---|
| `quantize(picture)` | At most 256 colours: exact ones when they fit, else up to 32 flat colours and the best splits, dithered (Sierra Lite). Alpha under 128 is transparent |
| `write_header(out, w, h)` | The start of the file. Sides are at most 65535: check before |
| `write_loop(out, repeat)` | Repeat so many times, 0 for ever. Leave it out to play once |
| `write_frame(out, frame, delay_ms)` | One frame with its own colours, cleared before the next one |
| `write_end(out)` | The end of the file |

## Reading

| Function | What it does |
|---|---|
| `read(data, min_frames)` | A `File`: size, blocks, frames, repeat count and start times |
| `File.duration`, `delay(i)`, `starts` | Times in hundredths of a second. A delay of 0 counts as 1, a frame without settings as 10 |
| `File.frame_at(time)` | The frame that shows at a time |
| `Player.show(file, i, stop)` | Puts frame `i` on `player.canvas`. Playing forward decodes each frame once, a jump back starts at the nearest frame that needs nothing before it |
| `File.can_copy(first, end)` | Whether the frames may be copied as they are |
| `File.copy_frames(first, end)` | Those frames byte for byte, with the comments and settings of the file |
| `File.copy_matches(trimmed, first, stop)` | Whether the copy starts with the picture the original shows there |

Errors: `Invalid` (broken, cut off, without a frame or with too few frames), `PlainText` (a plain text block, which cannot be copied safely), `TooLarge` (over 256 MiB of pixels) and `Stopped`.

## Same as ShareX Canary

The files in `fixtures/gif` come from Canary's code. The tests compare whole files byte for byte: three made from pictures, a lossless cut, a re-encoded cut, a cropped and scaled cut, and a re-encode at the same size. Every shown frame is compared pixel for pixel, with all disposal methods, transparency and frames without settings.

Two differences:

- **256 colours.** Canary counts the palette in one byte, so a picture without transparency that needs all 256 colours gets an empty search tree, and most of its pixels turn into the first colour. `pkg/gif_file` maps them properly. The fixtures use Canary's code with that one line corrected.
- **Size limit.** Canary opens canvases up to 512 MiB, `pkg/gif_file` up to the 256 MiB of `pkg/imaging`.

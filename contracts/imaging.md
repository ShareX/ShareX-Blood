# Imaging contract 1 (part 1: load, save, transform)

`pkg/imaging` is the picture library behind the image editor, image viewer, image tools, effects and scrolling capture. It builds on Blood's `pkg/image` and adds ICO, TIFF, EXIF orientation, ICC conversion, saving and ShareX's transforms. A picture is `image.Image`: straight (not premultiplied) RGBA8.

Use it with `Dep { name: "imaging", caps: [.Fs] }` and the `image` dependency at the same pin as this package.

## Load

| Function | What it does |
|---|---|
| `sniff(bytes)` | The format, read from the content, never the file name |
| `decode(bytes, Options)` | Bytes to RGBA8 |
| `load(path, Options)` | Reads a file and decodes it |
| `orient(picture, n)` | Applies EXIF orientation 1 to 8 |
| `metadata(bytes, kind)` | EXIF orientation and ICC profile |
| `convert_to_srgb(mut picture, icc)` | Converts an RGB matrix or grey profile to sRGB |

`Options`: `orient` (true), `color_manage` (true), `max_pixels` (`MAX_PIXELS`, 67,108,864, which is 256 MiB of pixels). Four 4K displays side by side are about 33 million.

Loads PNG, JPEG (baseline, progressive, grey, CMYK), GIF and animated WebP (first frame), BMP, WebP (lossy and lossless), ICO (largest entry, deepest colour on a tie) and TIFF (strips; grey, RGB or RGBA at 8 or 16 bits; stored, LZW, Deflate or PackBits).

Not loaded (`Error.Unsupported`): tiled, palette, CMYK or planar TIFF. LUT-based ICC profiles are ignored and the pixels stay as they are. A broken profile or orientation never makes loading fail.

## Save

| Function | What it does |
|---|---|
| `encode(picture, Format)` | The file bytes |
| `encode_icon(picture, sizes)` | ICO with the chosen sizes from `ICON_SIZES` (16, 32, 48, 64, 128, 256) |
| `prepare_image(picture, format, jpeg_quality, auto_jpeg_kb)` | Encodes, switching to JPEG when the result is over the limit (0 is no limit) |
| `save(path, picture, Format)` | Encodes and saves |
| `save_bytes(path, bytes)` | Writes a temporary file beside the target and renames it over |
| `format_for(path, jpeg_quality)` | Format from a file name, PNG when unknown, `.webp` means lossless |
| `reduce_to_256(picture)` | The GIF colour reduction on its own |

`Format`: `PngFast`, `Png`, `Jpeg { quality }`, `Gif`, `Bmp`, `Tiff` (uncompressed), `Ico` (all sizes), `WebpLossless`, `WebpLossy { quality }`.

- A failed save leaves the old file whole.
- JPEG and BMP put white behind transparency.
- GIF: only alpha 0 stays transparent, every other pixel becomes opaque, as Canary.
- Lossy WebP is a VP8 key frame with the alpha channel kept exactly. It is at most 16383 pixels a side.

## Transform

| Function | What it does |
|---|---|
| `blank(w, h)` / `copy(picture)` | A transparent picture, or a copy |
| `crop(picture, x, y, width, height)` | Canary's clamping; an empty rectangle gives a copy |
| `rotate90` / `rotate180` / `rotate270` | Quarter turns |
| `flip(picture, Flip)` | `Horizontal`, `Vertical` or `Both` |
| `rotate(picture, degrees, auto_resize)` | Any angle, transparent outside |
| `rotated_size(w, h, degrees)` | The canvas size after `rotate` with `auto_resize` |
| `resize(picture, width, height, Mode, Filter)` | `Fill`, `Fit` or `Stretch`; `Mitchell`, `CatmullRom`, `Smooth`, `Nearest`, `Lanczos` |
| `resize_area(picture, x, y, w, h, width, height, Filter)` | One area drawn onto a new size, filtered even when the size stays the same (the GIF trimmer) |
| `target_size(sw, sh, width, height, keep_aspect, Anchor)` | The size to ask `resize` for |
| `thumbnail(picture, width, height)` | Fits inside the box, never enlarges |
| `fit_square(picture, size)` | Centred on a transparent square |
| `resize_canvas(picture, top, right, bottom, left, colour)` | Adds or cuts edges |
| `pad(picture, margin, colour)` | The same margin on every side |
| `flatten(picture, colour)` | The picture over a colour |
| `rounded_corners(picture, radius)` | Transparent, smooth corners |

Errors: `Malformed`, `Unsupported`, `TooLarge { w, h }`, `Io`. `checked_bytes(w, h, limit)` gives the pixel buffer size or `TooLarge`.

## Parity with ShareX Canary

Golden files in `fixtures/imaging` are generated patterns, processed by the code of ShareX Canary `09326ec4`. Largest difference per channel, out of 255:

| Case | Difference |
|---|---|
| PNG (8 and 16 bit), BMP, GIF, lossless WebP, ICO, TIFF decoding | 0 |
| JPEG decoding, with or without EXIF turning | 2 |
| JPEG with a Display P3 profile | 4 |
| PNG with an RGB or grey profile | 1 |
| Resize (Mitchell, CatmullRom, Smooth), `fit_square`, `resize_canvas`, `flatten` | 0 |
| `rotate` by 30 degrees | 3 pixels differ: one edge pixel by 105, two by at most 2 |

Not compared with Canary: the `Nearest` and `Lanczos` filters, `rounded_corners`, `thumbnail`. An interlaced 16-bit PNG keeps the high byte instead of rounding, so it can be 1 off.

Saved bytes need not equal Canary's. Lossless formats give back the same pixels. JPEG at quality 90 has Canary's size within 0.2 percent and differs from Canary's picture by at most 15. A GIF with more than 256 colours gets a different palette (median cut, not NeuQuant): 27.1 dB against 28.2 dB on the test pattern.

## Known limits

- Lossy WebP looks like Google's encoder at the same quality (within 0.4 dB) but files are 2 to 3 times larger. It needs better mode choice and probabilities.
- The effect list, shapes, strokes, text and blur are part 2.

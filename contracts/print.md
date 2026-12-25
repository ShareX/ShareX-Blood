# Print contract 1

`pkg/print` renders an image onto a printable page, generates print preview images, writes PDF and PNG files directly (print to file), and submits print jobs through CUPS on Linux. It never sends jobs to a real printer during automated tests.

Reference: ShareX Canary (`PrintSettings`, `PrintWindow`, `PrintHelper` in `crates/sharex-nsh-app/src/flow_quick_actions.rs`) and ShareX-GPUI (`crates/sharex-app/src/print.rs`, `print_window.rs`).

## API

Use it with `Dep { name: "print", caps: [.Fs, .Process] }` and `imaging` + `image` at the workspace pin.

### Types

| Type | Fields / variants |
|---|---|
| `PaperSize` | `Letter` (8.5 x 11 in, default), `A4` (8.27 x 11.69 in), `Legal` (8.5 x 14 in), `A3` (11.69 x 16.54 in), `Tabloid` (11 x 17 in) |
| `Orientation` | `Auto` (default, swaps sides whenever `img_w > img_h`), `Portrait`, `Landscape` |
| `PrintSettings` | `printer: str` (`""` = system default), `copies: u32` (`1..=999`, default `1`), `paper_size: PaperSize`, `orientation: Orientation`, `margin: i32` (`0..=1000` hundredths of an inch, default `5`), `auto_rotate_image: bool` (default `true`), `auto_scale_image: bool` (default `true`), `allow_enlarge_image: bool` (default `false`), `center_image: bool` (default `false`), `show_print_dialog: bool` (default `true`), `default_printer_override: str` |
| `PrinterInfo` | `name: str`, `is_default: bool`, `accepting: bool`, `status: str` |
| `Error` | `NoPrinter`, `InvalidOption { message: str }`, `CommandFailed { message: str }`, `ImageFailed { message: str }`, `Io { message: str }` |

### Functions

| Function | What it does |
|---|---|
| `page_size_hundredths(paper, orientation, img_w, img_h)` | Returns `(w, h)` in hundredths of an inch; swaps sides for `Landscape` (or `Auto` when `img_w > img_h`) |
| `render_image_page(source, page, settings, supersample)` | Renders `source` onto a white `page * supersample` sheet with Canary's margin, auto-rotate (90 degrees clockwise), auto-scale (fit, optional enlarge, optional center), or actual-size clipping, compositing premultiplied alpha over white |
| `preview_supersample(page)` | Picks a responsive supersample factor (1 to 3) so interactive previews stay fast and bounded |
| `encode_pdf(page, page_hundredths, title)` | Builds a valid single-page PDF 1.4 (`MediaBox` in points = `hundredths * 0.72`, `FlateDecode` DeviceRGB image stream, exact `xref` table) |
| `write_print_file(path, source, settings, title)` | Renders the page and atomically writes PDF (default, embedding `title`) or PNG (when path ends with `.png`, case-insensitive) |
| `parse_lpstat_output(p_out, d_out)` | Pure parser for `lpstat -p` and `lpstat -d` output |
| `build_lp_args(printer, copies, title, media)` | Builds safe `lp` argv without shell interpolation; rejects printer names starting with `-` or containing control characters |
| `list_printers()` | Queries CUPS via `lpstat -p` and `lpstat -d`; returns an empty list (never fails) when no printers are installed |
| `print_image_cups(source, settings, title)` | Renders to PDF and pipes it to `lp` on stdin; returns `Error.NoPrinter` if no printer is available |

## Parity with ShareX Canary and GPUI

- Default `margin` is `5` hundredths of an inch, clamped to `0..=1000`.
- `auto_rotate_image` turns the image 90 degrees clockwise when the image and printable rectangle have opposite orientations.
- `auto_scale_image` fits inside the margin, capping scale at `1.0` unless `allow_enlarge_image` is true.
- `center_image` centers inside the printable rectangle when `auto_scale_image` is true.
- Without `auto_scale_image`, the image renders at one hundredth of an inch per pixel and is clipped to the margin.
- Transparent pixels composite cleanly over white paper with no dark fringes.
- A margin wider than half the page produces a blank white page.
- `PaperSize`, `Orientation`, and `copies` are added on top of Canary's `PrintSettings` so Linux CUPS printing works standalone without a separate system dialog.

## Security and safety

- Never runs a shell; invokes `lpstat` and `lp` directly with validated argument vectors.
- Printer names beginning with `-` or containing control bytes are rejected with `Error.InvalidOption`.
- Job titles have control bytes stripped and are bounded in length before embedding in PDF metadata or passing to `lp -t`.
- `write_print_file` uses atomic writes (`imaging.save_bytes`).
- Automated tests use pure helpers (`parse_lpstat_output`, `build_lp_args`) and `write_print_file`; they never invoke `lp` against a real printer.

## Platform limits

- **Linux:** Full CUPS support (`lpstat`, `lp`) plus PDF/PNG print-to-file.
- **Windows / macOS:** PDF/PNG print-to-file works everywhere; native GDI (`Windows`) and `NSPrintOperation` (`macOS`) backends are not implemented yet.

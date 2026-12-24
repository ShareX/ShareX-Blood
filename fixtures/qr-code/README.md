# QR Code golden fixtures

Captured from `ShareX/ShareX-Canary` `develop` commit `57405976191d4c0016de985d4dc45705eb9aae6a` using its exact `crates/sharex-tools/src/qr_code.rs` functions (`check_content`, `generate`, `luminance`, `scan`) compiled in a temporary standalone Rust crate outside the repo against `rxing 0.9.4` (offline, features `encoders`, `decoders`, `full_barcode_format_support`, `multi_barcode_readers`, `encoding_rs`).

## Files

- `manifest.json`: source commit, `rxing` version, expected dimensions, version, module count, mask pattern, input text, and expected scan results for every image.
- `*.png`: reference images generated or transformed by Canary's logic (including `numeric_short`, `alpha_short`, `url_sharex`, `hello_small`, `hello_tiny_expand`, `unicode`, `max_ascii_2952`, `inverted_unicode`, `rotated_90`, `rotated_180`, `rotated_45`, `blank`, `multi_two`).
- `*.matrix`: module-by-module ASCII grid (`#` = dark, `.` = light) extracted from the rendered PNGs for exact pixel/module parity checks.

## Comparison rule

`qr-code` compares **decoded RGBA pixels** (and version, module count, mask pattern, margin, and dimensions), **not raw PNG file bytes**, because PNG compression differs between Rust's `image` crate and Blood's `pkg/image`.

## Barcode scan goldens (`bar_*.png`)

`barcode_cases` in `manifest.json` holds what Canary's `scan` returns for each picture, in Canary's order. They were captured from `ShareX/ShareX-Canary` commit `eeed78a2729cb8668c70b5257b222263434f28da` with a temporary program outside the repo that runs the same steps as `scan` (same luminance formula, `TryHarder`, `AlsoInverted`, `detect_multiple_in_luma_with_hints`, empty and repeated texts dropped) on `rxing 0.9.4`. The program was deleted afterwards.

The pictures were made with zint 2.16.0 and ImageMagick: single symbols, turned, inverted and painted over copies, several symbols joined into one picture, random noise and random stripes. The two `bar_stripes_rss14_*` pictures are regressions: one must give no result, the other a 15 digit text.

Cases for all 19 barcode formats returned by Canary are now decoded (`qr_code_decodes: true`). Linear barcode cases are verified in `binaries/qr-code/barcode_tests.blood`. The six additional 2D formats, QR Kanji/Shift-JIS, Big5/GB18030/EUC-KR/Hanzi CJK cases (`qr_big5_*.png`, `qr_gb18030_*.png`, `qr_euckr_*.png`, `qr_hanzi_mode.png`), and 2D comparison regression cases (`reg_*.png`) are verified in `binaries/qr-code/matrix_tests.blood`.

`qr_bad_utf8.png` (zint 2.16.0, ECI 26 followed by bytes that are not UTF-8) is a symbol whose error correction passes but whose text cannot be read. Canary lists nothing for it.

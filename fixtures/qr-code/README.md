# QR Code golden fixtures

Captured from `ShareX/ShareX-Canary` `develop` commit `57405976191d4c0016de985d4dc45705eb9aae6a` using its exact `crates/sharex-tools/src/qr_code.rs` functions (`check_content`, `generate`, `luminance`, `scan`) compiled in a temporary standalone Rust crate outside the repo against `rxing 0.9.4` (offline, features `encoders`, `decoders`, `full_barcode_format_support`, `multi_barcode_readers`, `encoding_rs`).

## Files

- `manifest.json`: source commit, `rxing` version, expected dimensions, version, module count, mask pattern, input text, and expected scan results for every image.
- `*.png`: reference images generated or transformed by Canary's logic (including `numeric_short`, `alpha_short`, `url_sharex`, `hello_small`, `hello_tiny_expand`, `unicode`, `max_ascii_2952`, `inverted_unicode`, `rotated_90`, `rotated_180`, `rotated_45`, `blank`, `multi_two`).
- `*.matrix`: module-by-module ASCII grid (`#` = dark, `.` = light) extracted from the rendered PNGs for exact pixel/module parity checks.

## Comparison rule

`qr-code` compares **decoded RGBA pixels** (and version, module count, mask pattern, margin, and dimensions), **not raw PNG file bytes**, because PNG compression differs between Rust's `image` crate and Blood's `pkg/image`.

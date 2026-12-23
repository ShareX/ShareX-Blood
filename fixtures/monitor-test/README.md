# Monitor Test fixtures

Captured by running the unmodified source code of:

- ShareX Canary commit `574059761`: `crates/sharex-tools/src/monitor_test.rs` and `crates/sharex-session/src/{lib,environment,profile,plan}.rs`
- ShareX GPUI commit `d1a69977d`: `crates/sharex-app/src/display_diagnostics.rs`

Crate versions match Canary's `Cargo.lock`: `image` 0.25.10 (PNG only), `serde` 1.0.230, `serde_json` 1.0.157, `sha2` 0.11.3, `chrono` 0.4.46.

## Method

1. Extract the exact source files with `git show` into a temporary Cargo workspace under `/tmp/canary-capture-mt` (outside every repository).
2. Compile and run `canary-capture-mt` (Rust edition 2024) with `sharex-session` as a local path crate so zero lines of reference source are edited.
3. Save the generated JSON files and PNG images here.

Nothing was built or written inside the Canary or GPUI checkouts.

## Files

- `monitor_test.json`: defaults, constants, relative mode wrapping, `to_byte` (half-to-even), `format_value` (half away from zero), `hex`, `advance_motion`, `wheel_speed`, `motion_bar_starts`, `pattern_cell_pixels`, and metadata plus raw RGBA SHA-256 hashes for every rendered PNG.
- `images/pat_*.png`: rendered pattern PNGs (Horizontal lines, Vertical lines, Checkerboard) across cell sizes 1, 2, 5 and odd dimensions.
- `images/grad_*.png`: rendered gradient PNGs (Horizontal, Vertical, Forward diagonal, Backward diagonal), including default white-to-black, color gradients, and translucent-over-black gradients.
- `diagnose.json`: `SessionProfile::from_environment` and `plan` results (both structured JSON and Rust `Debug` output) for fixed synthetic Linux environments (Hyprland, GNOME, KDE Flatpak, Sway with/without `zwlr_layer_shell_v1`, X11 Xfce, headless Linux, and backend overrides). No real host hardware or user environment data is included.
- `diagnostics.json`: `display_diagnostics::build` plain text outputs for fixed synthetic single-monitor (Wayland) and dual-monitor (X11) `OtherSnapshot` fixtures. No real host hardware data is included.

Do not edit these files by hand: capture them again and record the new commit.

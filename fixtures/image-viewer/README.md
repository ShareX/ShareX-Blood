# Image viewer fixtures

Test fixtures for `image-viewer` and `pkg/print` are generated programmatically at test time using `pkg/imaging` and `std.r#test.TempDir`, so no personal screenshots or large binary blobs are stored in the repository.

Reference commits:
- ShareX Canary (`develop`): `09326ec48` (`crates/sharex-core/src/files.rs`, `crates/sharex-nsh-app/src/tool_metadata_viewer.rs`, `flow_quick_actions.rs`)
- ShareX-GPUI: `crates/sharex-app/src/image_viewer.rs`, `image_viewer/model.rs`, `print.rs`, `print_window.rs`

Covered generated cases:
- Folder playlists with mixed extensions and mixed case (`A.JPG`, `b.webp`, `c.png`, `d.tiff`, ignored `notes.txt` and subdirectories)
- GPUI status text formatting and 128-character truncation
- Zoom-around-pointer invariance and 10% to 1000% clamping
- UV quad clipping math for oversized panned/zoomed images
- Bounded 192 MiB LRU cache eviction (farthest entry dropped first, current index protected)
- Settings persistence preserving unknown JSON keys and rejecting malformed JSON
- Print page layout parity (small image inside margin, enlarge + center, auto-rotate vs upright, no auto-scale clip, transparent pixels on white paper, oversized margin blank page)
- Pure-Blood PDF 1.4 header, MediaBox, FlateDecode, escaped title, xref table, and EOF
- CUPS `lpstat` parsing (default printer, disabled printer, no printers) and `lp` option-injection guard
- Atomic PDF and PNG print-to-file output

# Photo Editor golden fixtures

Reference: ShareX Canary (`crates/sharex-photo-editor`, commit `09326ec4872f3ad53250a39ade933405d2e6ea6a`).

Golden project files copied from Canary `tests/golden/`:
- `project_cs.sxpe`: C# ShareX Photo Editor project (20x14, 96 DPI, 15 layers including nested groups, layer styles, Bezier shape, text, smart object, frame, gradient/pattern fills, curves, gradient map, selection, alpha channels, guides, notes, counts, samplers, slices, paths, work path)
- `project_rs.sxpe`: Rust ShareX Canary project with the same document structure

Verified in `binaries/photo-editor/photo_editor_tests.blood`, `core_tests.blood`, `window_tests.blood`, and `milestone1_tests.blood`:
- Opening, compositing, and round-tripping both Canary `.sxpe` files while preserving unknown JSON fields and extra ZIP entries
- All 30 `LayerBlendMode` enum names and blend math (`Multiply`, `Difference`, `Clear`, etc.)
- Layer groups (PassThrough/isolated), linking, alignment, clipping masks, and layer styles (drop shadow, stroke, outer glow, color overlay, inner shadow)
- Bezier vector paths with anchor/node/handle editing, smooth mirroring, shape fill and aligned/dashed strokes
- Brush presets, tip shapes (`Round`, `Square`, `Flat`, `Chisel`, `Speckle`), aliased Pencil, Mixer pigment blending, and pressure toggles
- Multi-stop gradients (`Linear`, `Radial`, `Angle`, `Reflected`, `Diamond`) with presets, reverse, and 8x8 Bayer dithering
- Curves (Fritsch-Carlson monotone cubic spline LUT across RGB/R/G/B), per-channel Levels, Color Balance tonal ranges, Channel Mixer, and Gradient Map
- Undo/Redo stack, off-thread compositing, unsaved-changes close warning, and `--job` `Info`, `Flatten`, and `Transform` (`Rotate90` swapping 16x12 -> 12x16)

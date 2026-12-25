# Photo Editor golden fixtures

Reference: ShareX Canary (`crates/sharex-photo-editor`).

Verified in `binaries/photo-editor/photo_editor_tests.blood`:
- All 30 `LayerBlendMode` enum names and blend math (`Multiply`, `Difference`, `Clear`, etc.)
- Multi-layer compositing with pixel layers + non-destructive adjustment layers (`Invert`, `BlackAndWhite`, `BrightnessContrast`, etc.)
- Undo/Redo stack across layer additions and edits
- `.sxpe` ZIP project archive save & reload preserving layer kinds, blend modes, visibility, and pixel PNGs
- `--job` `Info`, `Flatten`, and `Transform` (`Rotate90` swapping 16x12 -> 12x16)

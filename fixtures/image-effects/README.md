# Golden pictures for pkg/effects

Rendered by ShareX Canary (`sharex-image-effects::apply_effect`) at commit
`09326ec4872f3ad53250a39ade933405d2e6ea6a` on deterministic generated inputs
(`input.png` 64 x 48 with opaque colors, border, transparent cutout, and semi-transparent patch;
`shape.png` 48 x 36 opaque rectangle on transparent background; `overlay.png` 16 x 12 watermark).

Each `.rgba` file stores `u32` little-endian width, `u32` little-endian height, then straight
RGBA8 pixels. `Slice`, `TornEdge`, and `DrawParticles` use an unseeded shared RNG in Canary, so
they are checked by dimensions, invariants, and deterministic `DotNetRandom` tests instead of a
single fixed snapshot. Text fixtures use DejaVu Sans.

# Ruler golden fixtures

Reference: ShareX Canary (`crates/sharex-tools/src/ruler.rs`, commit `09326ec4`).

- `boxed.png`: 100x60 opaque white image (`#FFFFFF`) with a 20x10 opaque black rectangle (`#000000`) at `(10, 10)..(30, 20)`. Matches the `boxed()` helper in Canary's `ruler.rs` unit tests:
  - Horizontal color run at `(15, 12)` tolerance 0 -> `x=10, y=12, w=20, h=1` (`20 px`)
  - Vertical color run at `(15, 12)` tolerance 0 -> `x=15, y=10, w=1, h=10` (`10 px`)
  - Content bounds of `(5, 5, 45, 25)` tolerance 0 -> `x=10, y=10, w=20, h=10` (`20 × 10 px`)
  - Tolerance 30% -> `color_tolerance = 76` (round ties to even on `76.5`)

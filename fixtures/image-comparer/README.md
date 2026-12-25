Fixtures for image-comparer against ShareX Canary commit 09326ec4872f3ad53250a39ade933405d2e6ea6a.
- a.png / b.png: 64x48 pair where top-left 16x16 is transparent with different RGB (must match) and 24..40 x 16..32 differs (256 px).
- Expected: MatchingPixels=2816, DifferingPixels=256, TotalPixels=3072, Similarity=91.666667, Identical=false.

# Effects library contract 1 (`pkg/effects`)

`pkg/effects` applies ShareX image effect presets (`ShareX.ImageEffectsLib`) to straight RGBA8 `image.Image` pictures, serialises presets to and from JSON, and reads and writes `.sxie` effect packages safely.

Reference: ShareX Canary `09326ec4872f3ad53250a39ade933405d2e6ea6a` (`crates/sharex-image-effects`, `crates/sharex-core/src/image_effects`).

## Using it

Dependency: `Dep { name: "effects", caps: [.Fs] }` alongside `imaging`, `draw` (`allow_ffi: true`) and `image`.
Provide `std.sys.Fs`, `std.tasks.Tasks`, and `draw.TextSys` at the root when applying effects that load files, run in parallel, or draw text.

| Area | Entry points |
|---|---|
| Schema | `EFFECTS`, `effect_def(type_name)`, `EffectDef`, `EffectGroup`, `PropDef`, `PropKind`, `EnumValue` |
| Preset model | `Preset`, `Effect`, `Effect.new(def)`, `Preset.default_preset()`, typed getters/setters (`int`, `float`, `bool`, `text`, `color`, `pair`, `margins`, `font`, `gradient`, `enum_value`, `enum_name`), `enabled`, `custom_name`, `display_name`, `summary` |
| Values | `Color` (`draw.Color`), `Margins`, `Font`, `FontUnit`, `FONT_BOLD/ITALIC/UNDERLINE/STRIKEOUT`, `Gradient`, `GradientMode`, `GradientStop`, parse and format helpers matching ShareX converters |
| JSON | `preset_to_json(preset)`, `preset_from_json(text)`, `presets_to_json(presets)`, `presets_from_json(text)`, `package_json(preset)` (short `$type` class name) |
| Apply | `apply_preset(preset, image)`, `apply_preset_with_base(preset, image, assets_dir)`, `apply_effect(effect, image)`, `apply_effect_with_base(effect, image, assets_dir)`, `is_ported(type_name)` |
| `.sxie` package | `package_sxie(output_path, preset_json, assets_dir)`, `extract_sxie(package_path, destination_dir)`, `sanitize_imported(preset, effects_folder)` |
| Limits | `MAX_PIXELS` (67,108,864), `MAX_PACKAGE_BYTES` (100,000,000), `MAX_PACKAGE_ENTRIES` (1,024), `MAX_SIDE` (32,768) |

## Effect groups (all 51 Canary types)

| Group | Count | Effects |
|---|---|---|
| Adjustments | 15 | `Alpha`, `BlackWhite`, `Brightness`, `MatrixColor`, `Colorize`, `Contrast`, `Gamma`, `Grayscale`, `Hue`, `Inverse`, `Polaroid`, `ReplaceColor`, `Saturation`, `SelectiveColor`, `Sepia` |
| Drawings | 8 | `DrawBackground`, `DrawBackgroundImage`, `DrawBorder`, `DrawCheckerboard`, `DrawImage`, `DrawParticles`, `DrawTextEx`, `DrawText` |
| Filters | 18 | `Blur`, `ColorDepth`, `MatrixConvolution`, `EdgeDetect`, `Emboss`, `GaussianBlur`, `Glow`, `MeanRemoval`, `Outline`, `Pixelate`, `Reflection`, `RGBSplit`, `Shadow`, `Sharpen`, `Slice`, `Smooth`, `TornEdge`, `WaveEdge` |
| Manipulations | 10 | `AutoCrop`, `Canvas`, `Crop`, `Flip`, `ForceProportions`, `Resize`, `Rotate`, `RoundedCorners`, `Scale`, `Skew` |

## Safety and limits

- **Pixel and size guard:** Every allocating effect checks `w > 0`, `h > 0`, `w <= MAX_SIDE`, `h <= MAX_SIDE`, and `w * h <= MAX_PIXELS` before allocating. Out-of-range sizes, non-finite numbers, division by zero in convolution, or failed crops return `EffectError.Failed` instead of aborting.
- **Untrusted `.sxie` archives:**
  - Archive file size and total declared uncompressed size are checked against `MAX_PACKAGE_BYTES` (100,000,000 bytes).
  - Entry count is bounded by `MAX_PACKAGE_ENTRIES` (1,024).
  - Actual inflated bytes are counted against the same remaining budget (declared sizes are never trusted).
  - Entry names with backslashes are normalized to `/`. Empty names, absolute paths, drive letters (`C:`), leading `/`, `.` or `..` segments, NUL bytes, or symlinks are skipped or refused so nothing can leave the destination folder.
  - Only `Config.json` (case-insensitive) and supported image extensions (`.png`, `.jpg`, `.jpeg`, `.bmp`, `.gif`, `.tif`, `.tiff`, `.webp`, `.ico`) are extracted.
  - `sanitize_imported` clears `DrawImage.ImageLocation`, `DrawBackgroundImage.ImageFilePath`, and `DrawParticles.ImageFolder` when the path is not inside the effects folder.
- **Local asset paths:** `DrawImage`, `DrawBackgroundImage`, and `DrawParticles` refuse empty paths, URI schemes other than local `file:`, UNC (`//` or `\\`) and device paths, and `..` escapes outside the configured assets folder when one is supplied.

## Differences on purpose

- **Pixel storage:** `pkg/effects` works on straight RGBA8 (`image.Image`), matching `pkg/imaging` and `pkg/draw`. Skia-round-trip premultiplied quantization (`skia_round_trip`) is applied where Canary applies it so opaque and semi-transparent pixels match Canary closely.
- **Text drawing:** `DrawText` and `DrawTextEx` use `pkg/draw`'s Fontconfig/HarfBuzz/FreeType outliner (`draw.layout`) and `draw.fill_mask` for fills, outlines, gradients, and shadows, so glyph shapes and antialiasing follow `pkg/draw` instead of Skia's hinted glyph rasterizer. `DrawText` name-pattern expansion supports `%width`, `%height`, `%w`, `%h`, and `%%`.
- **Random effects:** `Slice`, `TornEdge`, and `DrawParticles` use a deterministic .NET-compatible `DotNetRandom` when a seed is provided (`apply_effect_seeded` / `apply_effect_full` / `apply_preset_full`) so fixtures are reproducible. Callers with `std.sys.Clock` can pass `.Some(seed_from_nanos(std.sys.Clock.now()))` (used by `image-effects`). Unseeded calls fall back to seed `42` so `pkg/effects` stays free of a `Clock` capability requirement for callers that only need deterministic effects.
- **Gradient and stroke antialiasing:** `DrawBorder`, `RoundedCorners`, `TornEdge`, `WaveEdge`, and `Pixelate` borders use `pkg/draw`'s smooth-edge coverage rather than tiny-skia/Skia's scan converter, so edge pixels can differ slightly.
- **Color matrix precision:** Matches Canary's 4 x 5 float color matrix and `ColorDepth` / `Gamma` tables exactly.

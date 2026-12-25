# pkg/draw

The marks ShareX puts on a picture: shapes, strokes, text, effects and pictures, drawn on an
`image.Image` (straight RGBA8). For the image editor, the region editor, image effects and the
watermark tool. Linux (Fontconfig, HarfBuzz and FreeType) and Windows (Win32 GDI outlines and font enumeration).

## Using it

Dependency: `Dep { name: "draw", ..., allow_ffi: true }`. Provide `std.tasks.PoolTasks` and
`draw.TextSys` at the root.

```blood
let marks: Vec<draw.Mark> = [draw.Mark {
    kind: draw.Kind.Arrow { head: .Classic, curve: .None, rounded: false },
    start: draw.point(20.0, 20.0),
    end: draw.point(200.0, 120.0),
    style: draw.Style { shadow: .Some(draw.Shadow {}) },
}]
let out = draw.render(base, marks.view_of())?      // copy of base with every mark
draw.apply(mut canvas, marks[0])?                  // or one mark onto a picture you own
```

| Need | Call |
| --- | --- |
| Editor | `Mark`, `Kind`, `Style`, `render`, `apply` |
| Kinds | `Rectangle`, `Ellipse`, `Polygon`, `Line`, `Arrow`, `Freehand`, `Text`, `Step`, `Balloon`, `Picture`, `Blur`, `Pixelate`, `Highlight`, `Spotlight`, `Magnify`, `Invert`, `Eraser` |
| Paths | `Path.move_to/line_to/quad_to/cubic_to/arc/close`, `rect_path`, `rounded_rect_path`, `ellipse_path`, `polygon_path`, `line_path`, `freehand_path`, `arrow_figures`, `step_path`, `balloon_path`, `outline_of` |
| Paint | `fill_path`, `stroke_path`, `draw_shadow`, `draw_picture`, `draw_picture_in` |
| Areas (region editor, effects) | `fill_mask`, `Mask.union/intersect`, `paint_mask`, `blur`, `pixelate`, `highlight`, `invert`, `magnify`, `spotlight` |
| Text | `layout(text, font, wrap)`, `Layout.caret(index)`, `Layout.index_at(x, y)` |
| Hit testing | `Path.bounds`, `step_radius`, `step_label` |

Notes for callers:

- Coordinates are image pixels. `rotation` is in degrees about the mark's centre.
- `layout` places the box's top-left at (0, 0). Lines are `1.33 * size` high. A `Text` mark
  starts 8 px plus the outline width inside its rectangle; a `Balloon` 12 px inside its body.
- A `Mask` belongs to the picture size it was made for. One that does not fit draws nothing.
- `Eraser` colours are not blended: `vertical` runs them top to bottom, else left to right.
- In text a tab moves to the next eight-space stop; other control characters draw nothing.
- `Style` defaults to ShareX's: a 4 px red pen, no fill, no shadow. On text, `stroke` is the
  outline (width 0 for none) and `fill` the background.
- `render` draws all spotlights first, as one darkened surround. `apply` darkens per call.
- To redraw while a slider moves, keep a copy of the picture without the dragged mark and
  `apply` only that mark.

## Limits

Pictures up to 64 MP, coordinates within 1e6, 10 000 marks, 100 000 points per mark, 16 KiB of
text, 2 000 lines, blur sigma 200. Over a limit or a number that is not finite gives
`Error.TooMuch` or `Error.BadImage`; no usable font gives `Error.NoFont`.

## Parity with ShareX Canary

Goldens: `fixtures/draw`, checked by `golden_tests.blood`. Of 19 200 pixels:

| Marks | Differ by more than 2 | More than 32 |
| --- | --- | --- |
| rectangle, shadow, blur, pixelate, highlight | 0 | 0 |
| lines, arrows, pen, rounded, ellipse, rotated, spotlight, magnify, balloon, dashed | 4 to 509 | 0 to 13 |
| step, step with tail | 219, 393 | 30, 42 |
| text | 1131 | 392 |

- Edges: this package has its own smooth-edge coverage, Canary uses Skia's. Edge pixels differ.
- Text: Canary hints its glyph outlines and moves each to a whole pixel; this package does
  neither, so letters keep their true shape and spacing and can sit up to 1 px apart. With both
  switched on as a trial, the text golden fell from 392 to 18 pixels over 32.
- Text in a box too low for it starts 8 px down; Canary adds the outline width to that.
- An unknown font falls back to Fontconfig's choice, which may not be the one Canary picks.
- Added here, not in Canary's annotations: underline, `Polygon`, `Invert`.
- Not drawn yet: colour (bitmap) emoji, and so Canary's `Emoji` kind; right-to-left text is
  shaped per font run but not reordered.
- Not in the goldens: eraser, picture, rotated or wrapped text, balloon text.

## Fonts

`draw.font_families()` lists the font families of the computer. Implemented on Linux (`text_linux.c`, Fontconfig) and Windows (`text_win.c`, `EnumFontFamiliesExW`). macOS text backend is not added yet.

On Windows, `text_win.c` uses `CreateFontIndirectW` at a 2048-unit design EM, `GetOutlineTextMetricsW` for metrics, and `GetGlyphOutlineW` (`GGO_NATIVE`) for quadratic/cubic glyph outlines, matching `text_linux.c`'s buffer layout. It shapes per codepoint without HarfBuzz ligatures, kerning, or fallback font switching for missing glyphs.

## Fork patch

None is needed to build. The fork's text engine in `pkg/ui` draws only through a window's glyph
atlas and has no italic, so this package carries its own `text_linux.c` (a second text stack).
The smallest patch that would remove the duplicate: move that file and `TextSys` into
`pkg/ui/linux` as a headless call returning glyph outlines and advances.

## Speed

Release build, 3840 x 2160, Intel i5-10600, best of 9 while the machine was heavily loaded
(load about 23 on 12 threads). Each time includes copying the picture.

| Redraw | ms |
| --- | --- |
| copy only | 2 |
| highlight whole picture | 10 |
| half-transparent 4K picture over it | 12 |
| pixelate whole picture | 19 |
| blur whole picture, sigma 30 | 60 |
| spotlight with blur 30 | 70 |

## Left to do

| Item | Estimate |
| --- | --- |
| Colour emoji | 3 h |
| Right-to-left reordering (FriBidi) | 3 h |
| Full-picture blur under 30 ms (vector column sums) | 2 h |
| Move text into the fork, as above | 2 h |

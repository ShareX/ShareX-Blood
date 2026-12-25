# `pkg/region_pick`

Freezes the screen and lets the user drag a region of it.

- `picker.begin()` reads every display and gives the reason when that fails, or an empty text.
- While `picker.picking()`, the program opens one cover window for each of `picker.count()` displays, calls
  `upload(index, handle)` and `draw(...)` in it, and gives each event to `picker.handle(event)`.
- The outcome is `Nothing`, `Cancelled` or `Picked { picture }`. `end()` gives the screen back.
- A region lies on one display. Esc, a right click or closing a cover cancels.

Used by `ocr`.

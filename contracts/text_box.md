# `pkg/text_box`

A text field with many lines: typing, selection with mouse and keys, copy, cut, paste, undo and redo, wrapping, scrolling.
`pkg/ui` has only a field of one line.

- `MultiLineEditor.new(text)`, `set(text)`, and `value` for the text.
- `fit(width, rows)` before each draw, with the room that the field has.
- `draw(mut v, key, editor, label, hint, palette, |move event| Msg)` draws it and turns input into messages.
- `editor.handle(move event, window_handle)` applies one. `changed` says that the text is new, `error` is text for people.

Used by `qr-code` and `ocr`.

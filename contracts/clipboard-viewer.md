# Clipboard Viewer contract 1

`clipboard-viewer` is a standalone ShareX Blood program that shows what is on the clipboard. It needs no running ShareX.

Reference: ShareX Canary `eeed78a2729cb8668c70b5257b222263434f28da` (`crates/sharex-nsh-app/src/tool_clipboard_viewer.rs`, `tool_windows.rs`, `store.rs`, `crates/sharex-core/src/clipboard*`, ClipboardViewer strings in `sharex-l10n`). Golden values are in `fixtures/clipboard-viewer`.

## Command line

| Command | What it does |
|---|---|
| (none) | Opens the window |
| `list` | Format count, then one line per format: name, tab, detail |
| `show FORMAT` | Detail line, then a preview that is safe to print. An image shows the detail line only |
| `show FORMAT --raw` | Writes the format's bytes to stdout |
| `save FORMAT FILE [--force]` | Writes one format to a file; keeps an existing file unless `--force` |
| `clear` | Empties the real clipboard |
| `--job` | One JSON request on stdin, one JSON response on stdout |
| `--version`, `-V` | `clipboard-viewer 0.1.0 contract 1` |
| `--help`, `-h` | Usage |

`--` ends the options. Canary's four names (`FileDrop`, `UnicodeText`, `HTML Format`, `Bitmap`) match in any letter case; other names match exactly. A closed output pipe is not an error.

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | Failed (clipboard unavailable, file exists, write error, format not read whole) |
| 2 | Wrong usage or bad job request |
| 3 | The clipboard has no such format |

## Job request

At most 65536 bytes. Unknown fields are refused.

| Field | Value |
|---|---|
| `Contract` | `1` |
| `Action` | `List`, `Show`, `Save` or `Clear` |
| `Format` | Needed for `Show` and `Save` |
| `Path` | Needed for `Save` |
| `Overwrite` | Optional for `Save`, default `false` |

## Job response

Every answer has `Contract` and `Ok`.

| Action | Fields |
|---|---|
| `List` | `Action`, `Count` (Canary formats only), `CountText`, `Formats` (all formats; `Main` is true for Canary's four) |
| `Show` | `Action`, `Format`, `Text` (empty for images and binary data) |
| `Save` | `Action`, `Path`, `Bytes` |
| `Clear` | `Action` |

A format is `Name`, `Main`, `Detail`, `Bytes`, `Characters`, `Width`, `Height`, `Truncated`, `Problem`.

A failure is `{"Contract":1,"Ok":false,"Error":{"Code","Message"}}`.

| Code | Exit |
|---|---|
| `bad-request`, `unsupported-contract` | 2 |
| `not-found` | 3 |
| `clipboard-unavailable`, `exists`, `incomplete`, `io-error` | 1 |

## Canary parity

- Formats in this order: `FileDrop`, `UnicodeText`, `HTML Format`, `Bitmap`.
- Count line: `1 format` or `N formats` (no thousands separators).
- Refresh, and Clear (disabled when there is nothing to clear).
- Refresh selects the first format.
- Character count for text, HTML and the newline-joined file list; width x height for images.
- Scrollable text preview with selection; image preview scaled to fit.
- Empty, no preview, select a format and unable to read states.

## New in Blood

- **Other formats:** every other format really present, under its own name, with byte size and a text or hex view. Window selector plumbing such as `TARGETS` is left out. The window shows their number beside the Canary count (`2 formats + 4 other`).
- **Save:** the selected format to a file, in the window and on the command line.
- **Copy as plain text** and **Copy selection**.
- **Live:** the window refreshes when the clipboard changes (switch, on by default) and keeps the selected format.
- Command line and `--job`.
- Dark and Light themes.

## Window

900x640, usable down to 660x420. Title `ShareX - Clipboard Viewer`. Every action has a visible control; nothing is only in a right-click menu.

| Input | Effect |
|---|---|
| Click, Shift+click, drag | Select preview lines; a wrapped line is selected and copied whole |
| `Ctrl+C`, `Ctrl+A`, PageUp, PageDown, Home, End | Act on the preview when it has focus |
| `Ctrl+R`, `F5` | Refresh |
| `Ctrl+S` | Save |
| Up, Down | Previous or next format |

The read-only field below the preview holds the selected line, so part of a line can be selected.

## Safety and privacy

- At most 64 MiB is read from one format and 128 MiB over all formats. At most 128 other formats are listed.
- Images are refused above 67108864 pixels or 16384 on a side.
- Control, direction-override and zero-width characters are shown as visible marks.
- Saved files and `--raw` carry `UnicodeText` and `HTML Format` as UTF-8, converted from whatever the source program offered; bytes that are not valid text become U+FFFD. Canary reads text the same way. `FileDrop` is one path per line. `Bitmap` and other formats keep the bytes read, except that a Windows DIB gets a BMP file header.
- A clipboard that cannot be read is reported as an error (exit 1, `clipboard-unavailable`), never as empty. Empty text and empty HTML are left out, as Canary leaves them.
- HTML is shown as source. Nothing is rendered and nothing is loaded from the network.
- Content goes nowhere unless the user asks: no log, history or temporary file. Saved files are readable by this user only.
- A format that was cut short or could not be read is not saved.
- A failed save leaves an existing file unchanged and no partial new one. Replacing writes a temporary file beside the target and renames it, so the result is readable by this user only, and a symbolic link at the target is replaced rather than followed.

## Known gaps

- On a Linux Wayland session with no data-control protocol (some compositors, such as GNOME's, without XWayland to read through), the clipboard is read with `wl-paste` and `wl-copy` from wl-clipboard. The Live switch is off and disabled there (use Refresh), and without wl-clipboard the clipboard is reported as unavailable.

- Selection in the preview works by whole lines. Long lines wrap between words.
- The preview stops at 20000 lines and says so. Save and `--raw` still write everything read.
- Characters the font lacks, such as emoji, show as boxes in the window.
- The clipboard is read on the window's thread, so a slow clipboard owner can stall it (limit 10 seconds per format).
- A status message stays on screen after a live refresh until the next action.
- On Linux the program file holds no icon.

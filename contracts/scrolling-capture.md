# Scrolling capture contract 1

`scrolling-capture` scrolls an area of the screen and joins the pictures into one long picture. It needs no running ShareX.

Reference: ShareX Canary commit `09326ec48` (`crates/sharex-capture/src/scrolling.rs`, `ScrollingCaptureOptions`) and ShareX GPUI (`crates/sharex-capture/src/scrolling.rs`).

## Processes

- **The window** never captures itself. It starts `scrolling-capture --job` for every capture, hides while that runs, and shows the result. A capture that crashes takes no window with it.
- **The capture process** draws the red frame and the Stop strip, and scrolls and joins on a second thread.
- **Picking an area** is done by the `capture` program next to this one (`--job`, action `PickRegion`). Without it, an area must be given (`missing-tool`).

Every capture and every window listens on a private Unix socket (`capture-<pid>-<time>.sock`, `window-<pid>-<time>.sock`) in `$XDG_RUNTIME_DIR/sharex-blood/scroll/` (fallback `$XDG_CACHE_HOME/sharex-blood/scroll`, then `/tmp/sxb-scroll-<uid>`). The folder has mode `0700`, the sockets `0600`, and other users are refused.

## Started with

| Started with | What it does |
|---|---|
| No arguments | Stops a running capture. Otherwise tells the open window to capture. Otherwise picks an area, captures, and opens the window with the result |
| `--window` | Opens the window without capturing, or brings an open one to the front |
| `--capture` | Captures without the window, saves a PNG file and prints its path |
| `--stop` | Stops the running capture, which keeps what it has. Exit `1` when none runs |
| `--job` | Reads one JSON request on stdin (at most 64 KiB) and writes one JSON answer on stdout |
| `--version`, `-V` | Prints `scrolling-capture 0.1.0 contract 1` |
| `--help`, `-h` | Shows the usage |

Options with `--capture`. They apply to this capture only, the saved ones stay:

| Flag | Meaning |
|---|---|
| `--region X,Y,W,H` | The area in logical desktop points. Without it the area is picked on the screen |
| `--out FILE` | Where to save the picture, `-` for stdout. Default: `Documents/ShareX/Screenshots/<year>-<month>/` |
| `--copy`, `--no-copy` | Also copy the picture. Default: no |
| `--start-delay MS`, `--scroll-delay MS` | `0..=60000` |
| `--method NAME` | `MouseWheel`, `DownArrow` or `PageDown` |
| `--amount N` | Wheel notches or key presses per step, `1..=100` |
| `--top`, `--no-top` | Scroll to the top first |
| `--ignore-bottom`, `--no-ignore-bottom` | Leave out a bar that stays at the bottom edge |
| `--outline`, `--no-outline` | Show the frame around the area |

Exit codes: `0` done, also with a partial picture; `1` failed or cancelled; `2` bad arguments or a bad request. Messages go to stderr.

## The window

| Action | Button | Key |
|---|---|---|
| Capture | `CAPTURE` | `Ctrl`+`N` |
| Save in the screenshots folder | `Save` | `Ctrl`+`S` |
| Save somewhere else | `Save as` | |
| Copy | `Copy` | `Ctrl`+`C` |
| Upload with sibling `uploader` | `Upload` | `Ctrl`+`U` |
| Show the saved file in its folder | `Folder` | |
| Options | `Options` | `Enter` for OK, `Escape` for Cancel |
| Help page | `Help` | |
| Move the picture | drag it, or drag a scroll bar | wheel, `Shift`+wheel (horizontal), arrows, `Page Up`, `Page Down`, `Home`, `End` |
| Zoom (10% to 800%, default 100%) | status bar zoom button resets to 100% | `Ctrl`+wheel up (in), `Ctrl`+wheel down (out), `Ctrl`+`+` / `Ctrl`+`=`, `Ctrl`+`-`, `Ctrl`+`0` |

The picture opens at 100% (one picture pixel per screen pixel) and can be zoomed from 10% to 800% around the pointer with `Ctrl`+wheel (or around the viewport center with keyboard shortcuts). `Upload` saves the picture into the default screenshots folder if it has not been saved yet, then starts the sibling `uploader` (`uploader.exe` on Windows) detached with `<file> --start`. It is disabled when no picture is captured or when `uploader` is missing beside `scrolling-capture`. After a capture the window comes back; on Hyprland a floating window also returns to its old place and size.

The capture itself is ended by the `Stop` strip, by `--stop`, or by starting the program again. The strip is never placed over the area. When there is no free place on any display, it is left out.

## Saved options

`$XDG_DATA_HOME/sharex-blood/scrolling-capture/state.json` (fallback `$HOME/.local/share/sharex-blood/scrolling-capture/state.json`), with the names and defaults of `ScrollingCaptureOptions`:

| Key | Default | Meaning |
|---|---|---|
| `StartDelay` | `300` | Milliseconds before the first picture |
| `AutoScrollTop` | `false` | Press Home first |
| `ScrollDelay` | `300` | Milliseconds after each scroll |
| `ScrollMethod` | `"MouseWheel"` | `MouseWheel`, `DownArrow`, `PageDown`, `ScrollMessage` |
| `ScrollAmount` | `2` | Notches or key presses per step |
| `AutoIgnoreBottomEdge` | `true` | Leave out a fixed bar at the bottom |
| `AutoUpload` | `false` | Save by itself after a capture and start sibling `uploader <file> --start` (keeps the saved file and reports in status if `uploader` is missing) |
| `ShowRegion` | `true` | Red frame around the area |
| `Theme` | `"Dark"` | `Dark` or `Light`; only this program has it |

The options panel allows delays of 100 to 5000 and amounts of 1 to 6, as in ShareX. A file that cannot be read is reported and stays as it is until OK is pressed in Options.

## Jobs

```json
{ "Contract": 1, "Action": "Capture", "X": 100, "Y": 100, "Width": 800, "Height": 600, "File": "/abs/path/page.png" }
```

- `Contract` (`1`) and `Action` (`Capture`, `Open`, `Stop`) are required. Unknown fields are refused.
- Optional for `Capture`: `File` (a full path), `Copy`, the area (`X`, `Y`, `Width`, `Height` together; without it the area is picked), and every saved option above except `AutoUpload` and `Theme`.
- `Open` and `Stop` take no other field.

Answers:

```json
{ "Contract": 1, "Ok": true, "Action": "Capture", "Status": "Successful", "Width": 1175, "Height": 5304, "Frames": 60, "File": "/abs/path/page.png", "Copied": false }
{ "Contract": 1, "Ok": true, "Action": "Open" }
{ "Contract": 1, "Ok": true, "Action": "Stop", "Stopped": 1 }
{ "Contract": 1, "Ok": false, "Error": { "Code": "cancelled", "Message": "Selection cancelled" } }
```

`Status` is `Successful`, `PartiallySuccessful` (a join was guessed, or the size limit was reached) or `Failed` (a picture could not be joined; the file holds what came before it). `Open` is answered as soon as the window is there. `Stopped` is the number of captures that were told to stop.

Error codes:
- Exit `1`: `cancelled`, `busy` (another capture ran and was told to stop), `no-target`, `pick-failed`, `missing-tool`, `unsupported`, `open-failed`, `capture-failed`, `encode-failed`, `copy-failed`, `io-error`
- Exit `2`: `bad-request`, `unsupported-contract`

## How pictures are joined

The rules and numbers are those of Canary: rows are compared without the left and right edges, the longest common part wins, a missing match uses the best one so far (`PartiallySuccessful`), and the page has ended when two pictures in a row are the same twice. The tests build their pages themselves. There are no pictures made by Canary among the fixtures yet.

## Differences from ShareX

- A page that does not move after the first scroll gets one more scroll. Wayland desktops sometimes lose the first one.
- A picture stops growing at 200,000,000 pixels, and a capture ends after 10 failed readings of the screen in a row.
- An area across two displays is cut to the display that holds most of it.
- The mouse pointer is moved to the middle of the area, and stays there.
- The Stop strip and the visible buttons are new.

## Desktops

- **Hyprland, Sway and other wlroots desktops:** tested on Hyprland 0.57 and Sway. Needs `wlr-virtual-pointer`, and `virtual-keyboard` for keys and scrolling to the top (Blood fork patch 17). `Copy` needs `wl-copy`.
- **X11:** wheel and keys go through XTEST. Keys go to the window that has the focus. Not tested.
- **GNOME and KDE on Wayland:** answered with `unsupported`. They need the remote desktop portal, which is not built yet.
- **Windows:** pointer, wheel, and keys go through Win32 `SetCursorPos` and `SendInput` (Blood fork patch 34).
- **macOS:** not supported yet.
- A window placed on a fraction of a screen pixel can be redrawn a little differently after each scroll. Its pictures then cannot be joined, here and in ShareX.

## Not done yet

- `ScrollMessage` is accepted by name and refused as `unsupported`: it exists only on Windows.
- Completion sound.

# toast: floating notification popup window

Standalone Blood binary for ShareX Blood's floating notification popup window: borderless, non-activating corner popup with image thumbnail preview, hover-to-pause countdown, smooth fade-out, click-through shadow margin, and configurable left/right/middle-click + hover toolbar actions.

Behaviour reference: ShareX Canary (`crates/sharex-nsh-app/src/notification.rs`).

## Modes

| Command | What it does |
| --- | --- |
| `toast [options]` | Shows a floating toast window in the chosen screen corner, replacing any currently visible toast. |
| `toast --job [--dry-run]` | Reads one `Contract: 1` JSON request from `stdin`, runs the toast (or computes geometry only with `--dry-run`), and writes one JSON reply to `stdout`. |
| `toast --close` | Dismisses any currently visible ShareX Blood toast window via the `sharex-blood-toast` single-instance channel. |
| `toast --help`, `--version` | `toast 0.1.0 contract 1` |

Exit codes: `0` ok, `1` failed, `2` bad arguments or bad JSON request.

## CLI options

- `--title <text>` — Title text (default `"ShareX"`).
- `--text <text>` / `--body <text>` — Body text (wrapped up to 6 lines in text mode, shown in the hover caption in image mode).
- `--file <path>` — Associated local file path (decoded for thumbnail preview when it is a supported image, and used by file/tool actions).
- `--image <path>` — Optional preview image path overriding `--file` for the thumbnail.
- `--url <url>` — Associated URL (`http://` or `https://`) for `CopyUrl` / `OpenUrl`.
- `--error` — Error styling (red accent border/stripe, action toolbar hidden).
- `--duration <seconds>` / `--duration-ms <ms>` — Visible time before fade (`500..30000` ms, default `4000` ms).
- `--fade <seconds>` / `--fade-ms <ms>` — Smooth fade-out duration (`0..5000` ms, default `1000` ms).
- `--placement <corner>` — Nine-point placement: `TopLeft`, `TopCenter`, `TopRight`, `MiddleLeft`, `MiddleCenter`, `MiddleRight`, `BottomLeft`, `BottomCenter`, `BottomRight` (default `BottomRight`).
- `--width <px>` / `--height <px>` — Maximum card size (`240..520` × `80..600`, default `400×300`).
- `--left-click <action>` / `--right-click <action>` / `--middle-click <action>` — Any Canary `ToastClickAction`: `CloseNotification`, `AnnotateImage`, `CopyImageToClipboard`, `CopyFile`, `CopyFilePath`, `OpenFile`, `OpenFolder`, `OpenUrl`, `CopyUrl`, `Upload`, `PinToScreen`, `DeleteFile`, `None`. Defaults: left `OpenFile`, right `CloseNotification`, middle `OpenFolder`.
  `Upload` starts `uploader FILE --start`, so the file uploads at once. `PinToScreen` starts `pin-to-screen --file FILE`. Programs a toast starts are detached and stay open after the toast closes.
- `--monitor <primary|active|NAME>` — Target display selection (falls back to primary).
- `--tools-folder <dir>` — Optional folder for locating sibling ShareX Blood tools (`image-editor`, `uploader`, `pin-to-screen`).
- `--no-buttons` — Hide the hover action toolbar.
- `--dry-run` — Validate arguments/JSON and compute card geometry without opening a window.

## Job mode (`Contract: 1`)

Request on `stdin`:

```json
{
  "Contract": 1,
  "Title": "Screenshot saved",
  "Text": "2026-12-25_07-30-00.png",
  "FilePath": "/path/to/shot.png",
  "Url": "https://img.fish/example.png",
  "IsError": false,
  "DurationSeconds": 4,
  "FadeDurationSeconds": 1,
  "Placement": "BottomRight",
  "LeftClickAction": "OpenFile",
  "RightClickAction": "CloseNotification",
  "MiddleClickAction": "OpenFolder",
  "ShowButtons": true,
  "DryRun": false
}
```

Reply on `stdout`:

```json
{"Contract":1,"Ok":true,"Outcome":"timeout","Width":400,"Height":225}
```

`Outcome` is one of `timeout`, `dismissed`, `replaced`, `action`, or `dry-run`. When `Outcome` is `action` or `dismissed`, `"Action"` names the executed `ToastClickAction`. Errors return `{"Contract":1,"Ok":false,"Error":{"Code":"...","Message":"..."}}` with `bad-request`, `unsupported-contract`, `open-failed`, or `io-error`.

## Behaviour & Canary parity

- **Non-activating floating surface:** Opens as a borderless `FloatingPanel { focus: .NonActivating }` on the Wayland `Top` layer (or floating topmost window on X11/Windows/macOS) with `keyboard: .None` so it never steals focus from the active application.
- **Click-through shadow margin:** `set_overlay_hits` restricts pointer hits to the card rect so the 14 pt shadow margin passes clicks through.
- **Hover-to-pause & smooth fade:** Hovering over the card pauses the countdown and resets any in-progress fade back to 100% opacity; leaving resumes fade-out at 60 fps (`16 ms` ticks).
- **150 ms press guard:** Mouse clicks within 150 ms of appearing are ignored so clicks meant for the window underneath do not misfire.
- **Single-toast replacement:** Starting a new `toast` sends `--close` over the dedicated `sharex-blood-toast` `pkg/instance` channel before opening, so toasts replace cleanly instead of stacking.
- **Orchestrated by `sharex`:** `sharex` spawns sibling `toast` on capture/upload/error notifications using `ToastDurationSeconds`, `ToastFadeDurationSeconds`, `ToastPlacement`, and `ToastLeftClickAction` from `state.json`, falling back to `ui.notify_desktop` / `notify-send` if `toast` is not present.

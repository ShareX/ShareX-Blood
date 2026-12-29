# about: interactive About Window & Three Hero Effects

Standalone Blood binary for ShareX Blood's interactive About Window. On each open it randomly picks one of three Overview hero effects without repeating the previous one (`--effect heart|liquid|takeover` overrides for previews and tests), sharing the same header, tabs, theme switcher, Versions card, Links row, Suite Map (37 standalone binaries), Credits, and GPL-3.0-or-later license viewer.

## Modes

| Command | What it does |
| --- | --- |
| `about [options]` | Opens the interactive About ShareX Blood window (`--theme dark|light`, `--tab overview|suite|credits`, `--effect heart|liquid|takeover`, `--tools-folder <dir>`, `--reduced-motion`, `--replay-intro`, `--size WxH`). |
| `about --info [--tools-folder <dir>]` | Prints the plain-text System & Build Info diagnostics report to `stdout` without opening a window. |
| `about --job` | Reads one `Contract: 1` JSON request on `stdin` and writes structured JSON to `stdout`. |
| `about --help`, `--version` | `about 0.5.1 contract 1` |

Exit codes: `0` ok, `1` failed, `2` bad arguments or bad JSON request.

## Job mode (`Contract: 1`)

Request on `stdin`:

```json
{ "Contract": 1, "Action": "Info", "ToolsFolder": "" }
```

`Action` is `"Info"` (or `"Suite"`) to return the build/suite JSON without opening a window, or `"Open"` (with optional `"Theme": "dark"|"light"`, `"Tab": "overview"|"suite"|"credits"`) to open the window and return the suite JSON on close.

Reply on `stdout`:

```json
{
  "Contract": 1,
  "Ok": true,
  "Version": "0.5.1",
  "BloodVersion": "0.0.25+sharex.2",
  "BloodCommit": "6d06fcc0",
  "Toolchain": "0.0.25+sharex.2 (6d06fcc0, 30 fork patches)",
  "Platform": "Linux",
  "License": "GPL-3.0-or-later",
  "Executable": "/path/to/about",
  "ToolsFolder": "",
  "TotalBinaries": 37,
  "InstalledBinaries": 29,
  "Suite": [ { "Id": "sharex", "Title": "ShareX", "Ring": "Core Shell", "Installed": true } ]
}
```

## Interactive features (new in ShareX Blood)

- **Three rotating hero effects:** On each open, `about` chooses randomly between **Living Heart** (`core/vessel.blood`), **Real Liquid** (`core/liquid.blood` + `core/liquid_paint.blood`), and **Blood Takeover** (`core/takeover.blood`), never repeating the last random pick saved in `sharex-blood/about/last-effect` under `XDG_DATA_HOME`, `LOCALAPPDATA`, or `~/.local/share`. Missing, unreadable, or unwritable state never stops About from opening. `--effect heart|liquid|takeover` overrides selection for previews and tests without overwriting the saved last random choice.
- **Living Heart:** The real ShareX Blood logo (`pkg/app_assets`, with launcher fallback in staged slots) beats with a double-peak cardiac cycle at the centre of the Overview hero. Curved veins connect it to all 37 suite tools across three rings (Core Shell, Capture & Media, Tools & Utilities). Installed tools fill with crimson blood and glow; missing tools remain empty outlines. Hovering lights a vein back to the heart; clicking the logo triggers shockwave rings and splash droplets; a skippable 2-second smooth blood entrance plays on open.
- **Real Liquid:** Interactive wave tank whose fill reflects the installed binary count, with a floating ShareX Blood logo that responds to pointer movement, click splashes, and click-to-melt droplets that re-form.
- **Blood Takeover:** A 3.65-second skippable opening where smooth asymmetric blood drips pour over the complete About page, hold, and drain to reveal the calm resting logo, title, version rows, and links. Offers a visible **Replay** button and uses zero CPU once settled.
- **Skip, Replay, motion, and memory:** Only the chosen effect allocates state or textures. All openings arm only on Overview, skip on any click or key (consuming repeats, text, and release so shortcuts do not leak), and pause when unfocused or off Overview. `--reduced-motion` shows a still view with no opening sequence or continuous motion.
- **Suite Map (`N/37`):** Live binary scanner grouped by ring with keyboard navigation, `blood-icons` artwork, missing dashed borders, and one-click launch.
- **Updates row (`update-status.json`):** Reads `update-status.json` from the settings folder (decoding `kind`, `target_version`, `message`, `release_url`, `can_retry`, `restart_ready`, and `staging_error`) without linking `pkg/updater`'s network libraries.
  - **Self-pending / stale suppression:** Uses a local SemVer 2.0.0 `is_newer_version` helper matching `pkg/slots/version.blood` (optional leading `v`/`V`, pre-release ordering, non-semver fallback). Sets `restart_ready = true` only when the JSON `restart_ready` flag is `true` **and** `target_version` is strictly newer than `APP_VERSION` (suppressing false **Restart to Update...** prompts during the first 5 seconds after booting a new slot). Stale `available` statuses whose non-empty `target_version` is not newer than `APP_VERSION` are likewise suppressed to `Up to date`.
  - **Clickable `Restart to Update...` button:** When `restart_ready` is true, renders a primary **Restart to Update...** button (plus **Release** when an `https://` `release_url` is present). Clicking it (guarded against duplicate clicks):
    1. First invokes the co-located `sharex --folder <settings_folder> --restart-to-update` (direct exec, no shell, no `PATH` lookup, 3-second timeout). If it exits `0`, `about` exits cleanly so the old slot is released.
    2. If `sharex` is not running or cannot be executed, resolves `<sharex-launcher>` strictly from `SHAREX_LAUNCHER_PATH` (when full/absolute and a regular file) or sibling/parent `sharex-launcher` (`sharex-launcher.exe` on Windows) relative to `about`'s executable directory — **never** `PATH` lookup and **never** a shell — spawns it detached (passing `--folder <settings_folder>` when set), and exits cleanly.
    3. If neither succeeds, re-enables the button and displays an error status.
  - **Staging failure fallback + Retry:** When `kind` is `"available"` and `staging_error` is non-empty, defensively sanitizes `staging_error` (strips control/bidi/invisible characters, collapses whitespace, caps at 300 scalars), displays `"v<target> available (manual download needed)"` with a wrapped `Reason: <staging_error>` sub-row inside the Versions card, and offers **Retry** (`--update-worker --force-retry`) plus **Release** (`https://` validated).
  - **Notify-only available:** When `kind` is `"available"` and `staging_error` is empty (notify-only or `DisableSelfUpdate`), displays `"v<target> available"`, **Release** (`https://` validated), and **Check** (without `--force-retry`).
- **One-click diagnostics:** **Copy all system info** and per-row **Copy** buttons copy version, platform, Blood toolchain, installed binary count, and executable path to the clipboard.
- **Hooked into `sharex`:** Reachable from the `sharex` title bar (**About**), left sidebar (**About ShareX**), and System Tray menu (**About ShareX...**), inheriting the active Dark/Light theme and `ToolsFolder`.

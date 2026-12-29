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
  "BloodVersion": "0.0.25+sharex.1",
  "BloodCommit": "25bc0c99",
  "Toolchain": "0.0.25+sharex.1 (25bc0c99, 29 fork patches)",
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
- **One-click diagnostics:** **Copy all system info** and per-row **Copy** buttons copy version, platform, Blood toolchain, installed binary count, and executable path to the clipboard.
- **Hooked into `sharex`:** Reachable from the `sharex` title bar (**About**), left sidebar (**About ShareX**), and System Tray menu (**About ShareX...**), inheriting the active Dark/Light theme and `ToolsFolder`.

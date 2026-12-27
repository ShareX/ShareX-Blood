# about: interactive About Window & Living Heart

Standalone Blood binary for ShareX Blood's interactive About Window: live **Living Heart** visualizer showing the real ShareX Blood logo beating at the centre with curved veins to all 37 standalone binaries, a 2-second skippable blood entrance, live sibling binary health inspector with one-click launch, system diagnostics copy, links, credits, and GPL-3.0-or-later license viewer.

## Modes

| Command | What it does |
| --- | --- |
| `about [options]` | Opens the interactive About ShareX Blood window (`--theme dark|light`, `--tab overview|suite|credits`, `--tools-folder <dir>`, `--reduced-motion`, `--replay-intro`, `--size WxH`). |
| `about --info [--tools-folder <dir>]` | Prints the plain-text System & Build Info diagnostics report to `stdout` without opening a window. |
| `about --job` | Reads one `Contract: 1` JSON request on `stdin` and writes structured JSON to `stdout`. |
| `about --help`, `--version` | `about 0.4.0 contract 1` |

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
  "Version": "0.4.0",
  "BloodVersion": "0.0.23+sharex.1",
  "BloodCommit": "8b164856",
  "Toolchain": "0.0.23+sharex.1 (8b164856, 32 fork patches)",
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

- **Living Heart:** The real ShareX Blood logo (`pkg/app_assets`) beats with a double-peak cardiac cycle at the centre of the Overview hero. Curved veins connect it to all 37 suite tools across three rings (Core Shell, Capture & Media, Tools & Utilities). Each beat pushes visible crimson pulses outward along the installed veins.
- **Real install state:** Installed tools fill with crimson blood and glow; missing tools remain empty outlines, driven strictly by the live sibling binary scan.
- **Hover and click interactions:** Hovering a tool lights its vein back to the heart with an inward pulse and shows its name, ring, status badge, and role. Clicking an installed interactive tool launches it; clicking a missing tool shakes its node and shows missing feedback. Clicking the logo triggers expanding shockwave rings, splash droplets, a strong vein surge, and cycles suite mottos in the footer.
- **Blood entrance:** On open, blood pours down the window and drains away over about 2 seconds to reveal the logo. Plays once per open; any click or key skips straight to the resting heart.
- **Motion and power:** Targets ~60 fps while visible and focused on Overview, pauses when unfocused or on another tab, and honours `--reduced-motion` with a finished still view (no entrance and no loop).
- **Suite Map (`N/37`):** Live binary scanner grouped by ring with keyboard navigation, `blood-icons` artwork, missing dashed borders, and one-click launch.
- **One-click diagnostics:** **Copy all system info** and per-row **Copy** buttons copy version, platform, Blood toolchain, installed binary count, and executable path to the clipboard.
- **Hooked into `sharex`:** Reachable from the `sharex` title bar (**About**), left sidebar (**About ShareX**), and System Tray menu (**About ShareX...**), inheriting the active Dark/Light theme and `ToolsFolder`.

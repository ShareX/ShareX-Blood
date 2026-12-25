# about: interactive About Window & Suite Constellation

Standalone Blood binary for ShareX Blood's interactive About Window: live 60 fps **Blood Constellation** visualizing all 37 standalone binaries orbiting the pulsing ShareX Blood core, live sibling binary health inspector with one-click launch, system diagnostics copy, links, credits, and GPL-3.0-or-later license viewer.

## Modes

| Command | What it does |
| --- | --- |
| `about [options]` | Opens the interactive About ShareX Blood window (`--theme dark|light`, `--tab overview|suite|credits`, `--tools-folder <dir>`). |
| `about --info [--tools-folder <dir>]` | Prints the plain-text System & Build Info diagnostics report to `stdout` without opening a window. |
| `about --job` | Reads one `Contract: 1` JSON request on `stdin` and writes structured JSON to `stdout`. |
| `about --help`, `--version` | `about 0.1.0 contract 1` |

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
  "Version": "0.1.0",
  "Toolchain": "0.0.22+sharex (30 fork patches)",
  "Platform": "Linux",
  "License": "GPL-3.0-or-later",
  "TotalBinaries": 37,
  "InstalledBinaries": 37,
  "Suite": [ { "Id": "sharex", "Title": "ShareX", "Ring": "Core Shell", "Installed": true } ]
}
```

## Interactive features (new in ShareX Blood)

- **Live Blood Constellation:** 37 standalone binaries orbit the pulsing ShareX Blood core in 3 concentric rings (Core Shell, Capture & Media, Tools & Utilities). Hovering draws a glowing tether beam and updates the live Inspector HUD; clicking the core sends an expanding Blood Pulse shockwave and cycles architecture mottos; clicking any installed star launches that standalone binary directly.
- **Suite Map (`N/37`):** Live binary scanner with ring filter chips, `READY` / `MISSING` status badges, and one-click Launch buttons.
- **One-click diagnostics:** **Copy System Info** copies version, platform, Blood toolchain, installed binary count, and executable path to the clipboard.
- **Hooked into `sharex`:** Reachable from the `sharex` title bar (**About**), left sidebar (**About ShareX**), and System Tray menu (**About ShareX...**), inheriting the active Dark/Light theme and `ToolsFolder`.

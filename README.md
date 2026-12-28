<p align="center">
  <img src="docs/assets/ShareX_Logo.png" alt="ShareX Blood" width="128" />
</p>

# ShareX Blood

[![BloodPkg](https://bloodpkg.org/badge/sharex/sharex-blood.svg)](https://bloodpkg.org/pkg/sharex/sharex-blood/)

**More experimental than Canary.**

ShareX Blood is ShareX rewritten one standalone binary at a time in
[Blood](https://github.com/anomalyco/blood), the pre-alpha systems language from
Anomaly. Not a port of the whole app. Not a fork of Canary. A fresh repository
where each ShareX tool becomes its own small, sharp binary that ShareX can call,
test, replace and ship independently.

Stable is for everyone. Canary is the bleeding edge. Blood is what happens when
we take that literally.

## Tools

Every tool launches by itself with its own native Blood Sheet window (Obsidian
dark and Parchment light themes) with no ShareX running, and also speaks a
versioned CLI and `--job` stdin JSON contract for multi-process orchestration.

| Tool | Binary | Contract | Highlights |
| --- | --- | --- | --- |
| [Folder Indexer](#folder-indexer) | [`binaries/folder-indexer`](binaries/folder-indexer) | [`contracts/folder-indexer.md`](contracts/folder-indexer.md) | Folder walk to HTML, text, XML or JSON with live HTML preview |
| [Hash Checker](#hash-checker) | [`binaries/hash-checker`](binaries/hash-checker) | [`contracts/hash-checker.md`](contracts/hash-checker.md) | CRC-32, MD5, SHA-1, SHA-256, SHA-384 and SHA-512 for files and text |
| [QR Code](#qr-code) | [`binaries/qr-code`](binaries/qr-code) | [`contracts/qr-code.md`](contracts/qr-code.md) | QR code maker with live preview, plus a scanner for 19 barcode formats |
| [Metadata](#metadata) | [`binaries/metadata`](binaries/metadata) | [`contracts/metadata.md`](contracts/metadata.md) | Inspect, search and safely strip EXIF, XMP, IPTC and ICC tags |
| [Monitor Test](#monitor-test) | [`binaries/monitor-test`](binaries/monitor-test) | [`contracts/monitor-test.md`](contracts/monitor-test.md) | Five display calibration patterns plus multi-monitor Display Diagnostics |
| [Network Monitor](#network-monitor) | [`binaries/network-monitor`](binaries/network-monitor) | [`contracts/network-monitor.md`](contracts/network-monitor.md) | Live ICMP latency chart, availability stats and disconnect log |
| [History](#history) | [`binaries/history`](binaries/history) | [`contracts/history.md`](contracts/history.md) | SQLite capture history browser, image grid and activity stats |
| [Color Picker](#color-picker) | [`binaries/color-picker`](binaries/color-picker) | [`contracts/color-picker.md`](contracts/color-picker.md) | Screen color picking with a magnifier, OKLCH, contrast fixes and palettes |
| [Clipboard Viewer](#clipboard-viewer) | [`binaries/clipboard-viewer`](binaries/clipboard-viewer) | [`contracts/clipboard-viewer.md`](contracts/clipboard-viewer.md) | Every clipboard format as text, image, file list or hex, with save and live refresh |
| Capture (first milestone) | [`binaries/capture`](binaries/capture) | [`contracts/capture.md`](contracts/capture.md) | Region capture on a frozen screen: rectangle, ellipse, freehand, window snapping and magnifier |
| [Scrolling Capture](#scrolling-capture) | [`binaries/scrolling-capture`](binaries/scrolling-capture) | [`contracts/scrolling-capture.md`](contracts/scrolling-capture.md) | Scrolls an area and joins it into one long picture |
| [ShareX Launcher](#sharex-launcher) | [`binaries/sharex-launcher`](binaries/sharex-launcher) | [`contracts/sharex-launcher.md`](contracts/sharex-launcher.md) | Checks, starts, updates and rolls back ShareX (no window) |
| [ShareX Trigger](#sharex-trigger) | [`binaries/sharex-trigger`](binaries/sharex-trigger) | [`contracts/sharex-trigger.md`](contracts/sharex-trigger.md) | Sends a capture job, task, workflow or file to a running ShareX (no window) |
| [ShareX Native Messaging Host](#sharex-native-messaging-host) | [`binaries/sharex-native-messaging-host`](binaries/sharex-native-messaging-host) | [`contracts/sharex-native-messaging-host.md`](contracts/sharex-native-messaging-host.md) | Takes images and links from the browser extension to ShareX (no window) |

### Folder Indexer

Walks a folder tree and outputs HTML (with built-in Blood Sheet or classic
ShareX CSS), plain text, XML or JSON indexes matching ShareX Canary byte for
byte. Includes a three-pane interactive window with live tree browsing and
native HTML preview.

![Folder Indexer in Dark theme showing folder tree and live Blood Sheet HTML preview](docs/assets/screenshots/folder-indexer.png)

### Hash Checker

Computes and compares CRC-32, MD5, SHA-1, SHA-256, SHA-384 and SHA-512 digests
for single files, two-file comparisons or text, with live progress and instant
target-hash verification.

![Hash Checker in Light theme showing a computed SHA-256 digest](docs/assets/screenshots/hash-checker.png)

### QR Code

Turns links and UTF-8 text into crisp QR codes with a live preview, saved as
PNG, JPEG, BMP or SVG or copied as an image. Scans image files, the whole screen
or a region of it for QR codes and barcodes: 19 formats, including Data Matrix,
Aztec, PDF417, MaxiCode, EAN, UPC and Code 128.

![QR Code in Light theme previewing an encoded ShareX URL](docs/assets/screenshots/qr-code.png)

### Metadata

Reads and filters EXIF, XMP, IPTC, ICC and container metadata from images, with
one-click copy and safe metadata stripping.

![Metadata in Dark theme inspecting EXIF tags from a JPEG file](docs/assets/screenshots/metadata.png)

### Monitor Test

Provides five fullscreen calibration modes (Grayscale, RGB, Gradient, Pattern
and Motion) alongside a Display Diagnostics view that maps attached monitors,
primary screen bounds, scaling and reserved taskbar areas.

![Monitor Test in Dark theme displaying the horizontal line pattern mode](docs/assets/screenshots/monitor-test.png)

![Monitor Test Display Diagnostics on Windows ARM64 showing dual-monitor layout and display report](docs/assets/screenshots/monitor-test-diagnostics.png)

### Network Monitor

Continuously probes connectivity over ICMP with preset targets (Automatic,
Cloudflare, Google DNS, Quad9), configurable check intervals, a live latency
history chart and a timestamped connection event log.

![Network Monitor in Light theme showing live latency chart, availability and connection events](docs/assets/screenshots/network-monitor.png)

### History

Browses ShareX's SQLite `History.db` directly with instant search, filters,
multi-select, and inline image and text previews. One History shows every item as
a list or a thumbnail grid, and a Stats view adds activity heatmaps and PNG export.

![History in Dark theme showing the thumbnail grid with the preview pane](docs/assets/screenshots/history.png)

![History Stats in Dark theme showing 26-week activity heatmap, time-of-day chart and top destinations](docs/assets/screenshots/history-stats.png)

### Color Picker

Picks a color from the screen with a magnifier and keyboard nudging, or from
ShareX's six color modes plus a new OKLCH mode. Checks WCAG contrast and finds
the nearest shade that passes, builds harmonies, and saves palettes that export
to CSS, JSON or GIMP. Screen picking works on Linux for now.

![Color Picker in Dark theme showing OKLCH harmonies for a royal blue](docs/assets/screenshots/color-picker.png)

### Clipboard Viewer

Shows what is on the clipboard, format by format: text, HTML source, images, file
lists and everything else a program put there. Saves any format to a file, copies
plain text or selected lines, and refreshes when the clipboard changes.

![Clipboard Viewer in Dark theme showing a text preview with wrapped lines](docs/assets/screenshots/clipboard-viewer.png)

### Scrolling Capture

Pick an area, and it scrolls the page to the end and joins everything into one
long picture. A frame shows what is captured and a Stop button keeps what is
there so far. Works with the mouse wheel, the Down key or Page Down. For now it
runs on Hyprland, Sway and similar Linux desktops, and picking an area needs
`capture` next to it.

### ShareX Launcher

The small program that starts ShareX. It checks the installed version's SHA-256
digest, runs it, switches to a waiting update after a clean exit, and goes back
to the previous version when the new one fails twice. Like Canary's launcher it
has no window and passes every argument on to ShareX, so `--job` does not apply;
`--sharex-launcher-info` prints its status as JSON. On Windows it does not start
ShareX yet, because signature checks are still missing.

### ShareX Trigger

The small program that shortcuts and scripts call, such as `sharex-trigger region`.
It passes the job, task, workflow or file to the ShareX that is already running,
waits for the answer and exits with a matching code. It has no window and never
starts ShareX. On Windows it stops with an error, because Blood cannot reach
ShareX's channel there yet.

### ShareX Native Messaging Host

What the ShareX browser extension talks to. It receives one message from Chrome,
Chromium, Brave, Edge or Firefox, saves it in a file only you can read, and
starts ShareX with it. `--register chrome` tells the browser where the program
is, `--unregister chrome` removes that again. It has no window. Registering does
not work on Windows yet, and Blood's own `sharex` cannot take these messages yet.

## The goal

Rewrite ShareX in individual binaries, easiest and most self-contained first,
until the whole application is Blood:

1. **Indexer** first: the folder indexer. Pure folder walk in, HTML, text, XML
   or JSON index out, golden-tested byte for byte against ShareX Canary, plus
   its own Blood Sheet window.
2. Then the other tools, one binary each: hash checker, QR, metadata, monitor
   test, network monitor, history, color picker, image tools, OCR, and onward.
3. Each binary gets its own visible-action user interface in Blood's `ui`
   library. No hidden right-click menus: overflow buttons, selection
   toolbars, command palette, keyboard first.
4. Eventually the main application itself, when Blood is ready for capture,
   hotkeys, tray and uploaders on every platform ShareX supports.

If Blood dies, one binary dies. If Blood wins, ShareX migrates tool by tool
with no big-bang rewrite and no flag day.

## How it works

- **One binary per tool** under `binaries/`, each with a versioned contract:
  settings in as JSON on stdin, result out on stdout, exit code for errors,
  `--version` for capability checks.
- **Golden tests** under `fixtures/`: expected output captured from
  [ShareX Canary](https://github.com/ShareX/ShareX-Canary), the reference
  implementation, with the source commit named. A Blood binary is done when
  its output matches.
- **Grow together with Blood.** We carry the smallest patched fork of the
  language at [ShareX/blood](https://github.com/ShareX/blood), pin an exact
  commit, record every patch in its `PATCHES.md`, and offer each fix back
  upstream as an issue with the patch linked. When Blood ships the fix, the
  patch drops. Fix the framework, not only around it.
- **Honest status.** Blood is early pre-alpha: no backward compatibility
  before 1.0, ownership checker gaps, unaudited cryptography and TLS, Windows
  support experimental. That is why this repository exists separately from
  Canary, and why nothing here is for production use yet.

## Layout

```
binaries/    one standalone Blood binary per ShareX tool
pkg/         shared Blood libraries (blood_sheet, collation, history)
contracts/   versioned stdin/stdout contract per binary
fixtures/    golden input/output captured from ShareX Canary
docs/        guides (theme.md, porting.md, releases.md) and assets/screenshots
```

## Licence

GPL-3.0, same as ShareX. Blood itself is MIT licensed by Anomaly.

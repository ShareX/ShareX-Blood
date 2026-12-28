# Changelog

All notable changes to ShareX Blood are documented in this file.

## Unreleased

### Added

- **OCR on-demand model downloads (no bundled models):** OCR models are no longer bundled in packages. Without the basic PP-OCRv6 small models (~31 MB together), the OCR window says so and offers **Download and retry (31 MB)**, then reads the same picture automatically. The window also includes **Retry scan in** (12 common languages plus 22 more under **More**) with **Download and retry** for Cyrillic (~8 MB) and Korean (~13.5 MB), progress with **Cancel**, a failed state with retry, and a confirmation prompt before replacing edited text. Every model is pinned to an official PaddlePaddle Hugging Face commit revision, verified by exact size and SHA-256 checksum, installed safely into the per-user `Models` folder under an inter-process lock, and never downloaded automatically from `ocr --job` or the command line. Existing models and `SHAREX_OCR_MODELS` continue to work offline.
- **OCR scan animation:** While the OCR window reads a picture, a glowing blood scan sweeps over it, then uncovers the found text boxes from top to bottom. The result is never delayed, and reduced motion shows a still picture instead.
- **Windows A/B launcher and slot layout:** Windows installer and portable packages now ship `sharex-launcher.exe` as root `sharex.exe` with native Windows security checks (DLL search restrictions, reparse-point and DACL checks, pinned SHA-256 verification, and Authenticode publisher continuity) and adopt `app\` into A/B slots with automatic rollback after two failed starts. Windows still updates manually for now; automatic download and staging are planned in a follow-up.
- **Online A/B updater on Linux:** ShareX Blood now checks GitHub Releases 15 seconds after startup, every 5 hours, and on demand from **Settings** or **About**. On Linux user installs it downloads the update over HTTPS in the background, checks its size and SHA-256 checksum, unpacks it safely into the inactive A/B slot, and shows **Restart to update** in the title bar and top of the tray menu with no popups. System packages (`.deb`, `.rpm`, Flatpak, Snap) only show a release link. If a new version fails twice before opening cleanly, ShareX automatically returns to the previous version.
- **Update controls and status:** Added auto-check, disable, channel (`Stable` / `Pre-release`), proxy, and **Retry** controls in **Settings**, plus an **Updates** row with **Check** / **Retry** and **Release** in **About**. Respects GitHub's rate-limit cooldown.

### Changed

- **Release asset names:** Starting with the next release, all packaged downloads use the `ShareX-Blood-<version>-<os>-<arch>` prefix instead of `ShareX-<version>-...` so they cannot be confused with other ShareX editions. The release manifest stays `sharex-release.json`, and installed app names, folders, and executables are unchanged.
- **Default Linux updater folder:** Moved to `sharex-blood/updater` (under `$XDG_DATA_HOME` or `~/.local/share`) while preserving any explicitly configured root and leaving legacy shared `sharex/updater` untouched.

## [ShareX 0.4.1](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.4.1) - 2026-12-27

Fixed the missing ShareX logo in the About window on Windows and macOS. The affected packages showed a plain ring instead.

### Fixed

- Windows installers, Windows portable ZIPs and macOS app bundles now include `sharex.png`. Packaging stops if the logo is missing.

### Known limits & platform notes

- Windows, Linux and macOS packages are available for x64 and arm64. The downloads are unsigned.
- Automated packaging checks verify that the logo file is present. The About window was not visually verified on macOS.

## [ShareX 0.4.0](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.4.0) - 2026-12-27

The first full release of **ShareX Blood**. It brings a new Statistics page, a redesigned About window, and automatic borders and effects on your captures. All **37 standalone binaries** ship together for Windows, Linux, and macOS on `x64` and `arm64`.

### Highlights

- **Statistics:** See your capture history as liquid-filled charts, a treemap, and an activity heatmap, and export the filtered view as a PNG.
- **New About window:** Opens with one of three animated effects (**Living Heart**, **Real Liquid**, or **Blood Takeover**) and includes a map of every tool in the suite.
- **Effects on every capture:** A new after-capture step can apply your selected Image Effects preset automatically. It is off by default.
- **New look:** The main window, Tools Hub, and About now share one icon set, and new text watermarks are blood red.

### Added

- **Statistics shortcuts:** Open Statistics from the sidebar, the tray menu, or the Tools Hub.
- **About window effects:** A different effect plays each time you open About. Click or press any key to skip it, use **Replay** to watch it again, or choose one with `--effect heart|liquid|takeover`. In Real Liquid, clicking the logo melts it into droplets. `--reduced-motion` shows the finished page straight away.
- **Apply Image Effects after capture:** Turn it on in the after-capture steps. Files picked up by watch folders are left untouched.
- **BloodLineBorder preset:** Image Effects now starts with this border preset when you have no saved presets.

### Changed

- **Statistics name:** The **Stats** tab in History is now called **Statistics**.
- **Text watermark:** The default is now a glossy crimson badge with warm white text. Saved presets are not changed.
- **Blood toolchain:** Updated to Blood `0.0.23`.

### Fixed

- **Linux tray icon:** The tray now shows the ShareX Blood logo.
- **Imported presets:** Image Effects remembers which preset is selected after you import one.
- **About on Linux:** Arrow keys, Tab, Enter, and Space now work, and the tool map scrolls in small windows.

### Known limits & platform notes

- **Not on macOS yet:** Screen capture and scrolling capture are not supported on macOS.
- **Scrolling Capture on GNOME and KDE Wayland:** Not supported yet. It works on Windows and on Hyprland and Sway.
- **ShareX Trigger on Windows:** `sharex-trigger` cannot reach a running ShareX yet and stops with an error.
- **OCR and Background Remover models:** ONNX Runtime is included in all packages, but the model files are not.
- **What was tested:** The new features were tested on Linux `x64`. All six platform packages are built in CI, where every program is checked to start and report its version.
- **Pre-alpha Blood toolchain:** Blood itself is still pre-alpha, and its TLS and crypto packages have not had an independent audit.
- **Upload destinations:** Only `img.fish` and Amazon S3 are built. Settings for other destinations are kept untouched.
- **Unsigned binaries:** The Windows and macOS downloads are not signed by a trusted publisher, so your operating system may show a warning.

## [ShareX 0.3.1](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.3.1) - 2026-12-26

A major feature and Windows reliability release of **ShareX Blood**. Screen Recording and Scrolling Capture now work on Windows, Scrolling Capture adds upload and smooth zoom controls, and Uploader can now upload straight from your clipboard. All **37 standalone binaries** ship together for Windows, Linux, and macOS on `x64` and `arm64`.

### Highlights

- **Windows Screen Recording and Scrolling Capture:** Screen Recorder now ships bundled FFmpeg (`ffmpeg.exe` and `ffplay.exe`) on Windows with DPI-aware region capture and IPC controls, and Scrolling Capture now scrolls and stitches Windows apps natively via Blood `0.0.22+sharex.7`.
- **Upload and zoom in Scrolling Capture:** Upload stitched captures directly from the toolbar (`Ctrl+U`) or automatically after capture (**Auto upload**), and zoom smoothly from 10% to 800% around the pointer with `Ctrl + scroll up` / `Ctrl + scroll down` or `Ctrl++` / `Ctrl+-` / `Ctrl+0`.
- **Upload from Clipboard:** Upload images, copied files, or text directly from the system clipboard in Uploader (**Upload clipboard** button or `Ctrl+Shift+V`), from the CLI (`uploader clipboard` / `uploader --clipboard`), or via ShareX's **Clipboard Upload** workflow.
- **Automatic FFmpeg setup and smoother handoffs:** Screen Recorder, Video Editor, Audio Editor, Video Tools, and ShareX can now set up FFmpeg automatically in the background on systems without a bundled copy, alongside broad fixes for cross-tool handoffs, History copy/upload, and Toast actions.

### Added

- **Scrolling Capture upload and zoom:** Added a toolbar **Upload** button (`Ctrl+U`), wired **Auto upload** to launch `uploader` right after saving, and added pointer-anchored zoom (10% to 800%, `Ctrl + scroll up` to zoom in, `Ctrl + scroll down` to zoom out, `Ctrl++` / `Ctrl+-` / `Ctrl+0`, and a clickable zoom-reset button in the status bar).
- **Uploader clipboard support:** Added an **Upload clipboard** button (`Ctrl+Shift+V`), `--clipboard` GUI launch flag, `uploader clipboard` CLI mode, `--job` `UploadClipboard` action, and ShareX `ClipboardUpload` routing. Detects clipboard content in priority order (image, copied files, then text) and records uploads in `History.db`.
- **History Copy Image button:** Added a **Copy Image** action directly in History, backed by fixed Windows image clipboard support (`Blood 0.0.22+sharex.6`).
- **Automatic FFmpeg setup:** Added background FFmpeg setup (`--setup-ffmpeg`) across ShareX, Screen Recorder, Video Editor, Audio Editor, and Video Tools, and bundled `ffplay.exe` alongside `ffmpeg.exe` in Windows packages.

### Fixed

- **Windows Screen Recording and executable resources:** Fixed Windows recording start/stop IPC, real-pixel DPI scaling, FFmpeg recording duration reporting, and embedded the ShareX icon, version metadata, and manifest into every Windows executable.
- **Windows Scrolling Capture:** Replaced the stubbed Windows input layer with native Win32 cursor, mouse-wheel, and key-scroll support (`Blood 0.0.22+sharex.7`, Patch #34).
- **Windows Toast auto-dismiss after hover:** Fixed a bug where hovering over a Windows Toast notification and moving the cursor away left its dismiss countdown paused indefinitely (`Blood 0.0.22+sharex.8`, Patch #35 `WM_MOUSELEAVE`).
- **Toast and History upload handoffs:** Launching Uploader from a Toast notification now keeps Uploader open after the notification closes and starts the upload immediately; History sibling launches and uploads work reliably on Windows.
- **Cross-tool handoffs and window behavior:** Fixed detached OS file/folder/URL openers, Toast and Quick Menu Pin-to-Screen arguments, Pin-to-Screen Windows IPC mailboxes, recording After-Capture and History logging, QR Code scan window flags, sibling launches across Image Viewer, Image Editor, QR Code, Folder Indexer, and Network Monitor, and About Window resize tracking in tiling window managers.

### Changed

- **Main ShareX title bar:** Moved the **About** button to the end of the title bar button group.
- **Pinned `ShareX/blood` fork updated to `0.0.22+sharex.8` (`0fd1f911`, 35 fork patches):** Adds Windows image clipboard support (Patch #33), native Windows scrolling input support (Patch #34), and Windows `WM_MOUSELEAVE` hover-leave tracking (Patch #35).
- **Skipped `v0.3.0`:** Tag `v0.3.0` was not published due to a GitHub Actions hosted macOS runner capacity outage; all `0.3.0` changes ship here in `0.3.1`.

### Known limits & platform notes

- **Not on macOS yet:** Screen capture and scrolling capture are not supported on macOS.
- **Scrolling Capture on GNOME and KDE Wayland:** Not supported yet (requires the remote desktop portal); supported on Windows and wlroots Wayland desktops (Hyprland, Sway).
- **OCR and Background Remover models:** ONNX Runtime is included in all packages, but the OCR and background-removal model files are not bundled.
- **What was tested:** Automated tests and builds passed locally on Linux (`x64`) and Windows (`x64`) for the new features; all six platform packages (`windows-x64`, `windows-arm64`, `linux-x64`, `linux-arm64`, `macos-arm64`, `macos-x64`) are built and verified automatically in CI, including real-hardware startup and ONNX runtime checks on `windows-arm64` and `macos-x64`.
- **Pre-alpha Blood toolchain:** Blood (`0.0.22+sharex.8`) is pre-alpha, and its TLS and crypto packages have not received an independent third-party audit. Do not treat this release as production-hardened.
- **Upload destinations:** By project policy, only `img.fish` and Amazon S3 are built; settings for other destinations are preserved untouched.
- **Unsigned binaries:** The Windows and macOS downloads are not signed by a trusted publisher, so your operating system may show a warning.

## [ShareX 0.2.3](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.2.3) - 2026-12-25

A Windows bug-fix release of **ShareX Blood**. Tools can find and open each other again, and folder paths no longer mix `\` and `/`. All **37 standalone binaries** ship together for Windows, Linux and macOS, on `x64` and `arm64`.

### Fixed

- **Windows tools find each other again:** Image Viewer, Image Editor, Toast, Screen Recorder, Scrolling Capture and About could not find the other tools installed beside them. About showed 0 of 37 tools installed, and buttons such as Edit and Pin to screen were unavailable.
- **Consistent Windows paths:** Saved files, new History entries and settings folders now use only `\`. Entries already in your History keep the path they were saved with.
- **Windows settings folder:** 13 tools kept their settings in whatever folder they were started from. They now use `%LOCALAPPDATA%\sharex-blood`.

### Changed

- **Some Windows settings may start fresh once:** Settings that those 13 tools saved in the old place are not moved. They are Audio Editor, Color Picker, GIF Tools, Image Editor, Image Effects, Image Viewer, Mouse Highlighter, Pin to Screen, Ruler, Screen Recorder, Scrolling Capture, Video Editor and Video Tools.

### Known limits & platform notes

- **Not on Windows yet:** Screen Recorder and Scrolling Capture open, but cannot capture on Windows.
- **Not on macOS yet:** Screen capture is not supported.
- **OCR needs extra files:** ONNX Runtime is included, but the text-reading models are not. The 0.2.2 notes wrongly said OCR worked without extra setup.
- **What was tested:** The Windows fixes were tried on a Windows `arm64` PC. The other packages are built and checked automatically, but were not tried by hand for this release.
- **Pre-alpha Blood toolchain:** Blood (`0.0.22+sharex.5`) is pre-alpha, and its TLS and crypto packages are unaudited. Do not treat this release as production-hardened.
- **Upload destinations:** By project policy, only `img.fish` and Amazon S3 are built.
- **Unsigned binaries:** The Windows and macOS downloads are not signed by a trusted publisher, so both systems may warn you.

## [ShareX 0.2.2](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.2.2) - 2026-12-25

First full multi-platform installer and binary bundle release of **ShareX Blood** — shipping all **37 standalone binaries** with bundled **ONNX Runtime** across all six targets (**Windows `x64`/`arm64`**, **Linux `x64`/`arm64`**, and **macOS `arm64`/`x64`**), complete with Inno Setup Windows installers, portable archives, macOS disk images, and `sharex-release.json`.

### Highlights

- **All six platform installers & bundles:** Automated native CI builds and packages all 37 standalone binaries for Windows (`x64` & `arm64` Inno Setup 6 `.exe` installers + portable `.zip`), Linux (`x64` & `arm64` `.tar.gz`), and macOS (`arm64` & `x64` `.dmg` + `.zip`), plus `sharex-release.json`.
- **Bundled ONNX Runtime:** All six release packages now ship ONNX Runtime out of the box so **Background Remover** (`background-remover`) and **OCR** (`ocr`) work without separate runtime setup.
- **Blood toolchain version visibility:** The About Window (`about`), `--info` / `--job` diagnostics, `monitor-test` Display Diagnostics, and the `sharex` Debug Log now display the exact pinned Blood fork version (`0.0.22+sharex.5`, commit `101809c8`, 32 fork patches).
- **Clear `ShareX Blood` branding on every shortcut:** Main window title, Windows installer Start Menu / Desktop / `Tools\` shortcuts, and Linux `.desktop` actions are clearly labeled **ShareX Blood** so side-by-side installs never get confused with C# ShareX or ShareX Canary.

### Added

- **Six-target release pipeline (`release-packager build-all`):** Builds all 37 standalone binaries on `windows-x64`, `windows-arm64`, `linux-x64`, `linux-arm64`, `macos-arm64`, and `macos-x64`, verifies `--version`, icons, and bundled ONNX Runtime, stages platform archives/installers, and generates `sharex-release.json` + `RELEASE_BODY.md`.
- **Blood version reporting:** Added `Blood Version: 0.0.22+sharex.5 (101809c8, 32 fork patches)` to the About Window overview card, Copy System Info, `--info`, `--job` JSON (`BloodVersion` / `BloodCommit`), `monitor-test` Display Diagnostics, and the `sharex` Debug Log startup header.

### Changed

- **Side-by-side shortcut naming:** Prefixed all Start Menu, Tools folder, and Linux desktop action shortcuts with `ShareX Blood` (including the new `About` and `Toast Window` shortcuts).
- **Pinned `ShareX/blood` fork updated to `0.0.22+sharex.5` (`101809c8`, 32 patches):** Includes Patch #31 (`ui.desktop` Windows `x86_64` Clang inline-asm fix, `anomalyco/blood#214`) and Patch #32 (Intel macOS `stat$INODE64` ABI fix, backport of `anomalyco/blood#4582`).

### Fixed

- **Intel macOS file stat ABI:** Fixed `stat`/`lstat`/`fstat`/`fstatat` on `x86_64` macOS using `$INODE64` symbols so existing files are recognized properly across all tools (including `background-remover` and `ocr`).
- **Windows bundled ONNX Runtime discovery:** Fixed `background-remover` and `ocr` failing to locate `onnxruntime.dll` (and `Models`) beside the executable on Windows when `self_path()` contains backslash separators.
- **Windows `History.db` & upload recording:** Fixed `USERPROFILE` resolution for `History.db` on Windows and ensured completed uploads are recorded in history.
- **Cross-platform CI builds:** Fixed Windows `arm64` C builds, resolved Clang `intrin.h` inline-asm failure in `desktop_win.c`, switched Linux CI to `clang-19` for C23 `#embed` shader support, and added `libx11-dev` for `window-tools`.

### Known limits & platform notes

- **Pre-alpha Blood toolchain:** Blood (`0.0.22+sharex.5`) is pre-alpha; its TLS and crypto packages are unaudited — do not treat this release as production-hardened.
- **Upload destinations:** By project policy, only `img.fish` and Amazon S3 are built; other ShareX destinations are intentionally omitted while preserving their settings on load/save.
- **Unsigned binaries:** Windows `.exe` installers and macOS `.app`/`.dmg` bundles are not yet Authenticode- or Apple-notarized (macOS uses ad-hoc signing).

## [ShareX 0.1.0](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.1.0) - 2026-12-25

First combined pre-alpha release of **ShareX Blood** — a multi-process rewrite of ShareX in the Blood systems language, shipping all **37 standalone binaries** together under one version and release manifest.

### Highlights

- **37 independent standalone binaries:** Every ShareX tool runs both on its own (GUI + CLI/`--job` JSON) and orchestrated by the main `sharex` shell — if one tool exits or is replaced, the rest of the suite keeps running.
- **Floating Toast Window (`toast`):** Borderless, non-activating corner notification popup with HiDPI image thumbnail previews, hover-to-pause countdown, smooth 60 fps fade-out, click-through shadow margins, configurable 9-corner placement, left/right/middle-click actions, hover action toolbar, and single-toast replacement.
- **Interactive About Window (`about`):** Features a live 60 fps **Blood Constellation** visualizing all 37 standalone binaries orbiting a pulsing crimson ShareX Blood core (hover to inspect with tether beams, click core for a Blood Pulse shockwave, click any installed star to launch that tool), a filterable **Suite Map** (`N/37` readiness check), and one-click **Copy System Info** diagnostics — hooked directly into `sharex`'s title bar, sidebar, and system tray menu.
- **Complete capture, editing, and utility suite:** Region/screen/window/scrolling capture, screen & GIF recording, Pin to Screen, Image/Photo/Video/Audio editors, Image Effects/Viewer/Tools/Comparer, Background Remover & OCR (local ONNX), QR Code, Color Picker, Ruler, Mouse Highlighter, History, Folder Indexer, Hash Checker, Metadata, Monitor Test, Network Monitor, Window Tools, Clipboard Viewer, and Uploader (`img.fish` & Amazon S3).
- **Native desktop shell integration:** System tray icon & menu (Linux SNI/D-Bus + Windows `Shell_NotifyIconW`), global hotkeys (Hyprland, X11, Wayland GlobalShortcuts portal, Windows `RegisterHotKey`), After-Capture & After-Upload pipelines, Watch Folders, Debug Log, and local-feed A/B slot updater.

### Added

- **All 37 standalone binaries:** `about`, `analyze-image`, `audio-editor`, `background-remover`, `capture`, `clipboard-viewer`, `color-picker`, `folder-indexer`, `gif-tools`, `hash-checker`, `history`, `image-comparer`, `image-editor`, `image-effects`, `image-tools`, `image-viewer`, `metadata`, `monitor-test`, `mouse-highlighter`, `network-monitor`, `ocr`, `photo-editor`, `pin-to-screen`, `qr-code`, `remote-browser`, `ruler`, `screen-recorder`, `scrolling-capture`, `sharex`, `sharex-launcher`, `sharex-native-messaging-host`, `sharex-trigger`, `toast`, `uploader`, `video-editor`, `video-tools`, `window-tools`.
- **Toast Window settings in `sharex`:** Configurable duration, fade duration, corner placement, left-click action, and a **Test toast** button in the Settings tab, with automatic OS notification fallback.
- **Combined release packaging:** Blood-native `release-packager` (`tools/release`), Inno Setup 6 Windows installer (`ShareX-setup.iss`) with side-by-side GUIDs and per-user `{autopf}` default, Linux FreeDesktop & nFPM templates, macOS `ShareX.app` bundle metadata (`arm64` + Intel `x64`), and `.github/workflows/release.yml`.
- **Pinned `ShareX/blood` fork (`v0.0.22` + 30 patches):** Adds Wayland layer-shell panels, multi-display/fractional scaling, clipboard PNG/file/arbitrary formats, drag-and-drop, Fontconfig fallback, system tray, native notifications, global hotkeys, Windows icon/console fixes, and Intel macOS codegen fixes.

### Fixed

- Normalized Windows `app.rc` display title casing for `Image Editor`, `Image Effects`, `Pin to Screen`, and `Scrolling Capture`.
- Enabled screen-wide crosshair by default in region capture and region picker.

### Known limits & platform notes

- **Pre-alpha Blood toolchain:** Blood (`0.0.22+sharex`) is pre-alpha; its TLS and crypto packages are unaudited — do not treat this release as production-hardened.
- **Upload destinations:** By project policy, only `img.fish` and Amazon S3 are built; other ShareX destinations are intentionally omitted while preserving their settings on load/save.
- **Platform packages:** This initial `v0.1.0` pre-alpha release publishes the tag and full 37-binary source milestone. Verified platform bundles (`ShareX-0.1.0-linux-x64.tar.gz`, `ShareX-0.1.0-windows-*-setup.exe`/`.zip`, `ShareX-0.1.0-macos-arm64`/`.x64` `.dmg`/`.zip`) and `sharex-release.json` are staged with `release-packager` on native hosts with `wgpu-native` and attached to this release once verified.
- **Deferred features:** 10-bit HDR capture readback/tone mapping (SDR only), `photo-editor` Milestone 2 features, remote signed HTTP updates in the A/B updater UI (local-folder SHA-256 staging works), and automated CI toolchain provisioning/code signing.

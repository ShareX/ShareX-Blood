# Changelog

All notable changes to ShareX Blood are documented in this file.

## Unreleased

### Changed

- **About window rotating hero effects:** Ships all three hero effects together — **Living Heart** (beating logo, 37 curved veins, smooth entrance), **Real Liquid** (interactive fluid tank with floating meltable logo), and **Blood Takeover** (smooth 2D SDF pour/hold/drain reveal with Replay) — picking one at random on each open without repeating the last (`$XDG_DATA_HOME/sharex-blood/about/last-effect`, safe on missing or unreadable state), adding `--effect heart|liquid|takeover`, allocating only the chosen effect, pausing when unfocused or off Overview, and honouring `--reduced-motion`.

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

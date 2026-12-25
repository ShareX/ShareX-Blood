# Changelog

All notable changes to ShareX Blood are documented in this file.

## [ShareX 0.2.3](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.2.3) - 2026-12-25 {#v0.2.3}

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

## [ShareX 0.2.2](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.2.2) - 2026-12-25 {#v0.2.2}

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

## [ShareX 0.1.0](https://github.com/ShareX/ShareX-Blood/releases/tag/v0.1.0) - 2026-12-25 {#v0.1.0}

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

# Changelog

All notable changes to ShareX Blood are documented in this file.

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

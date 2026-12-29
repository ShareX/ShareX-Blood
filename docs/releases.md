# Releases

Status: normative. Accepted by Mike on 25 December 2026.

ShareX Blood ships as a **combined release only** containing all 37 standalone Blood binaries together. Individual per-tool releases and per-tool `release.json` files are retired. Nothing is published without Mike's approval. For the step-by-step release procedure, follow `.agents/skills/publish-release/SKILL.md`.

## Names

| Part | Form | Example |
|---|---|---|
| Tag | `v<version>` | `v0.1.0` |
| Title | `ShareX <version>` | `ShareX 0.1.0` |
| Windows installer | `ShareX-Blood-<version>-windows-<arch>-setup.exe` | `ShareX-Blood-0.1.0-windows-x64-setup.exe` |
| Windows portable | `ShareX-Blood-<version>-windows-<arch>-portable.zip` | `ShareX-Blood-0.1.0-windows-arm64-portable.zip` |
| Linux archive | `ShareX-Blood-<version>-linux-<arch>.tar.gz` | `ShareX-Blood-0.1.0-linux-x64.tar.gz` |
| Linux packages | `ShareX-Blood-<version>-linux-<arch>.{deb,rpm,AppImage}` | `ShareX-Blood-0.1.0-linux-x64.deb` |
| macOS archive | `ShareX-Blood-<version>-macos-<arch>.zip` | `ShareX-Blood-0.1.0-macos-arm64.zip`, `ShareX-Blood-0.1.0-macos-x64.zip` |
| macOS disk image | `ShareX-Blood-<version>-macos-<arch>.dmg` | `ShareX-Blood-0.1.0-macos-arm64.dmg`, `ShareX-Blood-0.1.0-macos-x64.dmg` |
| Release manifest | `sharex-release.json` | `sharex-release.json` |

- `<version>` is a semantic version without a leading `v` (for example `0.1.0`).
- `<arch>` is `x64` or `arm64`.
- Plain versions (`0.4.0`) are full releases, marked latest on GitHub. Only versions with a suffix (`-alpha`, `-beta`, `-rc`) are pre-releases. Approved by Mike on 27 December 2026.
- Windows setup installers are built with Inno Setup 6 using `packaging/windows/ShareX-setup.iss`, with fresh `MyAppId` and `MyAppMutex` GUIDs so ShareX Blood installs side by side with C# ShareX and ShareX Canary without colliding. Setup uses `DefaultDirName={autopf}\{#MyAppName}` with `PrivilegesRequired=lowest` and `PrivilegesRequiredOverridesAllowed=dialog commandline`, so it defaults to per-user `%LOCALAPPDATA%\Programs\ShareX Blood` without UAC while letting users pick all-users `Program Files` from the mode dialog or `/ALLUSERS`. The installed folder places `sharex.exe` at the root right beside a `Tools\` folder of shortcuts to all 31 user-facing GUI tools (mirrored under Start Menu `ShareX Blood\Tools\`), while keeping the other 34 executables and optional DLLs tidy under `bin\` so sibling tool handoffs continue to work.
- Linux `.deb` and `.rpm` packages install under `/usr/lib/sharex-blood/app/` with `/usr/bin/sharex-blood` and `/usr/bin/sharex-blood-trigger` symlinks, and put `sharex.png` beside the programs as well as in the icon theme (`packaging/linux/nfpm.yaml.in`).

## Verification gates (`tools/release`)

Packaging, verification, manifest generation, and release body formatting live in the Blood package `tools/release` (`release-packager`), invoked by the thin workflow `.github/workflows/release.yml`. Before staging or publishing:

- **All 35 binaries present:** every executable listed in `packaging/windows/ShareX-setup.iss` and `tools/release` must exist. No wildcard `*.exe` rule may silently omit a missing binary.
- **Version checks:** the 34 standard binaries must pass `--version` matching `<tool> <version> contract ...`. `sharex-launcher` intentionally forwards `--version` to `sharex`, so the gate checks `--sharex-launcher-info` JSON for `"version": "<version>"`.
- **Linux `RUNPATH` check:** `readelf -d` runs on every Linux binary. The gate fails if any `RPATH` or `RUNPATH` entry contains an absolute host path (`/home/`, `/Users/`, `/mnt/`, `/tmp/`, `blood-toolchain`), or if a binary needs `libwgpu_native.so` without `$ORIGIN` in `RUNPATH`/`RPATH`.
- **macOS architecture and cross-build check:** `verify --os macos --arch <arm64|x64> [--cross]` runs `lipo -archs` (falling back to `file -b`) on every binary to confirm the expected Mach-O slice (`arm64` or `x86_64`). Cross-compiled `macos-x64` builds (`blood build --target macos-x64` from an Apple Silicon host using Apple clang and the MacOSX SDK) pass `--cross` to skip executing target binaries when Rosetta 2 is absent.
- **Icons and Windows metadata:** `docs/assets/ShareX.ico`, `docs/assets/ShareX_Logo.png`, `docs/assets/ShareX.rc`, and `docs/assets/ShareX.manifest` must exist, and all 35 `binaries/<tool>/app.rc` files must contain `#define APP_VERSION "<version>"`.
- **Required builds and draft-stage macOS handoff:** every tag release workflow run builds Linux (`x64` on x64 runner, `arm64` on ARM runner) and Windows (`x64`, cross-linked `arm64`, plus real-hardware `windows-arm64-smoke` where every program is started once), then creates the GitHub Release as `draft: true` so it is never published live without macOS attached. GitHub-hosted macOS jobs are removed from `.github/workflows/release.yml`. Before publishing any release, dispatch **ShareX-Blood macOS CI** (`.github/workflows/sharex-blood-macos.yml`) in `ShareX/macos-builder` on the private `meepbook-macos` runner for the exact tag commit SHA on `main`, let it stage `ShareX-Blood-<version>-macos-arm64.{dmg,zip}`, `SHA256SUMS.txt`, and `metadata.json` to the private draft release `staging-sharex-blood-<version>-run-<run-id>`, and transfer them onto the public draft release with `release-packager attach-macos --tag v<version> --run-id <run-id>`. `attach-macos` verifies the workflow run, staging draft, commit lineage, strict 4-file set, `metadata.json`, and SHA-256 digests, uploads the `.dmg`, `.zip`, and updated `sharex-release.json`, rebuilds the release body `### Checksums (SHA-256)` table (stripping any legacy omission note), and verifies the uploaded digests and body before publish. macOS `x64` (Intel) is no longer built in `.github/workflows/release.yml`.
- **Automatic dry run:** a push to `main` that changes the workflow, its actions, `tools/release`, `packaging`, or `pkg/onnx` runs the whole build without publishing. Only a version tag can create a release.
- **Tested-platform rule:** ship downloads only for platforms and architectures that were actually built and verified. Untested targets must be omitted or called out explicitly in `CHANGELOG.md` and the release notes.

## Contents

- All 35 standalone ShareX Blood executables plus required runtime libraries (`libwgpu_native.so` and `libonnxruntime.so` on Linux, matching DLLs on Windows, matching `.dylib` files on macOS where built).
- ONNX Runtime for OCR and Background Remover, in every package. `.github/actions/onnxruntime` downloads Microsoft's build and checks its SHA-256: 1.24.4 (the version in ShareX Canary), or 1.23.2 on Intel Macs, the last version Microsoft built for them. Windows packages also carry the Microsoft C++ runtime files that `onnxruntime.dll` needs. Staging stops when the library is missing, and `.github/actions/onnx-check` runs two test models from each finished package. The OCR and background models themselves are not in the packages.
- FFmpeg in the Windows packages, for Screen Recorder, Video Editor, Video Tools and Audio Editor. `.github/actions/ffmpeg` downloads the build that ShareX Canary ships and checks its SHA-256. Staging stops when `ffmpeg.exe` is missing. `ffplay.exe`, for sound playback, goes with it. Linux and macOS use the FFmpeg of the system; when there is none, ShareX downloads its own copy (`contracts/ffmpeg.md`).
- `LICENSE.txt` and `Licenses/` third-party notices.
- On Linux: `sharex-launcher` beside `app/`, `sharex.png` copied fresh from `docs/assets/ShareX_Logo.png`, rendered `sharex.desktop` (`packaging/linux/sharex.desktop.in`, `StartupWMClass=sharex`, `Icon=sharex`), and a short `README.txt`.
- On macOS: `ShareX.app` bundle targeting macOS 15.0+ (`LSMinimumSystemVersion` `15.0`, matching Blood's `arm64-apple-macosx15.0` and `x86_64-apple-macosx15.0` floor) with `Contents/Info.plist` rendered from `packaging/macos/Info.plist.in` and `Contents/Resources/ShareX.icns` encoded from `docs/assets/ShareX_Logo.png`. Official release packages for `macos-arm64` are built on the private `meepbook-macos` runner via `ShareX/macos-builder` (`.github/workflows/sharex-blood-macos.yml`), optionally Developer ID signed and notarized (or ad-hoc signed when `sign_mode=adhoc` or signing secrets are absent), packed into `ShareX-Blood-<version>-macos-arm64.dmg` (via `hdiutil` with an `Applications` symlink) and `ShareX-Blood-<version>-macos-arm64.zip` (via `ditto`), and attached to the public draft release via `release-packager attach-macos` before publishing. `libonnxruntime.dylib` is in `Contents/MacOS/` and its licences in `Contents/Resources/Licenses/`.
- On Windows portable builds: root `sharex.exe` (the real main window executable; `sharex-launcher.exe` stays under `bin/` until Windows Authenticode verification exists), `sharex-trigger.exe`, `sharex-native-messaging-host.exe`, `ShareX.ico`, `LICENSE.txt`, `Licenses/`, and an empty `Portable` marker file, with the remaining 32 executables and optional DLLs under `bin/`.
- `sharex-release.json` listing `schema: 1`, `product: "sharex-blood"`, `repo: "ShareX/ShareX-Blood"`, `seq`, `version`, `channel`, and each artifact's size and lowercase SHA-256 checksum.

## Release body

The release body embeds the matching `## [ShareX <version>]...` section from `CHANGELOG.md` inline, followed by a sorted `### Checksums (SHA-256)` table generated by `release-packager manifest --body-out RELEASE_BODY.md` and rebuilt by `release-packager attach-macos` once macOS ARM64 assets are attached to the draft release.

Manual runs of `.github/workflows/release.yml` default to `dry_run: true`, which verifies and stages artifacts without creating a GitHub Release. Tag pushes (`vX.Y.Z`) create a draft release only when `dry_run` is not true, and the draft stays unpublished until `meepbook-macos` artifacts are attached via `release-packager attach-macos`.

## The ShareX icon

Every binary carries the ShareX Blood icon, `docs/assets/ShareX.ico`, built from `docs/assets/ShareX_Logo.png` (never copied from ShareX Canary).

- **Windows:** `build-all` compiles each tool's `app.rc` with `llvm-rc` and puts the icon, name, version and manifest into the finished `.exe` (`tools/release/win_resources.c`). This needs a Windows host. `verify --os windows` refuses a program without them. Explorer reads the icon and display name from the file; window and taskbar icons rely on patch 7 in `ShareX/blood`.
- **Linux:** programs ship with `packaging/linux/sharex.desktop.in` and `sharex.png` matched to `StartupWMClass=sharex` (Blood's Wayland `app_id_of("ShareX")`).
- **macOS:** `ShareX.icns` goes in `ShareX.app/Contents/Resources/` and matches `CFBundleIconFile` in `packaging/macos/Info.plist.in`.

## No console window on Windows

A tool opened from Explorer shows only its own window, while a tool started from a terminal still writes output there. `ShareX.manifest` handles this on Windows 11 24H2 and later; on older Windows builds, patch 8 in `ShareX/blood` releases the console when no other process shares it.

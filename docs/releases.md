# Releases

Status: normative. Accepted by Mike on 25 December 2026.

ShareX Blood ships as a **combined release only** containing all 36 standalone Blood binaries together. Individual per-tool releases and per-tool `release.json` files are retired. Nothing is published without Mike's approval. For the step-by-step release procedure, follow `.agents/skills/publish-release/SKILL.md`.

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
- Windows setup installers are built with Inno Setup 6 using `packaging/windows/ShareX-setup.iss`, with fresh `MyAppId` and `MyAppMutex` GUIDs so ShareX Blood installs side by side with C# ShareX and ShareX Canary without colliding. Setup uses `DefaultDirName={autopf}\{#MyAppName}` with `PrivilegesRequired=lowest` and `PrivilegesRequiredOverridesAllowed=dialog commandline`, so it defaults to per-user `%LOCALAPPDATA%\Programs\ShareX Blood` without UAC while letting users pick all-users `Program Files` from the mode dialog or `/ALLUSERS`. The installed folder places `sharex.exe` at the root right beside a `Tools\` folder of shortcuts to all 32 user-facing GUI tools (mirrored under Start Menu `ShareX Blood\Tools\`), while keeping the other 35 executables and optional DLLs tidy under `bin\` so sibling tool handoffs continue to work.
- Linux `.deb` and `.rpm` packages install under `/usr/lib/sharex-blood/app/` with `/usr/bin/sharex-blood` and `/usr/bin/sharex-blood-trigger` symlinks, and put `sharex.png` beside the programs as well as in the icon theme (`packaging/linux/nfpm.yaml.in`).

## Verification gates (`tools/release`)

Packaging, verification, manifest generation, and release body formatting live in the Blood package `tools/release` (`release-packager`), invoked by the thin workflow `.github/workflows/release.yml`. Before staging or publishing:

- **All 36 binaries present:** every executable listed in `packaging/windows/ShareX-setup.iss` and `tools/release` must exist. No wildcard `*.exe` rule may silently omit a missing binary.
- **Version checks:** the 35 standard binaries must pass `--version` matching `<tool> <version> contract ...`. `sharex-launcher` intentionally forwards `--version` to `sharex`, so the gate checks `--sharex-launcher-info` JSON for `"version": "<version>"`.
- **Linux `RUNPATH` check:** `readelf -d` runs on every Linux binary. The gate fails if any `RPATH` or `RUNPATH` entry contains an absolute host path (`/home/`, `/Users/`, `/mnt/`, `/tmp/`, `blood-toolchain`), or if a binary needs `libwgpu_native.so` without `$ORIGIN` in `RUNPATH`/`RPATH`.
- **macOS architecture and cross-build check:** `verify --os macos --arch <arm64|x64> [--cross]` runs `lipo -archs` (falling back to `file -b`) on every binary to confirm the expected Mach-O slice (`arm64` or `x86_64`). Cross-compiled `macos-x64` builds (`blood build --target macos-x64` from an Apple Silicon host using Apple clang and the MacOSX SDK) pass `--cross` to skip executing target binaries when Rosetta 2 is absent.
- **Icons and Windows metadata:** `docs/assets/ShareX.ico`, `docs/assets/ShareX_Logo.png`, `docs/assets/ShareX.rc`, and `docs/assets/ShareX.manifest` must exist, and all 36 `binaries/<tool>/app.rc` files must contain `#define APP_VERSION "<version>"`.
- **Required builds:** every tag release workflow run builds Linux (`x64` on x64 runner, `arm64` on ARM runner), Windows (`x64`, cross-linked `arm64`, plus real-hardware `windows-arm64-smoke` where every program is started once), and macOS on GitHub-hosted runners (`arm64` on `macos-latest`; `x64` cross-built on `macos-latest`, then every program started once on `macos-15-intel`). A tag creates the GitHub Release, as `draft: true`, only when all of them pass. On a push to `main`, the macOS jobs are optional: a failure leaves macOS out of the run and adds a note to the release body instead of failing the run, so check each macOS job's result before tagging.
- **Automatic dry run:** a push to `main` or a pull request that changes packaging or platform code runs the whole build on every platform without publishing. That covers the workflow and its actions, `tools/release`, `packaging`, `pkg/onnx`, `docs/assets`, `package.lock`, `app.rc`, and C or Objective-C sources. Only a version tag can create a release. For any other branch, start the `Release` workflow by hand when you want this build.
- **Pull request checks:** `.github/workflows/tests.yml` runs `blood check`, `blood lint`, every test and a build on Linux x64, plus a Windows x64 build. Lint fails on a warning that is not in `.github/lint-baseline.txt`, and on a line there whose warning is gone. A test that cannot run there needs `@skip("reason")`; the log lists those by name.
- **Tested-platform rule:** ship downloads only for platforms and architectures that were actually built and verified. Untested targets must be omitted or called out explicitly in `CHANGELOG.md` and the release notes.

## Contents

- All 36 standalone ShareX Blood executables plus required runtime libraries (`libwgpu_native.so` and `libonnxruntime.so` on Linux, matching DLLs on Windows, matching `.dylib` files on macOS where built).
- ONNX Runtime for OCR and Background Remover, in every package. `.github/actions/onnxruntime` downloads Microsoft's build and checks its SHA-256: 1.24.4 (the version in ShareX Canary), or 1.23.2 on Intel Macs, the last version Microsoft built for them. Windows packages also carry the Microsoft C++ runtime files that `onnxruntime.dll` needs. Staging stops when the library is missing, and `.github/actions/onnx-check` runs two test models from each finished package. The OCR and background models themselves are not in the packages.
- FFmpeg in the Windows packages, for Screen Recorder, Video Editor, Video Tools and Audio Editor. `.github/actions/ffmpeg` downloads the build that ShareX Canary ships and checks its SHA-256. Staging stops when `ffmpeg.exe` is missing. `ffplay.exe`, for sound playback, goes with it. Linux and macOS use the FFmpeg of the system; when there is none, ShareX downloads its own copy (`contracts/ffmpeg.md`).
- `LICENSE.txt` and `Licenses/` third-party notices.
- On Linux: `sharex-launcher` beside `app/`, `sharex.png` copied fresh from `docs/assets/ShareX_Logo.png`, rendered `sharex.desktop` (`packaging/linux/sharex.desktop.in`, `StartupWMClass=sharex`, `Icon=sharex`), and a short `README.txt`.
- On macOS: `ShareX.app` bundle targeting macOS 15.0+ (`LSMinimumSystemVersion` `15.0`, matching Blood's `arm64-apple-macosx15.0` and `x86_64-apple-macosx15.0` floor) with `Contents/Info.plist` rendered from `packaging/macos/Info.plist.in` and `Contents/Resources/ShareX.icns` encoded from `docs/assets/ShareX_Logo.png`. Release packages for `macos-arm64` and `macos-x64` are built by `.github/workflows/release.yml` on GitHub-hosted runners and ad-hoc signed (not notarized with a Developer ID), packed into `ShareX-Blood-<version>-macos-<arch>.dmg` (via `hdiutil` with an `Applications` symlink) and `ShareX-Blood-<version>-macos-<arch>.zip` (via `ditto`). `libonnxruntime.dylib` is in `Contents/MacOS/` and its licences in `Contents/Resources/Licenses/`.
- On Windows portable builds: root `sharex.exe` (the `sharex-launcher` program), `sharex-trigger.exe`, `sharex-native-messaging-host.exe`, `ShareX.ico`, `sharex.png`, `LICENSE.txt`, `Licenses/`, and an empty `Portable` marker file, with the other 33 executables (including the real `sharex.exe`) and DLLs under `app/`.
- `sharex-release.json` listing `schema: 1`, `product: "sharex-blood"`, `repo: "ShareX/ShareX-Blood"`, `seq`, `version`, `channel`, and each artifact's size and lowercase SHA-256 checksum.

## Release body

The release body embeds the matching `## [ShareX <version>]...` section from `CHANGELOG.md` inline, followed by a sorted `### Checksums (SHA-256)` table generated by `release-packager manifest --body-out RELEASE_BODY.md`.

Manual runs of `.github/workflows/release.yml` default to `dry_run: true`, which verifies and stages artifacts without creating a GitHub Release. Tag pushes (`vX.Y.Z`) create a draft release only when `dry_run` is not true, and the draft stays unpublished until it has been inspected.

## The ShareX icon

Every binary carries the ShareX Blood icon, `docs/assets/ShareX.ico`, built from `docs/assets/ShareX_Logo.png` (never copied from ShareX Canary).

- **Windows:** `build-all` compiles each tool's `app.rc` with `llvm-rc` and puts the icon, name, version and manifest into the finished `.exe` (`tools/release/win_resources.c`). This needs a Windows host. `verify --os windows` refuses a program without them. Explorer reads the icon and display name from the file; window and taskbar icons rely on patch 7 in `ShareX/blood`.
- **Linux:** programs ship with `packaging/linux/sharex.desktop.in` and `sharex.png` matched to `StartupWMClass=sharex` (Blood's Wayland `app_id_of("ShareX")`).
- **macOS:** `ShareX.icns` goes in `ShareX.app/Contents/Resources/` and matches `CFBundleIconFile` in `packaging/macos/Info.plist.in`.

## No console window on Windows

A tool opened from Explorer shows only its own window, while a tool started from a terminal still writes output there. `ShareX.manifest` handles this on Windows 11 24H2 and later; on older Windows builds, patch 8 in `ShareX/blood` releases the console when no other process shares it.

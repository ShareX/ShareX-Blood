# ShareX Blood Release Artifact Naming & Payload Reference

ShareX Blood combined release assets follow the `ShareX-Blood-<version>-<os>-<arch>` naming convention defined normatively in `docs/releases.md`, keeping them distinct from other ShareX editions while preserving the `sharex-release.json` manifest name.

- **Repository:** `ShareX/ShareX-Blood`
- **Tag:** `vX.Y.Z` (plain semantic version tag, e.g. `v0.1.0`; no per-tool tags)
- **GitHub Release Title:** `ShareX X.Y.Z` (e.g. `ShareX 0.1.0`)
- **Channel:** `stable` (`--prerelease=false --latest`) for plain versions, including `0.x`; `prerelease` (`--prerelease --latest=false`) for `-alpha`, `-beta`, and `-rc` suffixes

## Combined Release Asset Matrix

Ship assets only for platforms and architectures that were actually built and verified.

### Windows

| Artifact | Purpose |
| --- | --- |
| `ShareX-Blood-X.Y.Z-windows-x64-setup.exe` | Windows x64 Inno Setup 6 installer |
| `ShareX-Blood-X.Y.Z-windows-x64-portable.zip` | Windows x64 portable archive |
| `ShareX-Blood-X.Y.Z-windows-arm64-setup.exe` | Windows ARM64 Inno Setup 6 installer |
| `ShareX-Blood-X.Y.Z-windows-arm64-portable.zip` | Windows ARM64 portable archive |

### macOS (15.0+ floor)

| Artifact | Purpose |
| --- | --- |
| `ShareX-Blood-X.Y.Z-macos-arm64.dmg` | macOS Apple Silicon disk image (`ShareX.app` + `Applications` symlink) |
| `ShareX-Blood-X.Y.Z-macos-arm64.zip` | macOS Apple Silicon `.app` archive |
| `ShareX-Blood-X.Y.Z-macos-x64.dmg` | macOS Intel disk image (`ShareX.app` + `Applications` symlink) |
| `ShareX-Blood-X.Y.Z-macos-x64.zip` | macOS Intel `.app` archive |

### Linux

| Artifact | Purpose |
| --- | --- |
| `ShareX-Blood-X.Y.Z-linux-x64.tar.gz` | Linux x64 combined tarball |
| `ShareX-Blood-X.Y.Z-linux-x64.deb` | Debian/Ubuntu x64 package (via `packaging/linux/nfpm.yaml.in`, when built) |
| `ShareX-Blood-X.Y.Z-linux-x64.rpm` | Fedora/RHEL x64 package (via `packaging/linux/nfpm.yaml.in`, when built) |
| `ShareX-Blood-X.Y.Z-linux-x64.AppImage` | Linux x64 AppImage (when built) |
| `ShareX-Blood-X.Y.Z-linux-arm64.tar.gz` | Linux ARM64 combined tarball |
| `ShareX-Blood-X.Y.Z-linux-arm64.deb` | Debian/Ubuntu ARM64 package (when built) |
| `ShareX-Blood-X.Y.Z-linux-arm64.rpm` | Fedora/RHEL ARM64 package (when built) |
| `ShareX-Blood-X.Y.Z-linux-arm64.AppImage` | Linux ARM64 AppImage (when built) |

### Release Manifest (Required on Every Release)

| Artifact | Purpose |
| --- | --- |
| `sharex-release.json` | Schema 1 combined release manifest (`product: "sharex-blood"`, `repo: "ShareX/ShareX-Blood"`, `seq`, `version`, `channel`, and per-artifact `id`, `kind`, `os`, `arch`, `file`, `size`, lowercase `sha256`) |

## 36-Binary Combined Payload Checklist

Every combined bundle must contain all 36 executables listed in `tools/release/pure.blood` (`all_binaries()`):

1. `about`
2. `analyze-image`
3. `audio-editor`
4. `background-remover`
5. `capture`
6. `clipboard-viewer`
7. `color-picker`
8. `folder-indexer`
9. `gif-tools`
10. `hash-checker`
11. `history`
12. `image-comparer`
13. `image-editor`
14. `image-effects`
15. `image-tools`
16. `image-viewer`
17. `metadata`
18. `monitor-test`
19. `mouse-highlighter`
20. `network-monitor`
21. `ocr`
22. `pin-to-screen`
23. `qr-code`
24. `remote-browser`
25. `ruler`
26. `screen-recorder`
27. `scrolling-capture`
28. `sharex`
29. `sharex-launcher`
30. `sharex-native-messaging-host`
31. `sharex-trigger`
32. `toast`
33. `uploader`
34. `video-editor`
35. `video-tools`
36. `window-tools`

### Per-Platform Bundle Layout

- **Windows installer (`ShareX-setup.iss`):** Installs to `{autopf}\ShareX Blood` (defaults to per-user `%LOCALAPPDATA%\Programs\ShareX Blood` via `PrivilegesRequired=lowest`, or `Program Files` via mode dialog / `/ALLUSERS`). Places `sharex.exe`, `ShareX.ico`, and `LICENSE.txt` at root; 32 user-facing GUI tool shortcuts in `Tools\` (mirrored in Start Menu `ShareX Blood\Tools\`); the app payload under `app\` and the other 35 executables and optional DLLs under `bin\`; third-party notices under `Licenses\`.
- **Windows portable (`.zip`):** Places `sharex-launcher.exe` at root as `sharex.exe`, with `sharex-trigger.exe`, `sharex-native-messaging-host.exe`, `ShareX.ico`, `sharex.png`, `LICENSE.txt`, `Licenses\`, and an empty `Portable` marker file, and the other 33 executables (including the real `sharex.exe`) and DLLs under `app\`.
- **Linux tarball (`.tar.gz`):** Top-level `ShareX-Blood-X.Y.Z-linux-<arch>/` containing `sharex-launcher`, `sharex.png`, `sharex.desktop` (`StartupWMClass=sharex`, `Icon=sharex`), `LICENSE.txt`, `README.txt`, and `app/` holding all 36 binaries, `libwgpu_native.so`, `libonnxruntime.so`, and `app/Licenses/`.
- **Linux `.deb` / `.rpm`:** Installs binaries under `/usr/lib/sharex-blood/app/` with `/usr/bin/sharex-blood` and `/usr/bin/sharex-blood-trigger` symlinks (`packaging/linux/nfpm.yaml.in`).
- **macOS (`.zip` / `.dmg`):** `ShareX.app` bundle ad-hoc signed (not notarized), targeting macOS 15.0+ with all 36 executables and runtime `.dylib`s under `Contents/MacOS/`, `Contents/Info.plist` rendered from `packaging/macos/Info.plist.in`, and `Contents/Resources/ShareX.icns` encoded from `docs/assets/ShareX_Logo.png` plus `LICENSE.txt`.

## GitHub Release Body Format

Generated by `release-packager manifest --changelog CHANGELOG.md --body-out RELEASE_BODY.md`:

```markdown
## [ShareX X.Y.Z](https://github.com/ShareX/ShareX-Blood/releases/tag/vX.Y.Z) - YYYY-MM-DD

<Inline changelog section from CHANGELOG.md>

### Checksums (SHA-256)

| File | SHA256 |
| --- | --- |
| `ShareX-Blood-X.Y.Z-linux-x64.tar.gz` | `<UPPERCASE_SHA256>` |
| `ShareX-Blood-X.Y.Z-windows-arm64-portable.zip` | `<UPPERCASE_SHA256>` |
| `ShareX-Blood-X.Y.Z-windows-arm64-setup.exe` | `<UPPERCASE_SHA256>` |
```

## Quick CLI Sequence (Blood `release-packager` + `gh`)

```sh
# 1. Check git state and unused tag
git status -sb
git fetch --tags origin
git pull --no-rebase --ff-only origin main
git show-ref --verify --quiet "refs/tags/vX.Y.Z" && echo "Tag exists locally"
git ls-remote --exit-code --tags origin "refs/tags/vX.Y.Z" && echo "Tag exists remotely"

# 2. Test and build release-packager
blood --db .blood/store-release-packager test tools/release/release_tests.blood
blood --db .blood/store-release-packager check tools/release/
blood --db .blood/store-release-packager lint tools/release/
blood --db .blood/store-release-packager build release_packager.main -o /tmp/release-packager

# 3. Verify and stage each tested target (example: Linux x64)
/tmp/release-packager verify --dir dist/linux-x64 --version X.Y.Z --os linux --repo-root .
/tmp/release-packager stage-linux --dir dist/linux-x64 --version X.Y.Z --arch x64 --out Output --repo-root .

# 4. Generate sharex-release.json and RELEASE_BODY.md across all staged artifacts in Output/
/tmp/release-packager manifest \
  --dir Output \
  --version X.Y.Z \
  --seq 1 \
  --channel stable \
  --out Output/sharex-release.json \
  --changelog CHANGELOG.md \
  --body-out RELEASE_BODY.md

# 5. Commit, push, and tag (only with explicit maintainer approval)
git commit -m "chore(release): vX.Y.Z"
git push origin main
git tag -a "vX.Y.Z" -m "Release vX.Y.Z"
git push origin "vX.Y.Z"

# 6. Create draft release (if uploading verified local artifacts) and publish as a full release
gh release create "vX.Y.Z" \
  --repo ShareX/ShareX-Blood \
  --title "ShareX X.Y.Z" \
  --notes-file RELEASE_BODY.md \
  --draft \
  Output/*

gh release view "vX.Y.Z" --repo ShareX/ShareX-Blood --json url,isDraft,isPrerelease,name,assets,body
gh release edit "vX.Y.Z" --repo ShareX/ShareX-Blood --draft=false --prerelease=false --latest
```

---
name: publish-release
description: Publish a requested combined ShareX Blood release from ShareX/ShareX-Blood: update CHANGELOG.md using the changelog skill, sync versions across all 37 binaries and app.rc files, verify and stage artifacts with tools/release (release-packager), tag vX.Y.Z, monitor CI or upload verified bundles, check sharex-release.json and ShareX-Blood-named assets, and apply pre-alpha channel policy. Local builds or packaging do not authorize publishing.
---

# ShareX Blood Publish Release

Use this skill only when explicitly asked by the maintainer to publish a ShareX Blood release. Local builds, verification runs, or staging requests do not authorize bumping versions, pushing tags, or publishing GitHub Releases. Once the maintainer gives one clear "ship it" approval (including any known-issue disclosure already stated), treat that approval as covering the full prepare, commit, tag, CI watch, `meepbook-macos` transfer, verification, and publish loop without re-prompting unless a new defect or unexpected risk appears. Before tagging, also check whether the workflow uses any protected GitHub Environment that needs a manual approval click and warn the maintainer upfront if one applies.

ShareX Blood ships as a **combined release only** containing all 37 standalone Blood binaries together (see `docs/releases.md`). Release asset names follow `ShareX-Blood-<version>-<os>-<arch>` across Windows, macOS, and Linux, distinct from other ShareX editions while keeping the manifest named `sharex-release.json`. The GitHub Release body embeds the matching section from root `CHANGELOG.md` inline above the sorted `### Checksums (SHA-256)` table and never links to `https://getsharex.com/changelog`. See [references/artifact-naming.md](references/artifact-naming.md) for the complete asset matrix, payload checklist, and CLI flow.

> [!NOTE]
> All release verification, staging, manifest generation, and release body formatting live in the Blood package `tools/release` (`release-packager`), invoked by `.github/workflows/release.yml` (`name: Release`). Per `AGENTS.md`, keep release tooling in Blood and do not add `.sh`, `.ps1`, or `.py` helper scripts. Manual runs of `release.yml` default to `dry_run: true` so artifacts can be checked without creating a GitHub Release.

## Overview

Run the release steps in strict order.

1. **Step 1: Maintenance, git safety, storage check, target SHA lock, and icon freshness**
   - Confirm HEAD is not detached and the checkout is on `main`.
   - Confirm the working tree is clean aside from an intentional `CHANGELOG.md` edit.
   - Fetch tags and fast-forward pull, then lock the exact 40-character target commit SHA right before pre-checks (abort if `origin/main` moved unexpectedly since readiness prep):
     ```sh
     git fetch --tags origin && git pull --no-rebase --ff-only origin main
     TARGET_SHA="$(git rev-parse HEAD)"
     ```
   - Run a fast pre-tag GitHub Actions artifact storage check across `ShareX/ShareX-Blood` and `ShareX` org private repos (such as `ShareX/macos-builder`, which shares the org Actions storage quota) using `--paginate --slurp` so busy repos do not undercount past 100 artifacts:
     ```sh
     gh api --paginate --slurp "repos/ShareX/ShareX-Blood/actions/artifacts?per_page=100" | jq '{count: (.[0].total_count // 0), active_mb: (([.[].artifacts[] | select(.expired == false) | .size_in_bytes] | add // 0) / 1048576 | floor)}'
     gh api --paginate --slurp "repos/ShareX/macos-builder/actions/artifacts?per_page=100" | jq '{count: (.[0].total_count // 0), active_mb: (([.[].artifacts[] | select(.expired == false) | .size_in_bytes] | add // 0) / 1048576 | floor)}'
     ```
     Intermediate artifacts in `.github/workflows/release.yml` use `retention-days: 7`, and macOS arm64 handoffs use private draft staging releases in `ShareX/macos-builder` rather than Actions artifacts.
   - Confirm `vX.Y.Z` does not already exist locally (`git show-ref --verify --quiet "refs/tags/vX.Y.Z"`) or remotely (`git ls-remote --exit-code --tags origin "refs/tags/vX.Y.Z"`).
   - Check `docs/assets/ShareX_Logo.png` and `docs/assets/ShareX.ico`. If the PNG is newer than the `.ico`, rebuild `docs/assets/ShareX.ico` from it first. Never copy icons from ShareX Canary or reuse stale `.res` files.

2. **Step 2: Update root `CHANGELOG.md` (via `changelog` skill)**
   - Follow `.agents/skills/changelog/SKILL.md` to draft and insert a human-friendly `## [ShareX X.Y.Z](https://github.com/ShareX/ShareX-Blood/releases/tag/vX.Y.Z) - YYYY-MM-DD` section into root `CHANGELOG.md`.
   - Write user-facing highlights, added/fixed items, and a plain **Known limits & platform notes** section listing which OS/architecture combinations were built and tested versus omitted (tested-platform rule in `docs/releases.md`).
   - Keep `CHANGELOG.md` inside `ShareX/ShareX-Blood`; do not write ShareX Blood entries to `sharex.github.io/changelog.md` or link to `getsharex.com/changelog`.
   - `release-packager manifest --changelog CHANGELOG.md --body-out RELEASE_BODY.md` automatically incorporates this section into the GitHub Release description.

3. **Step 3: Increment version number and run pre-checks**
   - **Always increment from the latest existing tag/release; never reuse an already-published tag:**
     - Inspect existing tags and releases first:
       ```sh
       git tag --list 'v*' --sort=-v:refname | head -n 5
       gh release list --repo ShareX/ShareX-Blood --limit 5
       ```
     - Starting from the highest existing `vA.B.C` tag (or `0.1.0` if none exist), inspect `git log vA.B.C..HEAD --oneline` and increment SemVer under Conventional Commits 1.0.0:
       - `BREAKING CHANGE:` / `!` -> bump major (`(A+1).0.0`, or minor while `0.x`)
       - `feat` -> bump minor (`A.(B+1).0`, e.g. `0.1.0` -> `0.2.0`)
       - `fix` / `chore` / `docs` only -> bump patch (`A.B.(C+1)`, e.g. `0.1.0` -> `0.1.1`)
     - Never pass a version whose `vX.Y.Z` tag already exists locally or on `origin`.
   - Sync the new `X.Y.Z` across every version location in the repo:
     - All 37 Windows resource files: `binaries/*/app.rc` (`#define APP_VERSION "X.Y.Z"` and `APP_VERSION_NUMBERS X,Y,Z,0`).
     - All 37 binary version constants: `binaries/*/main.blood` / `binaries/*/core/*.blood`, `binaries/sharex-trigger/trigger.blood` (`VERSION` and `VERSION_LINE`), and `binaries/sharex-native-messaging-host/main.blood` (`VERSION`).
     - Release packager default: `tools/release/pure.blood` (`pub const VERSION: str = "X.Y.Z"`).
     - Packaging defaults: `packaging/windows/ShareX-setup.iss` (`#define MyAppVersion "X.Y.Z"`) and `.github/workflows/release.yml` fallback `version="X.Y.Z"`.
   - Verify `tools/release` with an isolated Blood store (per `AGENTS.md`):
     ```sh
     blood --db .blood/store-release-packager test tools/release/release_tests.blood
     blood --db .blood/store-release-packager check tools/release/
     blood --db .blood/store-release-packager lint tools/release/
     blood --db .blood/store-release-packager build release_packager.main -o /tmp/release-packager
     ```
   - Build all 37 binaries for each target platform you are shipping (one isolated `--db .blood/store-<tool>` store per parallel build; on Windows compile and link each tool's `app.rc` with fresh `docs/assets/ShareX.ico`, `ShareX.rc`, and `ShareX.manifest`).
   - Run `release-packager verify` on each target binary directory (asserts all 37 binaries, `--version` / `--sharex-launcher-info`, OS runtime libraries such as ONNX Runtime / `libwgpu_native.so` / `ffmpeg.exe`, `LICENSE.txt`, valid `ShareX_Logo.png` and `ShareX.ico` headers, all 37 `app.rc` `APP_VERSION` + `APP_VERSION_NUMBERS`, and `packaging/windows/ShareX-setup.iss` version and asset rules):
     - Linux: `release-packager verify --dir <bins> --version X.Y.Z --os linux --repo-root .` (also checks `readelf -d` `$ORIGIN` `RUNPATH` with zero absolute host paths).
     - Windows: `release-packager.exe verify --dir <bins> --version X.Y.Z --os windows --repo-root .`
     - macOS native (`arm64` or `x64`): `release-packager verify --dir <bins> --version X.Y.Z --os macos --arch <arm64|x64> --repo-root .`
     - macOS cross-compiled (`x64` on `arm64` without Rosetta 2): add `--cross` to validate Mach-O `x86_64` via `lipo -archs` without executing target binaries.

4. **Step 4: Stage combined bundles, smoke-test, and generate manifest**
   - Stage only tested platforms (omit untested targets):
     - **Windows (`x64` / `arm64`):**
       ```sh
       release-packager.exe stage-windows --dir <bins> --version X.Y.Z --arch <x64|arm64> --out Output --repo-root .
       ```
       Produces `ShareX-Blood-X.Y.Z-windows-<arch>-setup.exe` (Inno Setup 6, `{autopf}` per-user default, root `sharex.exe`, `Tools\` shortcuts, `bin\` helpers) and `ShareX-Blood-X.Y.Z-windows-<arch>-portable.zip` (root `sharex.exe`, `sharex-trigger.exe`, `sharex-native-messaging-host.exe`, `Portable` marker, `bin\` helpers).
     - **Linux (`x64` / `arm64`):**
       ```sh
       release-packager stage-linux --dir <bins> --version X.Y.Z --arch <x64|arm64> --out Output --repo-root .
       ```
       Produces `ShareX-Blood-X.Y.Z-linux-<arch>.tar.gz`. When `.deb`, `.rpm`, or `.AppImage` are built (via `packaging/linux/nfpm.yaml.in` / `appimagetool`), place them in `Output/` with exact `ShareX-Blood-X.Y.Z-linux-<arch>.{deb,rpm,AppImage}` names before generating the manifest.
     - **macOS (`arm64` / `x64`):**
       ```sh
       release-packager stage-macos --dir <bins> --version X.Y.Z --arch <arm64|x64> --out Output --repo-root .
       ```
       Produces `ShareX-Blood-X.Y.Z-macos-<arch>.zip` and `ShareX-Blood-X.Y.Z-macos-<arch>.dmg` containing `ShareX.app` (macOS 15.0+ floor, `ShareX.icns`, `Info.plist`, ad-hoc signed unless signing identity is configured).
   - Each `stage-windows`, `stage-linux`, and `stage-macos` command automatically unpacks the produced archive into a temporary directory and mechanically verifies all required runtime assets (`sharex.png`, valid icons, ONNX Runtime and bundled DLLs/libraries, `LICENSE.txt` and `Licenses/`, and matching version metadata), failing the build if any required file is missing or corrupt.
   - Smoke-test the produced installer/archive on each shipped target before tagging (install or unpack, launch `sharex`, confirm version and tool launches):
     - **Early Windows portable smoke test:** Whenever the release includes UI, hotkey, or tray changes, run one Windows dry-run portable build on `SHAREX-NB1` before tagging to catch desktop, icon, hotkey, or tray regressions early.
     - **Live Windows upgrade process-exit check:** When testing or performing a live Windows upgrade, verify the previous ShareX process actually exits (short grace timeout followed by a force-stop if still running) before launching the new binary.
   - Generate `sharex-release.json` and `RELEASE_BODY.md` from all staged artifacts in `Output/`:
     ```sh
     release-packager manifest \
       --dir Output \
       --version X.Y.Z \
       --seq <N> \
       --channel stable \
       --out Output/sharex-release.json \
       --changelog CHANGELOG.md \
       --body-out RELEASE_BODY.md
     ```
     Determine `<N>` as one more than the count of existing GitHub Releases in `ShareX/ShareX-Blood` (`seq >= 1`).

5. **Step 5: Commit, push, and tag**
   - Review `git diff --staged` and confirm there are no secrets, tokens, keys, or personal/local machine paths.
   - Commit the release changes with Conventional Commits (`chore(release): vX.Y.Z`), using maintainer attribution with no `Co-Authored-By` trailer or AI mention.
   - Push `main` without force: `git push origin main`.
   - Create and push annotated tag `vX.Y.Z`:
     ```sh
     git tag -a "vX.Y.Z" -m "Release vX.Y.Z"
     git push origin "vX.Y.Z"
     ```

6. **Step 6: Monitor CI, build macOS ARM64 on `meepbook-macos`, and attach to the draft release**
   - Tag pushes trigger `.github/workflows/release.yml` (`name: Release`), which builds Linux and Windows (including `windows-arm64-smoke`) and creates the GitHub Release as **`draft: true`**. Check run status with:
     ```sh
     gh run list --repo ShareX/ShareX-Blood --workflow Release --limit 5
     gh run view <run-id> --repo ShareX/ShareX-Blood --json status,conclusion,jobs,url
     ```
   - **If uploading verified local Linux/Windows artifacts manually:** create the draft release `vX.Y.Z` directly from `Output/` and `RELEASE_BODY.md` (still as `--draft` so macOS ARM64 can be attached before publishing):
     ```sh
     gh release create "vX.Y.Z" \
       --repo ShareX/ShareX-Blood \
       --title "ShareX X.Y.Z" \
       --notes-file RELEASE_BODY.md \
       --draft \
       Output/*
     ```
   - **Required draft-stage macOS ARM64 build and transfer (`ShareX/macos-builder`):**
     1. Dispatch **ShareX-Blood macOS CI** (`.github/workflows/sharex-blood-macos.yml`) in `ShareX/macos-builder` on the private `meepbook-macos` runner:
        - `sha`: exact 40-hex commit SHA for tag `vX.Y.Z` on `ShareX/ShareX-Blood` `main`
        - `version`: `X.Y.Z`
        - `is_release`: `true`
        - `run_tests`: `true`
        - `sign_mode`: `auto` (uses Developer ID + notarization when configured, else ad hoc)
     2. Wait for that workflow run to succeed and upload the private draft staging release `staging-sharex-blood-X.Y.Z-run-<macos-run-id>` (containing `ShareX-Blood-X.Y.Z-macos-arm64.dmg`, `ShareX-Blood-X.Y.Z-macos-arm64.zip`, `SHA256SUMS.txt`, and `metadata.json`).
     3. Transfer and verify the staged macOS ARM64 assets onto the `ShareX/ShareX-Blood` draft release with `release-packager attach-macos`:
        ```sh
        release-packager attach-macos \
          --tag "vX.Y.Z" \
          --run-id "<macos-run-id>"
        ```
        This verifies the workflow run, staging draft, commit lineage, strict 4-file set, `metadata.json`, and SHA-256 checksums, uploads `.dmg`, `.zip`, and the updated `sharex-release.json` (preserving `seq`, `channel`, `issued_at`, and existing Linux/Windows entries), updates the release body `### Checksums (SHA-256)` table, and verifies the uploaded digests and body.
   - **Wedged runner sibling-job check:** While monitoring an active release run, compare sibling packaging jobs running on the same runner type (for example `Linux (x64)` vs `Linux (arm64)` or `Windows (x64)` vs `Windows (arm64)`). If one architecture's packaging job sits on `actions/checkout` or runner startup for more than 10 minutes while its sibling on the same runner type finishes in under 2 minutes, cancel and rerun that single wedged job immediately instead of waiting out a 30-minute timeout.
   - **Failure recovery:** If a workflow fails, inspect the failing job log and do not publish the draft.
     - **macOS ARM64 failure:** Fix the issue in `ShareX/macos-builder` or `ShareX/ShareX-Blood`, re-run **ShareX-Blood macOS CI**, and attach the passing run with `release-packager attach-macos` before publishing. Do not publish a release without macOS ARM64 unless the maintainer explicitly approves omitting it.
     - **Required Linux/Windows failure or transient outage:** If Linux, Windows, or Windows ARM64 smoke fails or cannot acquire runners and nothing has been published, fix the root cause (or retry at the next patch version for a runner outage under existing maintainer approval). Never reuse or force-move a failed tag.

7. **Step 7: Verify release assets, manifest, body, and apply channel policy**
   - Inspect the draft release with `gh release view "vX.Y.Z" --repo ShareX/ShareX-Blood --json url,isDraft,isPrerelease,name,assets,body`.
   - Confirm:
     - Title is `ShareX X.Y.Z`.
     - Every uploaded artifact matches `ShareX-Blood-X.Y.Z-<os>-<arch>...` from [references/artifact-naming.md](references/artifact-naming.md) and only tested targets are shipped.
     - `sharex-release.json` is attached and its `artifacts` list, sizes, and lowercase SHA-256 hashes match the uploaded files.
     - Release body embeds the `CHANGELOG.md` section for `X.Y.Z` followed by `### Checksums (SHA-256)` and never links to `https://getsharex.com/changelog`.
   - **Channel policy:**
     - Plain versions, including `0.x`, publish as full releases marked latest:
       ```sh
       gh release edit "vX.Y.Z" --repo ShareX/ShareX-Blood --draft=false --prerelease=false --latest
       ```
     - Tags with a pre-release suffix (`-alpha`, `-beta`, `-rc`) publish as **Pre-release** (`--draft=false --prerelease --latest=false`).
   - Report the final version, commit hash, tag push status, workflow run URL (if used), release URL, verified asset list, and release channel.

## Guardrails

- Never run this release sequence or publish a GitHub Release without explicit maintainer approval.
- Never ship individual per-tool releases or per-tool `release.json` files; ShareX Blood ships combined releases only.
- Never ship downloads for platforms or architectures that were not actually built and verified.
- Never add `.sh`, `.ps1`, or `.py` scripts to automate releases; extend `tools/release` in Blood instead.
- Never link ShareX Blood releases to `https://getsharex.com/changelog` or push entries to `sharex.github.io`.
- Never use bare `gh repo view` without `--repo ShareX/ShareX-Blood`.
- Never force-push branches or overwrite/reuse an existing `vX.Y.Z` tag.
- Never publish without `sharex-release.json` attached and macOS ARM64 attached via `release-packager attach-macos` from `ShareX/macos-builder` (unless the maintainer explicitly approves omitting macOS).
- Abort on detached HEAD, non-SemVer version strings, missing binaries (fewer than 37), failed `verify` checks, or missing `CHANGELOG.md` entry for `X.Y.Z`.

## Known Foot-Guns

- **All 37 `app.rc` files and binary `VERSION` constants must agree:** `release-packager verify` fails if any single binary's `--version` (or `sharex-launcher --sharex-launcher-info`), `binaries/<tool>/app.rc` (`APP_VERSION` and `APP_VERSION_NUMBERS`), or `packaging/windows/ShareX-setup.iss` (`MyAppVersion`) does not match `--version X.Y.Z`.
- **Parallel Blood builds require separate stores:** Use `blood --db .blood/store-<tool>` (and add target suffix when building multiple targets at once) to avoid `source was superseded by a newer owner` cancellations.
- **Windows portable A/B slot layout:** `stage-windows` places `sharex-launcher.exe` at the portable root as `sharex.exe` (alongside `Portable`, `sharex-trigger.exe`, `sharex-native-messaging-host.exe`, `ShareX.ico`, `sharex.png`, and `LICENSE.txt`) and places the real `sharex.exe`, sibling executables, DLLs, and `sharex.png` under `app\` for slot adoption.
- **Inno Setup relative paths:** `ISCC.exe` resolves relative `/D` paths against `packaging/windows/`; always run through `release-packager stage-windows`, which canonicalizes paths to absolute paths before invoking `ISCC.exe`.
- **Linux `RUNPATH` hygiene:** Every Linux binary needing `libwgpu_native.so` must have `$ORIGIN` in `RUNPATH`/`RPATH` and zero absolute host paths (`/home/`, `/Users/`, `/mnt/`, `/tmp/`, `blood-toolchain`). `release-packager verify --os linux` enforces this via `readelf -d`.
- **macOS `x64` ONNX runtime:** Microsoft stopped building ONNX Runtime for Intel Macs after 1.23.2, so that package carries 1.23.2 and the other five carry 1.24.4. Do not raise `API_VERSION` in `pkg/onnx/onnx_shim.c` above 23 while Intel Macs are supported.
- **Fresh icon before Windows builds:** If `docs/assets/ShareX_Logo.png` changed, regenerate `docs/assets/ShareX.ico` and recompile `.res` files before linking Windows executables.

# ShareX Blood Online A/B Updater

Status: normative

ShareX Blood checks GitHub Releases of `ShareX/ShareX-Blood`, downloads and verifies the matching
platform bundle in the background, unpacks it safely into the inactive A/B slot (`slot_a` /
`slot_b`), and asks the user to restart without modal popups. On restart, `sharex-launcher`
verifies the executable's SHA-256 again before launching it and rolls back automatically if the
new version fails twice before confirming health.

## Trust model (matches ShareX Canary)

Public builds match ShareX Canary's current trust level (no release manifest signing key is
created or shipped while waiting for Microsoft approval for ShareX Team signing):

- Maintained HTTPS (`libcurl` on Linux) against the fixed `ShareX/ShareX-Blood` GitHub release
  endpoints (`CURLOPT_SSL_VERIFYPEER=1`, `CURLOPT_SSL_VERIFYHOST=2`, HTTPS-only redirects, max 5).
- Loopback HTTP (`http://127.0.0.1` / `http://localhost`) is refused in the shipped `sharex`
  binary; it exists only inside `updater.UpdateConfig` for isolated local test harnesses.
- All manifest trust checks live in one function (`updater.verify_manifest_trust` in
  `pkg/updater/manifest.blood`) so manifest signing can be added later in a single place.
- Exact download byte size and SHA-256 verification against `sharex-release.json`.
- Launcher SHA-256 re-verification right before starting the executable.

## Schedule, settings, and rate limits

- Automatic checks run **15 seconds** after startup, every **5 hours** while running, and on
  demand from **Settings**, **About**, or `sharex --job` (`CheckUpdate` / `UpdateStatus`).
- Settings in `state.json`: `AutoCheckUpdate` (default `true`), `DisableUpdateCheck` (default
  `false`), `UpdateChannel` (`"stable"` | `"prerelease"`, default `"stable"`), `UpdateProxyUrl`
  (optional proxy URL passed directly to `libcurl`, zero custom CONNECT parsing).
- GitHub API rate limits (`429` or `403` with `Retry-After` or `X-RateLimit-Remaining: 0`):
  waits up to 1 hour (default 1 minute if no reset header is sent) and skips automatic checks
  until then. Non-rate-limit `403` responses are not treated as rate limits. Pressing **Retry**
  bypasses the cooldown.
- Release page URLs are built solely from the validated `tag_name` (`html_url` is ignored).
- Release notes strip CR, control characters (except LF/TAB), and bidi/invisible characters.

## Manifest schema (`sharex-release.json`, schema 1)

Required fields:
- `schema`: `1`
- `product`: `"sharex-blood"`
- `repo`: `"ShareX/ShareX-Blood"`
- `seq`: strictly increasing unsigned integer (`> last_seq`)
- `version`: strict `major.minor.patch[-pre]` (no leading `v`, overflow-safe)
- `channel`: `"stable"` or `"prerelease"`
- `min_updater_version`: version string
- `issued_at`: optional UTC RFC 3339 timestamp (rejected if more than 24 hours in the future)
- `artifacts`: non-empty array of `{ id, kind, os, arch, file, size, sha256 }` with unique IDs,
  plain filenames, bounded sizes (`<= 512 MiB`), and 64 lowercase hex SHA-256 digests.

Durable sequence rule: `.github/workflows/release.yml` serializes production sequence
assignment with a `release-sequence` concurrency group and sets `seq` to
`max(max_previous_manifest_seq, 100 + GITHUB_RUN_NUMBER) + 1`, failing on non-404 manifest fetch
errors so deleting or redrafting releases never reuses an earlier sequence.

## Safe download, unpacking, and slot locking

- Downloads stream directly to a private temporary file (`O_CREAT | O_EXCL | O_NOFOLLOW`, `0600`)
  inside the slot root with a hard byte limit. Any failure or interruption deletes temp files and
  leaves the running slot and `slots.json` untouched.
- `.tar.gz` extraction uses `libarchive` and only allows regular files and directories (refuses
  symlinks, hardlinks, FIFOs, sockets, and devices). Rejects absolute paths, drive letters, `\`,
  `..`, `.`, control characters, and case-insensitive duplicate paths.
- Decompressed bytes are bounded per entry (`256 MiB`) and total (`1 GiB`), including skipped root
  `.` entries. File modes are sanitized to `0755` (if owner-exec set) or `0644` (never setuid,
  setgid, sticky, or world-write).
- All `slots.json` writers (`sharex-launcher`, local-feed staging, `--update-worker`, and primary
  health confirmation) serialize through a short-lived `state.lock`, completely separate from the
  lifetime `running.lock`. `sharex-launcher` reserves and clears `running.slot` under `state.lock`,
  and updater workers check both `running.slot` and `SHAREX_ACTIVE_SLOT` under `state.lock` before
  staging. If `slots.json` commit fails after moving the staged folder, the worker cleans up its
  own rename before releasing `state.lock`.
- On Linux, `--update-worker` validates required runtime files (`libwgpu_native.so`,
  `libonnxruntime.so`) beside the staged `sharex` executable and `sharex-launcher` beside its
  parent directory.
- Default Linux updater folder: `($XDG_DATA_HOME or ~/.local/share)/sharex-blood/updater`.
  Explicitly configured Blood roots (`SHAREX_SLOT_ROOT`, `slot-root`, `UpdateSlotRoot`) are kept;
  the legacy shared `sharex/updater` directory is never adopted or cleared.

## Primary-app health confirmation and rollback

- When `sharex-launcher` boots a `pending` slot, it increments `attempts` before launch and passes
  `SHAREX_PRIMARY_BOOT=1`, `SHAREX_PENDING_SLOT`, `SHAREX_PENDING_VERSION`, and
  `SHAREX_PENDING_SEQ`.
- The launcher never promotes `pending` solely because a child exited `0`. Only the matching
  primary `sharex` process confirms health (`SlotStore.confirm_healthy(slot, version, seq)` under
  `state.lock`) after its main window opens cleanly.
- If a pending version fails or exits without confirming health twice (`max_attempts: 2`), the
  next launch adds it to `failed_versions`, clears `pending`, and returns automatically to the
  previous active slot.

## Install modes and deferred platforms

- **Linux user installs (`~/.local` or explicit `slot_root`):** full background A/B self-update.
- **Linux system installs (`/usr`, `/opt`, Flatpak, Snap):** notify-only with release link.
- **Deferred in this round (notify-only):** Linux AppImage swap, macOS `.app` bundle swap, and
  Windows A/B launcher/installer rollout (tracked separately pending Windows 0.4.0 upgrade test).

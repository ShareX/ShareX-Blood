# ShareX Launcher contract 1

`sharex-launcher` is the small, stable program the user starts to launch ShareX. It picks the right
version from two folders (`slot_a`, `slot_b`), verifies its SHA-256 digest right before launch,
runs it, waits for the primary app to confirm boot health (promoting a waiting update only once
the app reports healthy), and rolls back to the previous slot when a new version fails twice. It
stays separate from `sharex` so `sharex` can be replaced safely.

## Modes

| Started with | What it does |
|---|---|
| `--install [--prefix <dir>]` | **New (Linux non-root only).** Installs the extracted bundle as a user-level A/B slot installation under `<prefix>` (default `$HOME/.local`) using `sharex-blood` names so it coexists with ShareX Canary. Does not count as a boot attempt. |
| `--uninstall [--prefix <dir>] [--purge-data]` | **New (Linux non-root only).** Removes the user-level A/B slot installation, launcher links, desktop entry, and icon. Keeps user settings (`<xdg_data_home>/sharex-blood/sharex`) unless `--purge-data` is passed. Does not count as a boot attempt. |
| `--sharex-launcher-info` (sole argument) | **New.** Prints the launcher version and read-only JSON status of the resolved slot root and slots, then exits `0`. Creates no folders, takes no locks, writes no state, and starts no program. |
| `--tool <id> [args...]` | **New.** Launches an allowlisted sibling ShareX Blood binary (`capture`, `uploader`, `about`, etc., excluding `sharex` and `sharex-launcher`) from the active slot with read-only slot lookup so Windows `Tools\` shortcuts, `SendTo`, and context-menu entries stay on the active slot after updates. Leaves `slots.json`, `running.lock`, and `restart.lock` untouched. Passes remaining bytes through unchanged. |
| Any other arguments (including none, `--version`, `--job`, `-restart-after <pid>`, or non-UTF-8 bytes) | Runs ShareX from the resolved slots. Consumes `-restart-after` (and an optional numeric PID operand) and passes all remaining argument bytes through unchanged. |

**Why window and `--job` modes do not apply:** In ShareX Canary, `sharex-launcher` has no window
and owns no flags except `-restart-after` (which waits on locks before launching ShareX). Because
`sharex` rejects unknown flags, the launcher consumes `-restart-after` (and an optional numeric PID
operand) before spawning `sharex`. `--version`, `--job`, and every other flag belong to `sharex`
itself, so the launcher passes them straight through unchanged.

## `--sharex-launcher-info` output (new)

Read-only UTF-8 JSON on stdout, no byte order mark:

```json
{
  "contract": 1,
  "version": "0.1.0",
  "launcher_path": "/home/user/.local/bin/sharex",
  "slot_root": "/home/user/.local/share/sharex-blood/updater",
  "portable": false,
  "state_exists": true,
  "state_error": null,
  "state": {
    "active": "A",
    "active_version": "0.1.0",
    "active_sha256": "...",
    "active_exe_rel_path": null,
    "last_seq": 0,
    "pending": null,
    "failed_versions": []
  }
}
```

When `slots.json` cannot be read safely (damaged JSON, symlink, wrong owner, world-writable root),
`state` is `null`, `state_error` carries the reason, and the command exits `1` (while also printing
`sharex-launcher: <reason>` to stderr). When `slots.json` does not exist yet on a valid (or missing)
root, `state_exists` is `false`, `state` is `null`, `state_error` is `null`, and exit code is `0`.

## Exit codes and errors

| Exit code | Meaning |
|---|---|
| `0..=255` | Passed through from the launched `sharex` process (on POSIX, killed by a signal or unknown wait status exits `1`). |
| `0` | `--sharex-launcher-info` succeeded. |
| `1` | Launcher error (path resolution, invalid/unsafe slot root or state, digest mismatch, symlink refusal, missing executable, spawn failure, or Windows unverified signature refusal). |

Errors written to stderr always start with `sharex-launcher: `.

## Slot root discovery

Checked in this exact order:

1. **Test/debug override (`SHAREX_SLOT_ROOT`):** In Canary debug builds, a non-empty
   `SHAREX_SLOT_ROOT` wins. Release builds must ignore it. Because Blood v0.0.22 has no build-mode
   intrinsic (`is_debug`), the built `sharex-launcher` binary **never** reads `SHAREX_SLOT_ROOT`.
   `pkg/slots` exposes `slot_root_with_override(launcher, env_override)` so unit tests can verify
   the rule directly.
2. **`slot-root` file beside the launcher:** If `<launcher_dir>/slot-root` exists and is readable,
   trailing `\n` characters are trimmed; if the path is absolute, it is used.
3. **Linux `~/.local` installs:** On Linux, if the launcher path starts with `$HOME/.local`, the
   root is `($XDG_DATA_HOME if non-empty else $HOME/.local/share)/sharex-blood/updater`. Legacy
   shared `sharex/updater` folders are never adopted or cleared.
4. **Launcher's own folder:** Parent directory of the launcher (or `.` when it has none).

## State file (`slots.json`)

Bidirectionally compatible with Canary's `SlotStore` (`crates/sharex-updater/src/slots.rs`):

- `active`: `"A"` or `"B"`
- `active_version`: string (default `"0.0.0"`)
- `active_sha256`: 64-char lowercase hex SHA-256 string or `null` (default `null`)
- `active_exe_rel_path`: relative path string, omitted when absent (`None`)
- `last_seq`: unsigned 64-bit integer (default `0`)
- `pending`: `null` or object with:
  - `slot`: `"A"` or `"B"`
  - `version`: string
  - `seq`: unsigned 64-bit integer
  - `attempts`: unsigned 32-bit integer
  - `max_attempts`: unsigned 32-bit integer (default `2`)
  - `exe_sha256`: 64-char lowercase hex SHA-256 string
  - `exe_rel_path`: relative path string, omitted when absent (`None`)
- `failed_versions`: array of version strings (default `[]`)

Unknown fields and duplicate keys are rejected. Damaged JSON, non-UTF-8 content, invalid hex
digests, or wrong field types are rejected without modifying or overwriting `slots.json`.

Writes are atomic: create `.<slots.json>.new-<pid>-<stamp>-<count>` exclusively with mode `0600`,
write JSON, sync file (`SyncMode.Stable`), close, rename over `slots.json`, and sync the slot root
directory. On failure, the temporary file is removed.

## Locking and lifecycle

- `running.lock` and `restart.lock` live in the slot root (`O_RDWR | O_CREAT`, no truncate,
  close-on-exec) for process lifetime coordination.
- `state.lock` is a separate short-lived exclusive lock held around `slots.json` load, tuple
  recheck, and atomic save by all writers (launcher, local-feed staging, online updater worker,
  and primary app health confirmation).
- If any argument matches `restart-after` after stripping leading `-` or `/` characters (ASCII
  case-insensitive), the launcher waits for an exclusive lock on `restart.lock`, then waits for an
  exclusive lock on `running.lock`, releases `restart.lock`, and owns the state for this run.
- Otherwise it tries non-blocking exclusive locks on `restart.lock` then `running.lock`. If either
  is held (`WouldBlock`), it runs `launch_beside`: reads `running.slot` (defaulting to
  `state.active`), verifies the executable if a digest is recorded (resolving without digest on a
  first start), starts the child, and changes no state.
- On the first launcher:
  1. In portable mode, adopt `<root>/app/<exe>` into the inactive slot if present (saving state
     before renaming `app`).
  2. Call `begin_boot` only for normal window starts (no mode flag or `--background`, optionally
     with `--folder <abs>`): if `pending.attempts >= pending.max_attempts`, push `pending.version`
     to `failed_versions` (if absent), clear `pending`, save state, and fall back to `active`.
     Otherwise validate `exe_rel_path`, increment `pending.attempts`, and save state before launch.
     Non-window runs (`--version`, `--help`, `--job`, `--update-worker`, `--hotkey`,
     `--restart-to-update`, or invalid arguments) run the active slot without incrementing
     `pending.attempts`, clearing `pending`, or setting `SHAREX_PRIMARY_BOOT` / `SHAREX_PENDING_*`.
     `--restart-to-update` is therefore never counted as a boot attempt.
  3. Determine expected SHA-256. In non-portable mode with no recorded digest, hash the resolved
     executable and persist `active_sha256` (first-start rule). In portable mode with no recorded
     digest, refuse with `there is no ShareX under <root> that can be checked; unzip the ShareX zip over this folder again`.
  4. Verify no symlink/junction components at `root` or any component below it, verify the target is
     a regular file, and verify its SHA-256 matches the expected digest right before launch.
  5. Check signature match against the launcher (POSIX: no-op; Windows: see Gaps below, refuses
     until Blood exposes Authenticode verification and file pinning).
  6. When `pending` is `None`, try to collect the inactive slot (`slot_is_free` check, rename to
     `.old-<pid>-<stamp>`, remove tree). Errors during cleanup do not fail the launch.
  7. Write `running.slot` (`slot_a` or `slot_b`).
  8. Spawn child with absolute program path, raw argument bytes unchanged, working directory set
     to the executable's parent directory (fallback slot dir / root) on Unix, and environment:
     - `SHAREX_LAUNCHER_PATH`: launcher path
     - `SHAREX_SLOT_ROOT`: slot root (empty when running without slots)
     - `SHAREX_ACTIVE_SLOT`: `slot_a` / `slot_b` (empty when running without slots)
     - `SHAREX_LAUNCHER_NO_UPDATES`: `""` (or `"1"` when running without slots)
     - `SHAREX_PRIMARY_BOOT`: `"1"` on the primary launcher process (empty on `launch_beside` / fallback)
     - `SHAREX_PENDING_SLOT`, `SHAREX_PENDING_VERSION`, `SHAREX_PENDING_SEQ`: set when booting a
       `pending` slot so the matching primary app can confirm health after its window opens cleanly
     - `PATH`: entries starting with `slot_root` removed (left unchanged if none matched)
  9. Only the matching primary app calls `SlotStore.confirm_healthy(slot, version, seq)` under
     `state.lock` after reaching readiness. The launcher does not blindly promote on exit `0`; a
     pending version that crashes or exits before confirming health retains its incremented
     `attempts` count and rolls back after `max_attempts` (`2`).

## Portable mode

Active for relaxed fallback only when `launcher.parent() == root` and `<root>/Portable` is a
trusted regular file (never a folder, symlink, or reparse point).
- On Windows, the marker is opened with `FILE_FLAG_OPEN_REPARSE_POINT` (rejecting folders and
  reparse points). Drives without `FILE_PERSISTENT_ACLS` (FAT/exFAT) are allowed; on drives with
  persistent ACLs (NTFS/ReFS), the owner SID must match the current user or a trusted system
  account (`LocalSystem`, `Administrators`, `TrustedInstaller`). If attributes, volume flags, or
  the owner cannot be read, the marker is not trusted. The file's DACL is intentionally not checked
  so user-unzipped portable copies in inherited-write folders still work.
- On Linux and macOS, `lstat` must report a regular file owned by the current effective user or
  `root` (`uid 0`).

On Windows, `launcher.parent() == root` without a trusted `Portable` marker still adopts
`<root>/app/` on first start and allows read-only fallback when `check_root()` passed and only
`running.lock` failed (for example a non-admin user running an `/ALLUSERS` install in
`C:\Program Files\ShareX Blood`), or when slots are not set up yet or `adopt_shipped_app` fails.
In that non-marked fallback, `launch_without_slots` keeps strict owner, ACL, and DLL checks via
`slots.run_verified_child`. Both `launch` and `--tool` require `is_portable_folder(root, launcher)`
and a trusted `Portable` marker before falling back after a failed `check_root()` or `load()` or
using relaxed ACL checks (`slots.run_portable_verified_child`), so a `slot-root` file cannot
redirect `--tool` into another folder. When falling back, `launch_without_slots` prints
`sharex-launcher: starting without update slots: <reason>` to stderr, runs `<root>/app/<exe>`
(rejecting symlinks and non-files) or a trusted state-recorded slot whose digest still matches
(never guessing an unrecorded slot), and sets `SHAREX_SLOT_ROOT=""`, `SHAREX_ACTIVE_SLOT=""`, and
`SHAREX_LAUNCHER_NO_UPDATES="1"`.

## Linux user install & uninstall (`--install` / `--uninstall`)

Implemented in Blood inside `binaries/sharex-launcher/install.blood` (Linux non-root only; no
shell installer script). All names use `sharex-blood` so it coexists cleanly with ShareX Canary's
`~/.local/bin/sharex`:

- **Paths** (`prefix` defaults to `$HOME/.local`, `xdg_data_home` defaults to
  `${XDG_DATA_HOME:-$HOME/.local/share}`):
  - `<prefix>/lib/sharex-blood/{sharex-launcher, sharex -> sharex-launcher, sharex-trigger, sharex-native-messaging-host, sharex.png, BloodMono.ttf, LICENSE.txt, slot-root}`
  - `<prefix>/bin/sharex-blood -> <prefix>/lib/sharex-blood/sharex-launcher`
  - `<prefix>/bin/sharex-blood-trigger -> <prefix>/lib/sharex-blood/sharex-trigger` (when present)
  - `<xdg_data_home>/sharex-blood/updater/` (private mode `0700`): `slot_a/`, `slot_b/`,
    `slots.json`, `launcher-path`
  - `<xdg_data_home>/applications/sharex-blood.desktop` (`Exec=<prefix>/bin/sharex-blood %F`,
    `Icon=sharex-blood`, `StartupWMClass=sharex`)
  - `<xdg_data_home>/icons/hicolor/256x256/apps/sharex-blood.png` (when `sharex.png` is present)
- **Safety refusals:**
  - Refuses non-Linux platforms and refuses root (`euid == 0`, directing users to system `.deb` /
    `.rpm` packages).
  - Refuses unsafe `--prefix` values (relative, empty, `/`, `..`, control characters).
  - Refuses self-reinstall when run from `<prefix>/lib/sharex-blood`.
  - Refuses symlink traps along target directories/files and inside the source `app/` bundle tree
    (and refuses special non-regular files in `app/`).
  - Refuses `--install` and `--uninstall` when `<slot_root>/running.lock` is held.
  - Fails closed if an existing `slots.json` is corrupt.
- **Reinstall & anti-rollback:** Loads existing `slots.json` under `state.lock`, swaps the new
  bundle atomically into `slot_a` (restoring the previous `slot_a` on rename failure), clears stale
  `slot_b`, verifies `slot_a/app/sharex` with `SlotStore.verify_executable_at`, resets `pending` to
  `null`, and **preserves** existing `last_seq` and `failed_versions`.
- **Uninstall & `--purge-data`:** Removes bin symlinks, `lib/sharex-blood/`, `slot_root/`, desktop
  entry, and icon without following symlinks (refuses unexpected directories at single-file entries).
  Preserves `<xdg_data_home>/sharex-blood/sharex` unless `--purge-data` is passed.

## Reference and provenance

Reference: `ShareX/ShareX-Canary` commit `eeed78a2729cb8668c70b5257b222263434f28da`:
- `crates/sharex-launcher/src/{main,lib}.rs`, `src/sys/{mod,unix,windows}.rs`, `tests/boot.rs`, `build.rs`
- `crates/sharex-updater/src/{slots,swap,mode,version,manifest,error}.rs`, `src/sys/{mod,unix,windows}.rs`

Golden fixtures in `fixtures/sharex-launcher/` were captured directly from Canary at that commit.

## Known gaps and intentional differences

- **New `--sharex-launcher-info` flag:** Read-only JSON status; Canary has no equivalent flag.
- **No `cfg!(debug_assertions)` in Blood v0.0.22:** The built launcher binary always ignores
  `SHAREX_SLOT_ROOT`. Tests verify the override logic via `pkg/slots` and drive the built binary
  using `slot-root`, `HOME`/`XDG_DATA_HOME`, and `Portable`.
- **SHA-256 uses `std.crypto.Sha256`:** Blood's `std.crypto` is marked pre-alpha and unaudited
  (same implementation used by `binaries/hash-checker`).
- **Owner and world-writable checks on Linux use `std.os.Libc`:** `std.sys.Stat` lacks `uid`, so
  `pkg/slots` calls `std.os.lstat` and `std.os.current_euid()` directly on POSIX.
- **Windows native security bridge (`pkg/slots/win_security.c`):** Implements
  - `SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32)` DLL search path restriction
  - `AttachConsole(ATTACH_PARENT_PROCESS)` parent console attachment
  - Parent-chain reparse-point, owner SID, and DACL write-permission checks
  - DLL/load-directory safety checks
  - Single atomic `CreateFileW(FILE_SHARE_READ | FILE_FLAG_OPEN_REPARSE_POINT)` executable pin +
    BCrypt SHA-256 verification + Canary Authenticode publisher-continuity check
    (`WinVerifyTrust` / `CertNameToStrW`: unsigned launcher accepts unsigned or validly signed
    program; signed launcher requires validly signed program with matching `(subject, issuer)`) +
    `CreateProcessW` launch while pinned
  - On non-Windows hosts, the C bridge compiles as explicit fail-closed stubs.
- **Windows installer and portable layout:** Installer ships `sharex-launcher.exe` as root
  `{app}\sharex.exe` (keeping 0.4.0 desktop, Start Menu, startup, and uninstall icon paths valid),
  places the self-contained app payload under `{app}\app\` (adopted into `slot_b\app\` on first
  start), and keeps `{app}\bin\` for existing `Tools\`, `SendTo`, and Explorer context menu
  shortcuts. Portable ships `sharex-launcher.exe` as root `sharex.exe` beside `Portable` and the
  full payload under `app\`.
- **No Windows or macOS build/runtime test** was performed on this Linux host (no
  `x86_64-w64-mingw32-gcc` or `iscc` installed).
- **Resource/icon metadata:** `binaries/sharex-launcher/app.rc` embeds `ShareX.ico` via
  `ShareX.rc` for Windows builds (per `docs/releases.md`). On Linux, `sharex-launcher --install`
  installs `sharex-blood.desktop` and `sharex-blood.png` into the user's XDG folders; tarball
  packaging copies `sharex.png` and `BloodMono.ttf` into both bundle root and `app/` so slots are
  self-contained.

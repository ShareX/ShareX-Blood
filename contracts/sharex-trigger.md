# ShareX Trigger contract 1

`sharex-trigger` forwards a hotkey capture job, task, workflow, or file path to an already-running
ShareX instance over the single-instance IPC channel (`pkg/instance`). It has no window, never
starts ShareX, never takes the instance lock, and never listens.

## Modes

| Started with | What it does |
|---|---|
| `-h`, `--help`, `-help`, `-?`, `/?`, `/h`, `/help` | Prints usage text on stdout and exits `0`. Wins over version flags even when placed later. |
| `-V`, `--version`, `-version`, `/version` | Prints `sharex-trigger 0.1.0 contract 1` on stdout and exits `0`. |
| `--job` (sole argument) | **New.** Reads one JSON request on stdin, runs the same argument parsing and send path, writes one JSON response on stdout, and exits `0`, `1`, `2`, or `3`. |
| `<region\|-Job\|-task NAME\|-workflow NAME\|FILE...>` (with optional `-portable`, `-p`, `-sandbox`) | Normalizes arguments, derives the instance channel, sends one JSON line, waits for the reply, and exits with the result code. |
| No arguments (or only location flags) | Prints `sharex-trigger: no job or action specified` and usage text on stderr, then exits `2`. |

**Why window mode does not apply:** In ShareX Canary, `sharex-trigger` is a minimal headless client
whose purpose is to forward a hotkey action to an already-running ShareX with minimal startup cost
and no UI dependencies.

**`--job` mode (new):** Canary has no `--job` mode for `sharex-trigger`. Because `--job` is only
recognized when it is the sole argument, `-task --job` still forwards `["-task", "--job"]` as a
task name.

## Command line rules

Matches ShareX Canary (`crates/sharex-trigger/src/main.rs`, `crates/sharex-ipc/src/lib.rs`,
commit `eeed78a2729cb8668c70b5257b222263434f28da`):

- **Location flags (`-portable`, `-p`, `-sandbox`):** `AppPaths::detect` matches any argument whose
  string after trimming leading `-` and `/` characters equals `portable`, `p`, or `sandbox`
  (ASCII case-insensitive), including bare `portable`, `p`, or `sandbox` with no prefix. When
  stripping flags before forwarding, only arguments with at least one leading `-` or `/` are
  removed; bare `portable`, `p`, or `sandbox` selects the channel while still being forwarded
  (matching Canary).
- **Task and workflow names:** After an argument with at least one leading `-` or `/` whose
  trimmed name matches `task` or `workflow` (ASCII case-insensitive), the next argument is treated
  as a literal name. It is never interpreted as help, version, `region`, an option, or a relative
  file path (even if a file with that name exists in the working directory). Bare `task` or
  `workflow` (no leading `-` or `/`) does not protect the next argument (matching Canary).
- **Non-UTF-8 arguments:** Raw OS argument bytes are read via `std.os.args_bytes()`. Any argument
  that is not valid UTF-8 is rejected with `sharex-trigger: argument <N> is not valid UTF-8` on
  stderr and exit code `2` before reading the working directory, detecting folders, or touching any
  socket (the JSON wire channel cannot carry raw non-UTF-8 bytes, so refusing avoids forwarding the
  wrong file or task name).
- **Region alias:** Bare `region` or `--region` (when not a task/workflow name) becomes
  `-RectangleRegion`.
- **Relative path resolution:** Arguments that are not options (not starting with `-`), not task or
  workflow names, not empty, not URLs (no `://`), and not already absolute are joined with the
  current working directory. If the joined path exists (following symlinks), the absolute path is
  sent; otherwise the argument stays as typed.
- **Personal folder detection (`AppPaths::detect`):**
  1. `-sandbox` stops immediately (uses default personal folder, creates no directories).
  2. `-portable` / `-p` CLI flag: `<exe_dir>/ShareX` (or launcher directory when
     `SHAREX_LAUNCHER_PATH` names a valid non-symlink launcher binary; on macOS, the parent of
     `*.app` when inside a bundle).
  3. `Portable` regular file beside the executable (or launcher): `<exe_dir>/ShareX`.
  4. `PersonalPath.cfg` (beside the executable if present, otherwise in the default personal
     folder), with optional UTF-8 BOM stripped, Unicode whitespace trimmed (including U+00A0), and
     `%Name%` folder variable plus `%ENV%` expansion. Known .NET `SpecialFolder` names (all 47,
     ASCII case-insensitive) are looked up first using Canary's Linux, macOS, and Windows tables;
     an unresolved known name stays literal and never falls through to environment variables.
  5. Default personal folder: on Linux, `XDG_DOCUMENTS_DIR` (if absolute, even when `HOME` is
     unset), else `XDG_DOCUMENTS_DIR` in `$XDG_CONFIG_HOME/user-dirs.dirs` (default `~/.config`),
     else `$HOME/Documents`, with `/ShareX` appended. On macOS, `$HOME/Documents/ShareX`. If both
     documents dir and `HOME` are unset, returns empty rather than a relative `ShareX` path.

## Exit codes

| Exit code | Meaning | Stderr / `--job` error code |
|---|---|---|
| `0` | Help, version, or request accepted (`{"ok":true}`) | none |
| `1` | Channel unavailable, permission denied, oversized request, timeout, reply error, invalid/oversized reply, or Windows unverified pipe refusal | `permission-denied` or `failed` |
| `2` | No job/action specified, non-UTF-8 CLI argument, or invalid `--job` request | `no-action`, `bad-request`, or `unsupported-contract` |
| `3` | ShareX is not running (missing socket, stale socket, or connect still `WouldBlock` after 100 ms) | `not-running` |

All CLI error lines on stderr start with `sharex-trigger: `.

## `--job` request and response (new)

Request (UTF-8 JSON on stdin, max 128 KiB, unknown fields rejected):

```json
{ "Contract": 1, "Args": ["-portable", "region"] }
```

Success response (UTF-8 JSON on stdout, no BOM, trailing `\n`):

```json
{ "Contract": 1, "Ok": true, "Action": "forwarded", "Forwarded": ["-RectangleRegion"] }
```

For help or version requests, `"Action"` is `"help"` or `"version"` with `"Message"`.

Error response:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "not-running", "Message": "sharex-trigger: ShareX is not running (...)" } }
```

## Single-instance channel (`pkg/instance`)

Shared package for `sharex-trigger`, `sharex-native-messaging-host`, and Wave 5 `sharex`. Contains
the client side and pure protocol/argument helpers. Listener binding (`Listener::bind`, `serve`) is
intentionally omitted until Wave 5.

- **Instance key:** 64-bit FNV-1a (`0xcbf29ce484222325` offset, `0x100000001b3` prime) over
  `user_id`, `\0`, `personal_folder` (ASCII-lowercased on Windows), `\0`, `sandbox` (one raw byte, `0x00` or `0x01`),
  formatted as 16 lowercase hex digits. On Unix, `user_id` is effective UID (`geteuid(2)`).
  Pinned Canary vector: `instance_key("", "", false) == "d94d12186c0f2fb7"`.
- **Directory choice (Unix):**
  1. `$XDG_RUNTIME_DIR/sharex` if absolute, real directory, owned by us, mode closed to group/others (`mode & 0o077 == 0`).
  2. On macOS: `$HOME/Library/Caches/sharex`; on Linux: `$XDG_CACHE_HOME/sharex` then `$HOME/.cache/sharex` (when owned by us or not yet existing, with owned `$HOME` for the `~/.cache` fallback).
  3. Fallback: `<TMPDIR or /tmp>/sharex-<uid>`.
- **Directory and socket checks (Unix):**
  - Directory is created with mode `0700` when missing; existing directories are never chmodded.
  - Directory must be a real directory (not a symlink), owned by us, with `mode & 0o077 == 0`.
  - `<key>.lock` and `<key>.sock`, if present, must be owned by us.
  - If the preferred directory fails checks and its parent is a real directory owned by us, falls back to sibling `<name>-<uid>` (checked with the same rules).
  - Socket must be a socket (`S_IFSOCK`, not following symlinks), owned by us, with `mode & 0o077 == 0`. A loose socket owned by us is treated as `WouldBlock` (not ready) and retried for up to 100 ms in 10 ms steps, then reported as not running (exit `3`).
- **Wire protocol:** One JSON line terminated by `\n`, max 65,536 bytes (64 KiB):
  - Request: `{"args":["-RectangleRegion"]}\n` (or optional `"activation_token"` when valid: 1..=512 printable ASCII bytes `0x21..=0x7e`; invalid tokens are dropped silently and never logged).
  - Reply: `{"ok":true}\n` or `{"error":"..."}\n`.
  - Total timeout for writing the request and reading the reply: 2 seconds (monotonic deadline with non-blocking socket and `poll(2)`).
  - Activation token privacy: `Request`'s `Show` and `redacted_summary` print `Some(<redacted>)` or `None`, never the token value.

## Reference and provenance

Reference: `ShareX/ShareX-Canary` commit `eeed78a2729cb8668c70b5257b222263434f28da`:
- `crates/sharex-trigger/src/main.rs`
- `crates/sharex-ipc/src/lib.rs`, `src/sys/unix.rs`, `src/sys/windows.rs`
- `crates/sharex-core/src/paths.rs`, `src/sys/mod.rs`, `src/sys/xdg.rs`

Golden fixtures in `fixtures/sharex-trigger/` were captured directly from the compiled Canary
`sharex-trigger` binary at that commit.

## Intentional differences from Canary

- **`--version` line:** Prints `sharex-trigger 0.1.0 contract 1` instead of Canary's
  `sharex-trigger 0.5.1`, following the ShareX Blood contract convention.
- **New `--job` mode:** Sole argument `--job` accepts `{ "Contract": 1, "Args": [...] }` on stdin
  and writes a structured JSON reply on stdout. Canary has no `--job` mode.
- **JSON parse error and timeout wording:** On malformed JSON replies, reports
  `unrecognized reply from the running ShareX: invalid JSON` instead of `serde_json`'s internal
  parser message. On a silent listener after 2 seconds, reports
  `the running ShareX did not answer: timed out` instead of `Resource temporarily unavailable (os error 11)`.
  Valid replies and `{"error":"..."}` / `{"ok":false}` / `{}` / `closed without a message` /
  `message too large` match Canary.
- **Non-UTF-8 CLI arguments rejected:** `sharex-trigger` reads raw argument bytes and exits `2`
  before any folder or socket work when any argument is not valid UTF-8. Canary uses
  `std::env::args()` which panics on invalid UTF-8 on Unix.
- **Old `PersonalPath.cfg` migration skipped in `sharex-trigger`:** Does not migrate legacy
  `~/.local/share/ShareX/PersonalPath.cfg` (`%LocalAppData%\ShareX\PersonalPath.cfg`) to
  `Documents/ShareX/PersonalPath.cfg`. Fine for `sharex-trigger` because an already-running
  ShareX instance owns migration; **required for Wave 5 `sharex`**.
- **Full connection queue exits `3` after 100 ms:** When `connect(2)` keeps returning `WouldBlock`
  / `EAGAIN` (or a socket owned by us has loose permissions), `pkg/instance` retries in 10 ms steps
  for up to 100 ms and then returns `not-running` (exit `3`) instead of hanging.
- **Windows `PersonalPath` registry policy skipped:** Blood v0.0.22 has no Windows registry API.
- **Windows `SHGetKnownFolderPath` approximated:** `documents_dir` on Windows falls back to
  `%USERPROFILE%\Documents` (unverified).
- **`PersonalPath.cfg` special-folder tables:** Matches Canary's 47-name `SpecialFolder` list,
  Linux table (`InternetCache`, `Fonts`, `Templates` with `~/Templates` fallback, `Programs`,
  `StartMenu`, `Startup`, `CommonStartMenu`, `CommonPrograms`, `CommonStartup`,
  `CommonApplicationData`, `ProgramFiles`), macOS table (`InternetCache`, `Fonts`, `Programs`,
  `StartMenu`, `CommonStartMenu`, `CommonPrograms`, `ProgramFiles`, `CommonApplicationData`),
  and Windows table (empty env values treated as unset; unverified on Windows). Known special-folder
  names are resolved before environment variables and never fall through to `%ENV%` when unmatched.
  On Linux, `MyPictures`, `MyVideos`, `MyMusic`, `Desktop`, `DesktopDirectory`, and `Templates`
  read `user-dirs.dirs` via `xdg_user_dir_from_text` (no shell unescaping yet, unlike `dirs-sys`).
  For these folders, a file with Windows line endings is accepted (Canary ignores it), and one
  invalid UTF-8 byte makes the whole file unread.
- **`HOME` unset:** Canary takes the home folder from the system account record. We do not, so
  without `XDG_DOCUMENTS_DIR` as well the request exits `3`. **Required for Wave 5 `sharex`.**
- **Windows folder case in the instance key:** Lowercases ASCII letters only, while Canary
  lowercases all of Unicode. No effect yet, because Windows fails closed; **required before the
  Windows channel works**.

## Missing and untested

- **Windows named pipe (`\\.\pipe\ShareX-<session>-<key>`) with user-SID DACL:** Missing and
  unverified. Blood v0.0.22 does not expose `CreateNamedPipeW`, `CreateFileW` with
  `SECURITY_SQOS_PRESENT | SECURITY_IDENTIFICATION`, `GetNamedPipeServerProcessId`,
  `OpenProcessToken` / `TokenUser`, or `ConvertSidToStringSidW`. On Windows, `pkg/instance` fails
  closed with `Windows named pipe single-instance channel is not yet supported in this Blood version`
  (exit `1`) rather than opening an unverified pipe.
- **macOS build and runtime:** Not tested on this Linux host. The macOS path branches
  (`~/Library/Caches/sharex`, `~/Documents/ShareX`, `.app` bundle parent) are written against
  Canary's rules and Blood's POSIX APIs but have not been executed on macOS.
- **Cross-user foreign-owner rejection:** Real multi-UID ownership checks cannot be exercised
  without a second OS user; `check_private` is unit-tested directly with synthetic UIDs and modes,
  and symlink/non-socket/loose-mode (`0755`, `0666`) checks are tested directly on Linux.
- **Windows resource/icon metadata:** `binaries/sharex-trigger/app.rc` embeds `ShareX.ico` via
  `ShareX.rc` per `docs/releases.md`; not yet compiled with `rc.exe` on Windows.

# ShareX Blood

Status: normative

ShareX rewritten in [Blood](https://github.com/ShareX/blood) as **individual standalone binaries** so ShareX runs in a **multi-process architecture**.

## Purpose & Multi-Process Architecture

- **One standalone binary per tool:** Every ShareX tool (folder indexer, hash checker, QR, image effects, OCR, etc.) is built as its own independent Blood binary, not inside a monolith.
- **Dual execution (standalone + orchestrated):** Every binary MUST be usable both:
  1. **Individually** — executed directly by a user or script from the command line (and with its own Blood `ui` window when interactive).
  2. **Called by ShareX** — spawned and orchestrated as a child process by ShareX, giving ShareX a multi-process architecture where tools are isolated, tested, replaced, and shipped independently without a big-bang rewrite or flag day.
- **Explicit process contracts:** Every binary speaks a versioned stdin/stdout contract documented under `contracts/`:
  - Settings/requests in as JSON on `stdin` (or typed CLI flags/args for direct standalone use).
  - Structured output on `stdout`, human/diagnostic messages on `stderr`, deterministic exit codes for errors.
  - `--version` for capability discovery by ShareX.
  - Preserve raw argument bytes (`std.os.args_bytes()`, `std.path.OsPath`) for paths and handle `EPIPE` cleanly.
- **Golden parity against ShareX Canary:** Each binary is verified against golden inputs and expected outputs captured from `ShareX/ShareX-Canary` under `fixtures/` (recording the source commit). A binary is done when its output matches byte for byte.

## Folder Structure (Blood-Compliant)

Follow `ShareX/blood` workspace, package, and naming conventions (`docs/blood-style.md`, `docs/lexicon.md`):

- `binaries/<kebab-case>/` — one standalone Blood binary package per ShareX tool, matching `ShareX/blood`'s app layout (`package.blood`, `main.blood`, `*_tests.blood` in a `"tests"` batch, optional app-local `assets/`). Folder, package, and binary names align (`binaries/folder-indexer` → `entry: "folder_indexer.main"`).
- `pkg/<snake_case>/` — shared Blood libraries created only at real capability, FFI, or optional-dependency boundaries (flat nouns, no catch-all `util/`/`helpers/`/`common/`). Internal splits inside a package are plain subfolders without a nested `package.blood`.
- `contracts/` — versioned JSON/CLI process contracts shared between ShareX and each binary.
- `fixtures/` — golden inputs and expected outputs captured from ShareX Canary.
- `docs/assets/` — repository-level branding and documentation assets (mirroring `ShareX/blood/docs/assets/`), including `docs/assets/ShareX_Logo.png`.

## Blood Language & Workflow Rules

- **Write Blood only:** Write binaries, libraries, and repo tooling in Blood (or data-in-Blood like `package.blood` / `workspace.blood`), not new `.sh`, `.ps1`, or `.py` scripts.
- **Visibility & ownership:** Write `pub` on exported items and exported `pub struct` fields, and `priv` on hidden items/fields. Zero `unsafe` in `.blood`; clone heap owners explicitly with `.clone()`.
- **Effects at the edges:** Keep core tool logic pure; put filesystem, clock, stdio, process, and network I/O behind `std.sys.*` services so tests inject deterministic layers via `provide`.
- **Pre-alpha, zero back-compat:** No `@deprecated`, legacy wrappers, or dead flags before 1.0. Delete old paths and update contracts, tests, and docs in the same commit.
- **Fix upstream, not only around it:** Record language/compiler patches in `ShareX/blood`'s `PATCHES.md` and offer fixes upstream rather than accumulating workarounds here.
- **Verification loop:** Iterate with `blood test`, and run `blood check`, `blood lint`, and `blood build` before finishing a change. Keep `AGENTS.md` <= 8 KiB with zero broken paths.

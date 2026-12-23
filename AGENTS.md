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
- **Golden parity against ShareX Canary:** Each binary is verified against golden inputs and expected outputs captured from `ShareX/ShareX-Canary` under `fixtures/` (recording the source commit). A binary is done when its output matches byte for byte, except for differences its contract lists on purpose.

## Folder Structure (Blood-Compliant)

Follow `ShareX/blood` workspace, package, and naming conventions (`docs/blood-style.md`, `docs/lexicon.md`):

- `binaries/<kebab-case>/` — one standalone Blood binary package per ShareX tool, matching `ShareX/blood`'s app layout (`package.blood`, `main.blood`, `*_tests.blood` in a `"tests"` batch, optional app-local `assets/`). Folder, package, and binary names align (`binaries/folder-indexer` → `entry: "folder_indexer.main"`).
- `pkg/<snake_case>/` — shared Blood libraries created only at real capability, FFI, or optional-dependency boundaries (flat nouns, no catch-all `util/`/`helpers/`/`common/`). Internal splits inside a package are plain subfolders without a nested `package.blood`.
- `contracts/` — versioned JSON/CLI process contracts shared between ShareX and each binary.
- `fixtures/` — golden inputs and expected outputs captured from ShareX Canary.
- `docs/assets/` — repository-level branding and documentation assets (mirroring `ShareX/blood/docs/assets/`), including `docs/assets/ShareX_Logo.png`.

## Feature Intent, UI Design & Blood Limits

- **Canary gives the intent, Blood builds the tool:** ShareX Canary source (`develop`) is the reference for what a tool is for: features, settings, output, and edge cases. It is not a ceiling. Use what Blood does well to build something better than a copy.
- **Leave Canary alone:** Canary is read-only from here. Do not change it, open issues about it, or wait for it. When Canary has a limitation or lost an older feature, solve it in the Blood tool and note the difference in its contract.
- **Innovate on top, not instead:** New behaviour serves the tool's purpose, is labelled as new in the contract or change notes, and never removes a Canary feature. Output that Canary also produces stays byte-identical, except for differences the contract lists on purpose.
- **The end result is what counts:** How a tool is built is the team's choice: structure, algorithms, libraries, and workflow need not follow Canary's code. Judge the work by what the user gets: every feature works, output is right, and the tool is fast, clear, and reliable when actually run. Decide the method without asking; ask only when the result itself would change.
- **Design freely, drop nothing:** Layout, controls, workflow, and visual style are free to suit Blood's `ui` package. Every Canary feature stays reachable through a visible action, with no hidden right-click menus. Flag any Canary/Blood conflict in the plan or issue.
- **Exhaust Blood first, then grow together:** Try what Blood already offers, including a different UI design. When that cannot deliver the feature, you MUST follow grow-together: fix the limit in `ShareX/blood` (`sharex` branch), one commit per fix with tests and a `PATCHES.md` row, pin the new full commit here, and offer the fix upstream as an issue linking the patch. Do not drop the feature or pile up workarounds here.

## Blood Language & Workflow Rules

- **Write Blood only:** Write binaries, libraries, and repo tooling in Blood (or data-in-Blood like `package.blood` / `workspace.blood`), not new `.sh`, `.ps1`, or `.py` scripts.
- **Visibility & ownership:** Write `pub` on exported items and exported `pub struct` fields, and `priv` on hidden items/fields. Zero `unsafe` in `.blood`; clone heap owners explicitly with `.clone()`.
- **Effects at the edges:** Keep core tool logic pure; put filesystem, clock, stdio, process, and network I/O behind `std.sys.*` services so tests inject deterministic layers via `provide`.
- **Pre-alpha, zero back-compat:** No `@deprecated`, legacy wrappers, or dead flags before 1.0. Delete old paths and update contracts, tests, and docs in the same commit.
- **Check ports against the original:** For small pure functions and stdout-only tools, Blood Anything can compare a port with Canary's code. It is an optional outside developer tool, pinned in `docs/porting.md`, never a dependency and never a replacement for `fixtures/`.
- **Verification loop:** Iterate with `blood test`, and run `blood check`, `blood lint`, and `blood build` before finishing a change. Keep `AGENTS.md` <= 8 KiB with zero broken paths.

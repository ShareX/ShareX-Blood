# ShareX Trigger fixtures

Captured from `ShareX/ShareX-Canary` commit `eeed78a2729cb8668c70b5257b222263434f28da` by building
`sharex-trigger` into a temporary scratch target directory (leaving `ShareX-Canary` untouched) and
running it against isolated temporary `XDG_RUNTIME_DIR`, `HOME`, `XDG_CACHE_HOME`,
`XDG_CONFIG_HOME`, `XDG_DOCUMENTS_DIR`, working directory, and mock Unix domain sockets. The
scratch target directory was deleted immediately after capture.

Machine-specific temporary paths and keys are replaced with placeholders (`<RUNTIME>`,
`<SOCK_DIR>`, `<HOME>`, `<CACHE>`, `<CONFIG>`, `<DOCS>`, `<PERSONAL>`, `<CWD>`, `<KEY>`,
`<SANDBOX_KEY>`).

| File | Contents |
|---|---|
| `cli_cases.json` | Exit codes, stdout, and stderr for help, version, and missing-action variants. |
| `forward_cases.json` | Exact JSON request lines received by the mock socket for region aliases, location stripping, task/workflow names, and path resolution. |
| `reply_cases.json` | Exit codes, stdout, and stderr for ok, error, `ok: false`, empty object, garbage, closed socket, oversized reply, 2-second timeout, missing socket, stale socket, non-socket file, oversized request, and loose (`0755`) directory fallback. |
| `instance_keys.json` | FNV-1a 64-bit instance keys, including Canary's pinned empty-input vector `d94d12186c0f2fb7`. |

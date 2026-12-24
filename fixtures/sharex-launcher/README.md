# ShareX Launcher fixtures

Captured from `ShareX/ShareX-Canary` commit `eeed78a2729cb8668c70b5257b222263434f28da` by building
`sharex-launcher` (`cargo build --locked -p sharex-launcher`) into a scratch target folder and
running it against temporary roots with isolated `HOME` and `XDG_DATA_HOME`.

| File | Scenario |
|---|---|
| `fresh.json` | State written after the first non-portable start remembers `slot_a/sharex`'s SHA-256. |
| `pending.json` | Staged update in `slot_b` (`0.3.0`, `seq: 17`, `attempts: 0`). |
| `one_failure.json` | After the first launch of `pending` exited `1` (`attempts: 1`). |
| `two_failures.json` | After the second launch of `pending` exited `1` (`attempts: 2`). |
| `rolled_back.json` | After the third launch added `0.3.0` to `failed_versions`, cleared `pending`, and ran `slot_a`. |
| `promoted.json` | After a pending `slot_b` update exited `0` and became `active`. |
| `portable_adopted.json` | After portable mode moved `app/sharex` into `slot_b/app/sharex` with `active_exe_rel_path: "app/sharex"`. |
| `errors.json` | Exact exit codes and stderr messages emitted by Canary on refusal/error paths. |

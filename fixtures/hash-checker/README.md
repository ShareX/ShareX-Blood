# Hash Checker fixtures

Captured by running the real code of ShareX Canary: `crates/sharex-tools/src/hash_checker.rs` at commit
`574059761` (unmodified in the checkout), with `crc32fast` 1.5.6, `md-5` 0.11.0, `sha1` 0.11.0,
`sha2` 0.11.3 and `digest` 0.11.3, the versions in Canary's `Cargo.lock`.

## Method

1. Copy that one source file and Canary's `Cargo.lock` into a new temporary Cargo project outside every
   repository. The file needs only the five crates above, `anyhow` and, for the output, `serde_json`.
2. Append a capture function to the copy, so it can also call the private `percentage`, and call it from
   `main`. It writes its input files into the temporary folder.
3. Run it with `cargo run` and keep standard output as `cases.json`.

Nothing was built or written inside the Canary checkout.

## `cases.json`

- `algorithms`, `default`: the names in window order, and the one selected at start.
- `files`: one row per size. Byte `i` of a file is `i % 251`. The sizes sit around the SHA padding
  edges, Canary's 8 KiB read chunk and Blood's 64 KiB one. `hashes` follows `algorithms`.
- `texts`: text (non-ASCII, line endings, a byte order mark, a NUL) hashed as UTF-8.
- `comparisons`: `result` against `target`; `outcome` is `match`, `differ` or `none` (nothing to compare).
- `percentages`: Canary's progress value for `read` bytes of `len`.
- `runs`: `hash_file` with SHA-256, asked to cancel from poll number `cancelAfter` on (the first poll is
  number 0). `lastReport` is the last progress value, or null when none was sent. Reports in between
  depend on the machine's speed, so they are not captured.

Do not edit `cases.json` by hand: capture it again and name the new commit.

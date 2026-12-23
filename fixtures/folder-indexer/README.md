# Folder Indexer fixtures

Captured from the real indexer of ShareX Canary: `crates/sharex-tools/src/directory_indexer.rs`
at commit `57405976191d4c0016de985d4dc45705eb9aae6a`, with `icu_collator` 2.4.1 (CLDR 49, Unicode 18).

- `trees.json`: every folder tree, as a list of entries. `folder`, `file` (content is `size` zero
  bytes, written sparse), `link` (symbolic link to `target`) and `locked` (a folder nobody may read).
  Each tree is built under `/tmp/sharex-indexer/<tree>`.
- `cases.json`: one row per run. Settings that are not listed have their default, except `AddFooter`,
  which is off unless a row turns it on. A row has either `expected` (a file) or `error` (the message).
- `expected/`: the exact bytes. The footer time, the only part that changes between runs, reads
  `2000-01-02 at 03:04:05 UTC`: run the binary's core with that clock.

Names that the collation calls equal keep the disk's listing order in Canary, so the sorting trees hold
only one of each. Do not edit these files by hand: capture them again and name the new commit.

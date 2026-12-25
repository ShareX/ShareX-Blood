# Remote Browser golden fixtures

Reference: ShareX Canary (`crates/sharex-uploaders/src/remote_storage.rs`, `remote_storage_s3.rs`).

Verified behaviors in `pkg/upload/upload_tests.blood` and `binaries/remote-browser/remote_browser_tests.blood`:
- Prefix normalization (`\a\b` -> `a/b/`, root -> `""`), parent path navigation, `s3://bucket/prefix/` display path
- Folders-first, case-insensitive sorting with marker deduplication
- Name validation rejecting blank, `.`, `..`, `/`, `\`
- `--job` `List`, `CreateFolder`, `Rename`, `Delete`, `Url`, and `Download` against stub HTTP client

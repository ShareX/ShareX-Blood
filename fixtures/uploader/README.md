# Uploader golden fixtures

Reference: ShareX Canary (`crates/sharex-uploaders/src/s3.rs`, `file_hosts.rs`, `tests/it/s3.rs`).

Verified vectors in `pkg/upload/upload_tests.blood` and `binaries/uploader/uploader_tests.blood`:
- Official AWS S3 SigV4 PUT Object test vector (`2013-05-24T00:00:00Z`, `AKIAIOSFODNN7EXAMPLE`, expected signature `98ad721746da40c64f1a55b78f14c238d841ea1380cd77a1b5971af0ece108bd`)
- All 26 Canary S3 endpoint presets in exact order
- `ListObjectsV2` XML response with URL-encoded keys, common prefixes, truncation, and error XML rejection
- `img.fish` multipart POST (`length`, `x-api-key`, `Accept: application/json`, `link` + `destroy`)
- Unknown destination keys preserved verbatim in `UploadersConfig.json`

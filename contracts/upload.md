# Upload shared library (`pkg/upload`)

Shared pure-Blood library for ShareX Blood's network tools (`uploader`, `remote-browser`, `analyze-image`, and `sharex` upload settings).

## Scope (Mike, 24 Dec 2026)

- **Destinations implemented:** **img.fish** and **Amazon S3** (including S3-compatible services), matching ShareX Canary (`crates/sharex-uploaders/src/file_hosts.rs`, `s3.rs`, `remote_storage_s3.rs`, `config.rs`, `url.rs`).
- **Destinations left out on purpose:** every other image, text, file, URL shortener and sharing host, custom uploaders, FTP/FTPS/SFTP, and OAuth account sign-ins. Unknown fields in `UploadersConfig.json` are preserved untouched on load and save.
- **Transport:** Blood's own `pkg/http` and `pkg/tls` (TLS 1.3). Both `img.fish` and `s3.amazonaws.com` negotiate TLS 1.3.

## Security notice

Blood's `pkg/tls` and `std.crypto` were reviewed in-house by our team (639 TLS tests + 48 HTTP/TLS client tests passing; no security defects found in client certificate/signature verification, redirect cross-origin header stripping, or HTTPS downgrade refusal). This internal review is **not** an independent third-party security audit. Secrets (API keys, S3 secret keys, Authorization headers, query keys) are redacted from logs, error messages, and `--job` outputs.

## Public surface

- `upload.url_*`, `upload.combine`, `upload.fix_prefix`, `upload.xml_encode`, `upload.redact_url`, `upload.redact_urls`, `upload.base64_encode`, `upload.mime_type`, `upload.utc_parts`
- `upload.ImgFishSettings`, `upload.AmazonS3Settings`, `upload.S3StorageClass`, `upload.S3Endpoint`, `upload.s3_endpoints`, `upload.s3_endpoint_for`, `upload.UploadersConfig`, `upload.load_config`, `upload.save_config`
- `upload.build_multipart`
- `upload.create_signed_headers`, `upload.resolve_region`, `upload.create_request_data`, `upload.get_upload_path_at`, `upload.generate_url`, `upload.try_get_object_key`, `upload.preview_url_at`, `upload.parse_list_objects_response`, `upload.s3_upload`, `upload.s3_upload_object`, `upload.s3_delete_object`, `upload.s3_list_objects_max`, `upload.s3_download_object`, `upload.s3_copy_object`
- `upload.imgfish_upload`, `upload.imgfish_upload_at`
- `upload.RemoteItem`, `upload.normalize_directory_path`, `upload.parent_path`, `upload.display_path`, `upload.validate_name`, `upload.items_from_listing`, `upload.storage_*`

## Limits and safe handling

- Downloads: at most 512 MiB. Listings: at most 1,000 pages or 100,000 objects; a repeated page token is refused.
- `save_config` keeps unknown fields at every level, refuses to replace a file that is not a valid JSON object, and writes atomically with owner-only permissions (`upload.write_private_file`, `upload.merge_json_objects`).
- The multipart boundary never occurs in the sent data. File names and content types cannot add header lines.
- Links returned by img.fish are accepted only as `http` or `https` addresses.
- Bucket and endpoint names may hold host characters only.
- Folder rename and delete refuse the bucket root. Names that are unsafe on a local disk are left out of listings.
- Settings folder: `sharex-blood/uploader` under `%LOCALAPPDATA%` on Windows, under `$XDG_DATA_HOME` or `~/.local/share` elsewhere.

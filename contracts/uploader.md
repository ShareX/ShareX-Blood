# Uploader contract 1

`uploader` uploads files, text, and clipboard content to **img.fish** and **Amazon S3** (including S3-compatible endpoints), with its own standalone Blood Sheet window, direct CLI, and `--job` JSON mode. It requires no running `sharex` process.

Reference: ShareX Canary (`crates/sharex-uploaders/src/file_hosts.rs` `imgfish_at`, `s3.rs`, `config.rs` `ImgFishSettings` & `AmazonS3Settings`, `tests/it/s3.rs`).

## Destination scope (Mike, 24 Dec 2026)

- **Implemented:** **img.fish** (optional API key, file ID length 8..32, link + deletion link) and **Amazon S3** (all 26 endpoint presets + custom endpoints, region auto-detection, path style / dotted buckets, object prefix with date tokens, custom CNAME domain, storage class `STANDARD` / `STANDARD_IA` / `ONEZONE_IA` / `INTELLIGENT_TIERING`, public ACL, signed payload, multipart upload with automatic abort on failure, extension stripping for image/video/text, live preview URL, and `DeleteObject`).
- **Left out on purpose:** every other image, text, file, URL shortener and sharing host, custom uploaders, FTP/FTPS/SFTP, and OAuth account sign-ins. Any other destination keys already present in `UploadersConfig.json` are preserved untouched on load and save.

## Transport & security notice

Uses Blood's own `pkg/http` and `pkg/tls` (TLS 1.3; both `img.fish` and `s3.amazonaws.com` negotiate TLS 1.3). Reviewed in-house (639 TLS tests + 48 HTTP/TLS tests passing); **not** an independent third-party audit. API keys and S3 secret keys are never written to logs, error messages, or `--job` responses. The window covers the img.fish key and both S3 keys until **Show** is pressed or the field is edited. Settings are written to a file only the user can read, by atomic replacement; fields this version does not know are kept, and a damaged settings file is never overwritten.

## Modes

| Command | What it does |
| --- | --- |
| `uploader [FILE] [--start] [--personal-folder DIR]` | Opens the Blood Sheet window (optional file queued for upload). `--start` uploads the file as soon as the window is open. After every successful upload the window copies the link to the clipboard and records the upload in `History.db` (updating a matching un-uploaded capture row or appending a new row). |
| `uploader --clipboard [--personal-folder DIR]` | Opens the Blood Sheet window and immediately uploads from the system clipboard. Inside the window, press **Upload clipboard** or **Ctrl+Shift+V** (plain **Ctrl+V** keeps pasting into text fields). |
| `uploader upload FILE [options]` | Uploads `FILE` to the selected destination (`--dest imgfish\|s3`, `--json`, `--personal-folder DIR`). |
| `uploader clipboard [options]` | Uploads the system clipboard to the selected destination (`--dest imgfish\|s3`, `--json`, `--personal-folder DIR`). Detects content in priority order: image (`clipboard-YYYYMMDD-HHMMSS.<ext>`), copied file(s), then UTF-8 text (`paste.txt`). Fails with `clipboard-empty` when empty. |
| `uploader text TEXT [options]` | Uploads UTF-8 text as `--name NAME` (default `paste.txt`). |
| `uploader delete-s3 KEY [options]` | Deletes an S3 object key using the configured S3 settings. |
| `uploader preview-s3 [--file NAME]` | Prints the S3 preview URL for `NAME` (default `example.png`). |
| `uploader --job` | Reads one JSON request on stdin, writes one JSON response on stdout. |
| `uploader --version`, `-V` | Prints `uploader 0.1.0 contract 1`. |
| `uploader --help`, `-h` | Prints usage. |

Exit codes: `0` success, `1` runtime/upload failure, `2` usage or contract error.

## Job mode (`--job`)

Request (max 64 KiB):

```json
{ "Contract": 1, "Action": "UploadFile", "Destination": "ImgFish", "File": "/path/to/shot.png", "PersonalFolder": "" }
```

Actions:
- `UploadFile`: requires `File`, optional `Destination` (`ImgFish` or `AmazonS3`, defaults to saved destination), optional `PersonalFolder`.
- `UploadClipboard`: reads the system clipboard in priority order (image > files > text > empty). Optional `Destination`, optional `FileName` (overrides generated image name or default `paste.txt`), optional `PersonalFolder`. Multiple copied files return `"Url"` (first link) plus `"Urls"` (all links).
- `UploadText`: requires `Text`, optional `FileName` (default `paste.txt`), optional `Destination`, optional `PersonalFolder`.
- `DeleteS3`: requires `Key`, optional `PersonalFolder`.
- `PreviewS3`: optional `FileName` (default `example.png`), optional `PersonalFolder`.
- `ConfigStatus`: returns whether `ImgFish` and `AmazonS3` are ready (never returns keys).

Success response:

```json
{ "Contract": 1, "Ok": true, "Action": "UploadFile", "Destination": "ImgFish", "Url": "https://img.fish/abcdefgh", "DeletionUrl": "https://img.fish/d/xyz", "Status": 200 }
```

Error response:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "upload-failed", "Message": "..." } }
```

Error codes: `bad-request` (exit 2), `unsupported-contract` (exit 2), `invalid-config` (exit 1), `clipboard-empty` (exit 1), `clipboard-too-large` (exit 1), `unsupported` (exit 1), `io-error` (exit 1), `upload-failed` (exit 1).

## Clipboard behavior (new in Blood)

- Priority order: (1) image bytes (Linux: `image/png`, `image/bmp`, `image/webp`, `image/jpeg`, `image/gif` via `ui.desktop.clipboard_read_format`; Windows/macOS: `ui.desktop.clipboard_read_png`), (2) copied file paths (Linux: `text/uri-list` with `file://` percent-decoding; Windows/macOS: `ui.desktop.clipboard_read_files`), (3) text (`text/plain;charset=utf-8`, `UTF8_STRING`, `CF_UNICODETEXT`, `public.utf8-plain-text`, `text/plain`, `TEXT`, `STRING`, `CF_TEXT`; GUI also falls back to `host_clipboard_read` if format listing returns empty), (4) empty error `"Clipboard has no image, file, or text to upload."`.
- On macOS, clipboard reads run on the main UI thread inside the window (`NSApp` guard).
- Every successful clipboard upload records a row in `History.db` (`Image` for clipboard images with empty `file_path`, `File`/`Image`/etc. with local `file_path` for copied files, `Text` with empty `file_path` for clipboard text) and respects the damaged-config fail-closed guard.

## Canary feature matrix

| Canary feature | State |
| --- | --- |
| img.fish multipart upload (`length` 8..32, optional `x-api-key`, `link` + `destroy`) | Implemented |
| Amazon S3 SigV4 signing (official AWS PUT vector verified) | Implemented |
| Amazon S3 all 26 endpoint presets + custom S3-compatible endpoints | Implemented |
| Amazon S3 virtual-hosted & path-style (auto on dotted buckets) | Implemented |
| Amazon S3 `ObjectPrefix` date tokens (`%y`, `%yy`, `%mo`, `%d`, `%h`, `%mi`, `%s`, `%unix`) | Implemented |
| Amazon S3 Custom CNAME, StorageClass, SetPublicACL, SignedPayload, Multipart upload + abort | Implemented |
| Amazon S3 RemoveExtension (Image / Video / Text) & live Preview URL | Implemented |
| Amazon S3 `DeleteObject` | Implemented |
| Preserve unknown keys in `UploadersConfig.json` | Implemented |
| Standalone GUI (Drag & Drop, file dialog, settings, response URL, dark/light) | Implemented |
| Other upload destinations / OAuth / custom uploaders | Left out on purpose (Mike, 24 Dec 2026) |

# Remote Browser contract 1

`remote-browser` browses and manages objects in **Amazon S3** (and S3-compatible) buckets, with its own standalone Blood Sheet window, direct CLI, and `--job` JSON mode. It requires no running `sharex` process.

Reference: ShareX Canary (`crates/sharex-uploaders/src/remote_storage.rs`, `remote_storage_s3.rs`).

## Scope (Mike, 24 Dec 2026)

- **Implemented:** **Amazon S3** remote storage (`ListObjectsV2` with `/` delimiter, folders-first case-insensitive sorting, upload, download, create folder marker, file rename + recursive folder rename with rollback on copy failure, file delete + recursive folder delete, public URL generation, and `s3://bucket/prefix/` display path). Reads `AmazonS3Settings` from `UploadersConfig.json` in the shared uploader personal folder.
- **Left out on purpose:** FTP, FTPS, and SFTP accounts (per Mike's 24 Dec 2026 destinations scope).

## Transport & security notice

Uses Blood's own `pkg/http` and `pkg/tls` (TLS 1.3) via `pkg/upload`. Internal review complete; **not** an independent third-party audit. S3 secret keys never appear in logs, errors, or `--job` responses.

## Safety limits (differences from Canary)

- Delete asks for confirmation in the window, naming the file or folder. The command line and `--job` do not ask.
- The bucket root can never be deleted or renamed. Folder operations stop, without changing anything, when a listing holds keys that cannot be addressed safely.
- Names that are unsafe as a file or folder name (path separators, `.`, `..`, control characters) are left out of listings.
- Renaming to the same name changes nothing.
- One download is at most 512 MiB. One listing is at most 1,000 pages or 100,000 objects, and a server that repeats a page token is refused.

## Modes

| Command | What it does |
| --- | --- |
| `remote-browser [--path PREFIX] [--personal-folder DIR]` | Opens the Blood Sheet window at `PREFIX`. |
| `remote-browser list [PREFIX] [--json]` | Lists direct children (folders first, then files). |
| `remote-browser upload LOCAL_FILE [--dir PREFIX] [--name NAME] [--json]` | Uploads a local file into `PREFIX`. |
| `remote-browser download REMOTE_KEY LOCAL_FILE [--json]` | Downloads an S3 object to `LOCAL_FILE`. |
| `remote-browser mkdir PREFIX NAME [--json]` | Creates an empty folder marker object `PREFIX/NAME/`. |
| `remote-browser rename REMOTE_KEY NEW_NAME [--folder] [--json]` | Renames a file or folder (copy + delete with rollback). |
| `remote-browser delete REMOTE_KEY [--folder] [--json]` | Deletes a file or recursively deletes a folder. |
| `remote-browser url REMOTE_KEY` | Prints the public URL for `REMOTE_KEY`. |
| `remote-browser --job` | Reads one JSON request on stdin, writes one JSON response on stdout. |
| `remote-browser --version`, `-V` | Prints `remote-browser 0.1.0 contract 1`. |

Exit codes: `0` ok, `1` runtime/S3 failure, `2` usage/contract error.

## Job mode (`--job`)

Actions (`Contract: 1`, optional `PersonalFolder`):
- `List`: `{ "Contract": 1, "Action": "List", "Path": "shots/" }`
- `Download`: `{ "Contract": 1, "Action": "Download", "Path": "shots/a.png", "File": "/tmp/a.png" }`
- `Upload`: `{ "Contract": 1, "Action": "Upload", "Path": "shots/", "File": "/tmp/a.png", "Name": "a.png" }`
- `CreateFolder`: `{ "Contract": 1, "Action": "CreateFolder", "Path": "shots/", "Name": "2026" }`
- `Rename`: `{ "Contract": 1, "Action": "Rename", "Path": "shots/a.png", "IsFolder": false, "NewName": "b.png" }`
- `Delete`: `{ "Contract": 1, "Action": "Delete", "Path": "shots/a.png", "IsFolder": false }`
- `Url`: `{ "Contract": 1, "Action": "Url", "Path": "shots/a.png" }`

## Canary feature matrix

| Canary feature | State |
| --- | --- |
| S3 directory listing (`ListObjectsV2`, folders first, case-insensitive sort) | Implemented |
| Up / parent path navigation & `s3://bucket/prefix/` display path | Implemented |
| File upload (single/multipart via `pkg/upload`) & Drag & Drop | Implemented |
| File download to local path | Implemented |
| Create folder marker (`prefix/name/`) | Implemented |
| File rename & recursive folder rename with rollback on copy error | Implemented |
| File delete & recursive folder delete | Implemented |
| Copy / Open public file URL | Implemented |
| Name validation (rejects empty, `.`, `..`, `/`, `\`) | Implemented |
| FTP / FTPS / SFTP providers | Left out on purpose (Mike, 24 Dec 2026) |

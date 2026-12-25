# History contract 1

`history` is a standalone ShareX Blood tool backed by `pkg/history` and Blood's own pure-Blood SQLite 3 engine (`pkg/bsqlite`). It opens, queries, edits, deletes, restores, imports, and summarizes ShareX `History.db` files using the same table schema, WAL mode, `.NET` round-trip date text, `Tags` JSON format, and `NULL` rules as ShareX Canary (`08df9b4ce8c361e8b35231beebb5124737eaf144`).

It needs no running ShareX.

| Started with | What it does |
|---|---|
| No arguments, or window options | Opens its standalone Blood Sheet window (960x680 default, usable down to 740x540) |
| `--list [filters]` | Lists matching history entries (text table by default, JSON with `--json`) |
| `--stats` | Prints the ShareX `OutputStats` plain-text report to stdout |
| `--stats-json` | Prints the Stats dashboard JSON summary to stdout |
| `--snapshot OUT` | Writes a consistent standalone copy of `History.db` to `OUT` (must not exist) |
| `--add [fields]` | Appends a new history item (flags or JSON on stdin) |
| `--edit ID [fields]` | Updates an existing history item by `Id` |
| `--delete ID... [--with-files]` | Deletes one or more items by `Id` (and optionally their files on disk) |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `history 0.1.0 contract 1` |

Diagnostics and error messages go to stderr.

## Database compatibility and safety

`History.db` uses ShareX Canary's exact schema:

```sql
CREATE TABLE IF NOT EXISTS History (
    Id INTEGER PRIMARY KEY AUTOINCREMENT,
    FileName TEXT,
    FilePath TEXT,
    DateTime TEXT,
    Type TEXT,
    Host TEXT,
    URL TEXT,
    ThumbnailURL TEXT,
    DeletionURL TEXT,
    ShortenedURL TEXT,
    Tags TEXT
);
CREATE INDEX IF NOT EXISTS idx_history_datetime_id ON History (DateTime DESC, Id DESC);
```

- **Opening:** Read-only commands (`--list`, `--stats`, `--stats-json`, `--snapshot`, and read-only `--job` actions) open with `bsqlite.Database.open` and never migrate, vacuum, or rewrite the database. Write commands open with `bsqlite.Database.open_rw`, set `busy_timeout = 5000ms`, and execute `PRAGMA journal_mode = WAL; PRAGMA synchronous = NORMAL;` plus `CREATE TABLE IF NOT EXISTS` and `CREATE INDEX IF NOT EXISTS` only when initializing or writing.
- **Format rules:** Empty strings are stored as `NULL` in SQLite. Dates use `.NET` round-trip format (`YYYY-MM-DDTHH:MM:SS.fffffff+HH:MM`, 7 fractional digits) with the local timezone offset for newly added and imported rows (matching ShareX Canary); imported files use the file's modified timestamp when available, and Stats "today" uses local time. Because SQLite sorts `DateTime` as text, databases mixing offsets can sort or date-filter across offsets differently. `Tags` stores a JSON object with sorted keys (`BTreeMap<String, Option<String>>` order); valueless flags such as `Favorite` serialize as `null` (`{"Favorite":null}`).
- **Concurrency:** When another process (such as `sqlite3` or ShareX) holds a write lock past `busy_timeout`, operations fail cleanly with exit code `3` (`database is locked`) and never drop or corrupt rows. Delete-with-files acquires `BEGIN IMMEDIATE` before removing the file on disk and only removes regular files or symlinks (never directories).
- **URL and folder opening safety:** Opening URLs from the database only allows `http://` and `https://` with a non-empty host and no whitespace, control characters, backslashes, or leading `-`. Opening a folder requires an existing directory on disk.
- **Detached launches:** Files, folders, URLs, and sibling tools spawn detached (`std.sys.spawn_io` with `own_group`, `reset_sigpipe`, `detached`, and a 300 ms start-failure check) on Linux, macOS, and Windows so the window never freezes and child tools are never killed after 5 s. Sibling lookup checks both the executable folder and `bin/` with `.exe` on Windows; `Upload file` passes `FILE --start` and `Pin to screen` passes `--file FILE`.
- **Error reporting:** Clipboard text writes check `ui.WindowHost.clipboard_write != 0` before showing `"Copied"`. Rename uses only the last extension in the file name (preserving dotfiles and `.tar.gz`), closes silently when unchanged, uses a no-replace link+remove rename, and rolls back the file on disk if the database update fails (or reports the exact current path if rollback fails). Multi-item delete-with-files reports exactly which IDs were deleted and which failed, and always reloads the list.

## Settings persistence

History stores its settings atomically in its own JSON file, `HistorySettings.json`, located beside `History.db` in the ShareX folder (`%USERPROFILE%/Documents/ShareX/HistorySettings.json` on Windows, `$XDG_DOCUMENTS_DIR/ShareX/HistorySettings.json` or `$HOME/Documents/ShareX/HistorySettings.json` on Unix by default). It never writes into `ApplicationConfig.json`.

- Top-level keys: `HistorySettings`, `ImageHistorySettings`, `TaskViewMode` (`ListView` by default, or `ThumbnailView`), plus any unknown keys preserved verbatim.
- `HistorySettings` uses Canary's exact PascalCase keys: `RememberWindowState`, `WindowState` (`Location`, `Size`, `IsMaximized`), `SplitterDistance`, `RememberSearchText`, `SearchText`, `Favorites`, `HistoryListWidth`, `PreviewBelowList`, `HistoryListHeight`, `Columns` (array of `{ Name, Visible, Width }`), and preserves unknown keys verbatim (including inside `WindowState` and `Columns`).
- `ImageHistorySettings` uses Canary's exact PascalCase keys: `RememberWindowState`, `WindowState`, `ThumbnailSize` (`Width`, `Height`), `ThumbnailHeaderPosition` (`None`, `Top`, `Bottom`), `MaxItemCount`, `AutoLoadMoreItems`, `FilterMissingFiles`, `ImageOnly`, `RememberSearchText`, `SearchText`, `Favorites`, and preserves unknown keys verbatim (including inside `WindowState`).
- One History uses both groups. `HistorySettings` gives the search text, Favorites, window and columns. `ImageHistorySettings` gives the thumbnail size and title, the batch size, automatic loading and `FilterMissingFiles` for every view; its `ImageOnly`, `RememberWindowState`, `WindowState`, `RememberSearchText`, `SearchText` and `Favorites` values are kept on disk but not used.
- `TaskViewMode` keeps the last used view. The preview beside the grid starts closed, as in Canary.
- If an existing non-empty `HistorySettings.json` fails to parse or decode as UTF-8, it is renamed to `HistorySettings.json.bak` before the first save replaces it.
- Writes use `std.sys.Fs.write_atomic_os`.

### Known differences from ShareX Canary

1. **`PRAGMA temp_store = MEMORY;` is omitted.** `bsqlite` intentionally rejects `temp_store = MEMORY` because large sorts may spill to an unlinked file. This does not change the on-disk database format.
2. **`snapshot` copies inside a read transaction instead of `VACUUM INTO`.** `bsqlite` supports `VACUUM MAIN` only, not `VACUUM INTO`. `pkg/history` opens the source read-only, reads all rows inside one consistent transaction, refuses if the target path already exists, creates a fresh WAL-mode database with Canary's schema, inserts all rows preserving their original `Id` and `sqlite_sequence` value, and runs `PRAGMA wal_checkpoint(TRUNCATE)` before closing so the main file alone is a complete standalone copy. Partial outputs are removed on failure.
3. **Separate settings file (`HistorySettings.json`).** Instead of modifying ShareX's shared `ApplicationConfig.json`, History stores `HistorySettings`, `ImageHistorySettings` and `TaskViewMode` in `HistorySettings.json` beside `History.db` using Canary's PascalCase key names.
4. **Copy file and Copy image on Linux.** Both buttons are enabled and call `ui.desktop.clipboard_write_files` and `ui.desktop.clipboard_write_png` (converting non-PNG images to PNG via `pkg/image`). Linux support comes from Fork Patch 5 (`68fdd21e`). If the host refuses, History shows a clear error message.
5. **No native Linux folder/file picker in `pkg/ui`.** `blood_ui_desktop_open_files` and `blood_ui_desktop_save_file` return `Unsupported` on Linux (`pkg/ui/desktop/desktop_stub.c`), so `Import folder` and `Edit item` use text path entry without a native Browse button.
6. **Non-UI-thread work.** Blood `0.0.21` `std.tasks` provides structured fork-join (`scope`/`fork`/`join`) rather than detached worker threads with UI-loop wakeups without `unsafe`. Queries, stats, import, and thumbnail decoding run incrementally on 16 ms `bg-tick` steps (one thumbnail per tick, bounded 120-entry cache) with explicit loading states (`Loading...`, `Calculating statistics...`, `Importing files...`, `Loading preview...`).
7. **Stats Share PNG.** Renders a pure-Blood 820x568 summary PNG with built-in 5x7 bitmap text labels (title, filter/range, KPI totals, 26-week heatmap with `LESS`/`MORE` legend, 24h chart with axis labels, day-of-week bars with counts, and top apps/destinations/file types). It is a Blood Sheet card rather than Canary's cosmic-text/tiny-skia screenshot clone.
8. **Bare `Shift+C` and `Alt+C` on Linux.** `pkg/ui/linux/shell_linux.c` sends `EV_TEXT` instead of `EV_KEY` when neither Ctrl nor Super is held. History binds both `v.key` shortcuts and `.Text` fallback on focused list rows and image cards.
9. **Sibling tool handoffs.** Each of the 10 handoffs checks for its sibling binary beside `history`. Unbuilt tools stay visible and disabled with the reason from `handoff_disabled_reason`.
10. **Theme choice is not saved in `HistorySettings.json`.** Matches ShareX Canary (`HistorySettings` has no theme field; theme is global app state).
11. **Empty fields show their label as the hint.** The shared `blood_sheet.styled_field` draws it in the `faint` hint color and typed text in the normal color.
12. **No "Show image files only" switch.** The `Images` filter does this in every view. Canary's own unified History does not use `ImageOnly` either.
13. **`Enter` never opens the image preview.** It opens the short URL, then the URL, then the file, in every view, as Canary's `TryOpen` does. Image preview is in All actions > Handoffs.

## Menu commands parity (all 33 Canary `MenuCommand` variants)

| # | Canary `MenuCommand` | Shortcut | Location in Blood window | Status / Difference |
|---|---|---|---|---|
| 1 | `OpenImagePreview` | | All actions > Handoffs > Image preview | Launches `image-viewer` detached; disabled with reason when unbuilt |
| 2 | `OpenUrl` | `Enter` | All actions > OPEN > URL | Detached, `http`/`https` only |
| 3 | `OpenShortenedUrl` | | All actions > OPEN > Short URL | Detached, `http`/`https` only |
| 4 | `OpenThumbnailUrl` | | All actions > OPEN > Thumb URL | Detached, `http`/`https` only |
| 5 | `OpenDeletionUrl` | | All actions > OPEN > Delete URL | Detached, `http`/`https` only |
| 6 | `OpenFile` | `Ctrl+Enter` | All actions > OPEN > File | Detached OS opener |
| 7 | `OpenFolder` | `Shift+Enter` | All actions > OPEN > Folder | Opens parent directory via detached OS opener (Canary highlights file in Explorer) |
| 8 | `CopyUrl` | `Ctrl+C` | Preview > Copy URL, All actions > COPY > URL | Error-checked `clipboard_write` |
| 9 | `CopyShortenedUrl` | | All actions > COPY > Short | Error-checked `clipboard_write` |
| 10 | `CopyThumbnailUrl` | | All actions > COPY > Thumb | Error-checked `clipboard_write` |
| 11 | `CopyDeletionUrl` | | All actions > COPY > Delete | Error-checked `clipboard_write` |
| 12 | `CopyFile` | `Shift+C` | All actions > COPY > Copy file | Calls `ui.desktop.clipboard_write_files`; reports error on `Unsupported` |
| 13 | `CopyImage` | `Alt+C` | All actions > COPY > Copy image | Converts to PNG if needed; calls `ui.desktop.clipboard_write_png`; reports error on `Unsupported` |
| 14 | `CopyText` | | All actions > COPY > Copy text | Reads file, error-checked `clipboard_write` |
| 15 | `CopyHtmlLink` | | All actions > COPY > HTML link | Error-checked `clipboard_write` |
| 16 | `CopyHtmlImage` | | All actions > COPY > HTML image | Error-checked `clipboard_write` |
| 17 | `CopyHtmlLinkedImage` | | All actions > COPY > HTML linked image | Error-checked `clipboard_write` |
| 18 | `CopyForumLink` | | All actions > COPY > Forum (BBCode) link | Error-checked `clipboard_write` |
| 19 | `CopyForumImage` | | All actions > COPY > Forum (BBCode) image | Error-checked `clipboard_write` |
| 20 | `CopyForumLinkedImage` | | All actions > COPY > Forum (BBCode) linked image | Error-checked `clipboard_write` |
| 21 | `CopyMarkdownLink` | | All actions > COPY > Markdown link | Error-checked `clipboard_write` |
| 22 | `CopyMarkdownImage` | | All actions > COPY > Markdown image | Error-checked `clipboard_write` |
| 23 | `CopyMarkdownLinkedImage` | | All actions > COPY > Markdown linked image | Error-checked `clipboard_write` |
| 24 | `CopyFilePath` | `Ctrl+Shift+C` | All actions > COPY > Path | Error-checked `clipboard_write` |
| 25 | `CopyFileName` | | All actions > COPY > Name | Error-checked `clipboard_write` |
| 26 | `CopyFileNameWithExt` | | All actions > COPY > Name.ext | Error-checked `clipboard_write` |
| 27 | `CopyFolder` | | All actions > COPY > Folder | Error-checked `clipboard_write` |
| 28 | `ToggleFavorite` | | Preview > Favorite/Unfavorite, grid bar | Persists to DB |
| 29 | `EditTag` | | Preview > Tag, grid bar | Modal editor |
| 30 | `EditItem` | | Preview > Edit, grid bar | Modal editor (path entry, no native Browse on Linux) |
| 31 | `RenameFile` | | Preview > Rename, grid bar, All actions | No-replace rename on disk + updates DB; rolls back file on DB failure |
| 32 | `DeleteHistoryOnly` | `Delete` | Preview > Delete, grid bar, All actions | Confirmation dialog naming count; Undo banner restores rows |
| 33 | `DeleteFilesAndHistory` | `Shift+Delete` | Preview > Delete + File, grid bar, All actions | Confirmation dialog naming count; partial-delete report names deleted and failed IDs |

## Handoffs parity (all 10 Canary `Handoff` variants)

| # | Canary `Handoff` | Sibling binary | Shortcut | Accepted files | Disabled reason |
|---|---|---|---|---|---|
| 1 | `ShowImagePreview` | `image-viewer` | | Image | `image-viewer not built yet` / `Select a matching local file` |
| 2 | `UploadFile` | `uploader` | `Ctrl+U` | Any existing file | `uploader not built yet` / `Select a matching local file` |
| 3 | `EditImage` | `image-editor` | `Ctrl+E` | Image | `image-editor not built yet` / `Select a matching local file` |
| 4 | `EditImageInPhotoEditor` | `photo-editor` | | Image | `photo-editor not built yet` / `Select a matching local file` |
| 5 | `EditVideo` | `video-editor` | | Video | `video-editor not built yet` / `Select a matching local file` |
| 6 | `EditAudio` | `audio-editor` | | Audio | `audio-editor not built yet` / `Select a matching local file` |
| 7 | `TrimVideo` | `video-tools` | | Video | `video-tools not built yet` / `Select a matching local file` |
| 8 | `TrimAnimatedGif` | `gif-tools` | | GIF | `gif-tools not built yet` / `Select a matching local file` |
| 9 | `PinToScreen` | `pin-to-screen` | `Ctrl+P` | Image | `pin-to-screen not built yet` / `Select a matching local file` |
| 10 | `AnalyzeImage` | `analyze-image` | | Image | `analyze-image not built yet` / `Select a matching local file` |

## Command line

| Argument | Meaning |
|---|---|
| `--db PATH` | Path to `History.db` (default: `%USERPROFILE%/Documents/ShareX/History.db` on Windows; `$XDG_DOCUMENTS_DIR/ShareX/History.db` or `$HOME/Documents/ShareX/History.db` on Unix) |
| `--tab NAME` | Initial window tab: `history` (default) or `stats`. `images` still works for old shortcuts: it opens History as Grid + preview with the Images filter |
| `--view NAME` | Initial History view: `list`, `grid`, or `grid-preview` (default: last used) |
| `--theme MODE` | Initial window theme: `dark` (default) or `light` |
| `--list` | Query a page of items |
| `--search TEXT` | Search `FileName`, `FilePath`, `URL`, `ShortenedURL`, `Host`, and `Tags` (supports `*` and `?` wildcards) |
| `--media KIND` | `all` (default), `images`, or `videos` |
| `--favorites` | Filter to favorite items only |
| `--uploaded` | Filter to items with a non-blank `URL` or `ShortenedURL` |
| `--type TYPE` | Filter by `Type` (case-insensitive exact match) |
| `--host HOST` | Filter by `Host` (substring match) |
| `--url TEXT` | Filter by `URL` (substring match) |
| `--from YYYY-MM-DD` | Filter `DateTime >= from` |
| `--to YYYY-MM-DD` | Filter `DateTime < to + 1 day` |
| `--hide-missing` | Omit items whose `FilePath` does not exist on disk |
| `--limit N` | Page size (default `60`, max `10000`) |
| `--offset N` | Page offset (default `0`) |
| `--json` | Emit JSON instead of plain text for `--list` |
| `--stats` | Print ShareX `OutputStats` text report |
| `--stats-json` | Print dashboard stats JSON |
| `--snapshot OUT` | Write consistent copy to new file `OUT` |
| `--add` | Add an item from flags or JSON on stdin |
| `--edit ID` | Edit item `ID` from flags or JSON on stdin |
| `--delete ID...` | Delete one or more items by `Id` |
| `--with-files` | With `--delete`, also remove existing files on disk |
| `--file-name NAME` | Item `FileName` for `--add`/`--edit` |
| `--file-path PATH` | Item `FilePath` for `--add`/`--edit` |
| `--item-type TYPE` | Item `Type` (`Image`, `Text`, `File`, `URL`) for `--add`/`--edit` |
| `--item-host HOST` | Item `Host` for `--add`/`--edit` |
| `--item-url URL` | Item `URL` for `--add`/`--edit` |
| `--thumbnail-url URL` | Item `ThumbnailURL` for `--add`/`--edit` |
| `--deletion-url URL` | Item `DeletionURL` for `--add`/`--edit` |
| `--shortened-url URL` | Item `ShortenedURL` for `--add`/`--edit` |
| `--tag TEXT` | Set or clear `Tag` tag for `--add`/`--edit` |
| `--favorite BOOL` | Set or clear `Favorite` tag (`true` or `false`) for `--add`/`--edit` |
| `--job` | Read one JSON request on stdin, write one JSON response on stdout |
| `--version` | Print `history 0.1.0 contract 1` |
| `-h`, `--help` | Show help |

| Exit code | Meaning |
|---|---|
| 0 | Done |
| 1 | Database, filesystem, or window error |
| 2 | Invalid arguments or job request |
| 3 | Database is locked (`Error.Busy`) |

## Job request

```json
{ "Contract": 1, "Action": "list", "Db": "/tmp/History.db", "Limit": 60, "Offset": 0 }
```

- `Contract` is required and must be `1`. Unknown fields are rejected.
- `Db` is optional (defaults to the ShareX personal folder `History.db`).
- `Action` is required:
  - `list` / `search`: returns `{ Total, Items }` with optional `Search`, `Media`, `FavoritesOnly`, `UploadedOnly`, `Type`, `Host`, `Url`, `FromDate`, `ToDate`, `HideMissingFiles`, `Limit`, `Offset`.
  - `get`: returns `{ Item }` (or `null`) for `Id`.
  - `count`: returns `{ Count }`.
  - `distinct`: returns `{ Hosts, Types }`.
  - `stats`: returns `{ Text }` matching ShareX's `OutputStats` report.
  - `dashboard-stats`: returns `{ Stats }` with totals, highlights, hourly, weekday, daily, top apps, destinations, and file types.
  - `snapshot`: writes consistent copy to `Output` (required, must not exist).
  - `add`: appends `Item` (required; accepts `Tags` as either an object matching output or a `Key`/`Value` array, plus optional `Favorite`) and returns `{ Item }` with assigned `Id`.
  - `edit`: updates `Item` (required, `Id > 0`; same input shapes; fails `not-found` if no row exists) and returns `{ Item }`.
  - `toggle-favorite`: toggles `Favorite` on `Id` and returns `{ Id, Favorite }`.
  - `delete`: deletes `Ids` (optional `WithFiles: bool`), returns `{ Deleted, FilesRemoved, Removed }` (and with `WithFiles: true`, also `DeletedIds`, `FailedIds`, `Failed`, where `Removed` holds full deleted rows for undo; if any ID fails, returns `Ok: false` with `Error` alongside those fields and exit code `1` or `3`).
  - `restore`: restores `Items` preserving original `Id` when unused (accepts `delete`'s `Removed` output shape directly), returns `{ Items }`.
  - `import-folder`: imports files from `Folder` (optional `ImagesOnly`, `SkipDuplicates`), returns `{ Imported, Items }`.
- Requests are at most 16 MiB.

## Job response

Success:

```json
{ "Contract": 1, "Ok": true, "Action": "count", "Count": 40 }
```

Error:

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `io-error`, `db-error`, `not-found`, `already-exists` | Database or filesystem failure |
| 2 | `bad-request`, `unsupported-contract` | Request is malformed, has unknown/missing fields, or wrong `Contract` |
| 3 | `locked` | Database is locked by another writer |

JSON is UTF-8 without a byte order mark.

## Window controls and shortcuts

- **Window layout:** Blood Sheet title strip (3 pt crimson bookmark bar, drop mark, `History` title, `ShareX Blood` subtitle, `Dark` / `Light` theme tabs). Opens at `960x680` (or saved size when remember is on) and remains usable at `740x540`.
- **Tabs:** `History` and `Stats`, both always visible.
- **One History, three views:** `List` (with preview), `Grid` and `Grid + preview` show the same loaded items. Search, `All`/`Images`/`Videos`, `Uploaded`, `Favorites`, `Filters`, the selection and the place in the list stay when the view changes. The toolbar uses two rows below 1180 pt.
- **Loading:** One batch (default 500) is loaded first. The next batch loads near the end or with `Load more`. The bar below the items shows how many are loaded and selected. Changing a filter starts again at the top.
- **Grid:** Thumbnails keep their proportions. Items that are not images show their kind, and missing or unreadable images say so.
- **Shortcuts (disabled whenever a dialog or text field has focus; item shortcuts disabled on Stats tab):** `F5` refresh, `Enter` opens the short URL, URL or file when a list row or grid card has focus (presses focused tab or button otherwise), `Ctrl+Enter` open file, `Shift+Enter` open folder, `Delete` confirm delete from history, `Shift+Delete` confirm delete file and history, `Ctrl+C` copy URL, `Ctrl+Shift+C` copy path, `Shift+C` copy file, `Alt+C` copy image, `Ctrl+U` upload file, `Ctrl+E` edit image, `Ctrl+P` pin to screen, `Up`/`Down`/`PageUp`/`PageDown` navigate, with `Left`/`Right` in the grid.
- **Selection:** Click selects one row/card; `Ctrl+click` toggles; `Shift+click` selects a range in both list and grid views.
- Every action is reachable through a visible button or modal button; right click is never required.

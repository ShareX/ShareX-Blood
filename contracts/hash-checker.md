# Hash Checker contract 1

`hash-checker` computes the CRC-32, MD5, SHA-1, SHA-256, SHA-384 or SHA-512 of a file or a piece of
text, and compares it with another hash or another file. It needs no running ShareX.

| Started with | What it does |
|---|---|
| No arguments, or `FILE` and options | Opens its window, filled from the arguments |
| `--print FILE` | Writes the hash of the file on stdout |
| `--text TEXT` | Writes the hash of the UTF-8 bytes of the text on stdout |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `hash-checker 0.1.0 contract 1` |

Diagnostics go to stderr.

## Command line

| Argument | Meaning |
|---|---|
| `FILE` | The file to hash |
| `--algorithm NAME` | `CRC-32`, `MD5`, `SHA-1`, `SHA-256` (default), `SHA-384` or `SHA-512`; any letter case, dash optional |
| `--target HASH` | A hash to compare with the result |
| `--compare FILE` | A second file to compare with the first |
| `--print` | Answer on stdout, open no window |
| `--text TEXT` | Hash this text, open no window; takes no file |
| `--uppercase` | Uppercase hex, with `--print` or `--text` |

The hash is one line, lowercase. With `--target` or `--compare` a second line says `match`, `differ`
or `none` (nothing to compare, such as an empty target). `--print` and `--text` take only one of
`--target` and `--compare`. The window checks a `FILE` given to it at once.

| Exit code | Meaning |
|---|---|
| 0 | Done; with a comparison, the hashes match |
| 1 | A file could not be read, or stdout could not be written; the window could not open |
| 2 | The arguments are wrong |
| 3 | Compared, and not a match (`differ` or `none`) |

## Job request

```json
{ "Contract": 1, "Path": "/home/me/a.iso", "Algorithm": "SHA-256", "Target": "e3b0c4..." }
```

- `Contract` is required. An unknown field is an error.
- Exactly one of `Path` (a file) and `Text`.
- `Algorithm` is optional, `SHA-256` when missing.
- At most one of `Target` (a hash) and `ComparePath` (a second file).
- The request is at most 16 MiB. Paths are UTF-8; other file names need the command line.

## Job response

```json
{ "Contract": 1, "Ok": true, "Algorithm": "SHA-256", "Hash": "e3b0c4...", "Comparison": "match" }
```

`Hash` is lowercase. `CompareHash` is added when `ComparePath` was given. `Comparison` is `match`,
`differ` or `none`. JSON is UTF-8 without a byte order mark.

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "read-failed", "Message": "Could not read 'x': No such file or directory" } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done, whatever `Comparison` says |
| 1 | `read-failed` | A file could not be read |
| 2 | `bad-request`, `unsupported-contract` | The request is wrong |

## Where it comes from

The reference is ShareX Canary at `574059761` (`sharex-tools/src/hash_checker.rs` and
`sharex-nsh-app/src/tool_hash_checker.rs`). Same: the six algorithms, their order, names and default,
lowercase in the core and uppercase in the window, the trimmed case-insensitive comparison, the
progress rules (at most one report per 200 ms, 100 when done, 0 on cancel), an empty file, and a
missing or unreadable file. `fixtures/hash-checker` holds captured Canary runs.

Intentional differences:

- **Hashing does not block the window.** Canary's new shell hashes inside the button press. Here the
  work runs in short slices, so the window draws, progress moves and Stop works. A bar shows progress.
- **64 KiB reads** instead of 8 KiB. Results are the same; cancel is checked once per read.
- **A file named on the command line is checked at once** (as in ShareX-GPUI).
- **Changing a file, the hash type, the source or "Compare two files" clears old results**, so a result
  never stands beside a file or settings it was not made with. A pasted target hash stays when the file
  changes.
- **The second file's hash is selectable text** when two files are compared; Canary shows it in a
  disabled field. A line beside Check says why it cannot be pressed.
- **New: Text tab**, hashing as you type. An empty box shows no hash.
- **New: Copy and Paste buttons**, and the result is shown as text, 64 characters to a line.
- **New: words under the match line** ("The hashes match." / "The hashes are different."), so the
  answer does not depend on colour. Colours come from Blood Sheet.
- **New: Dark and Light** switch. No settings file, so the choice is not remembered.
- **New: keys** Ctrl+O (browse, on the Files tab), Ctrl+Shift+C (copy), Ctrl+Shift+V (paste), Ctrl+Shift+T (theme),
  Esc (stop, or close the file list).
- **Own file list** in the window, because Blood has no native file dialog on Linux.
- **Drag and drop** works as in ShareX-GPUI, through the ShareX fork of Blood (Wayland and X11).
  A file dropped on the second file's row is the second file; dropped anywhere else in the window it
  is the first. The row that would take it is tinted (new). Of several files the first regular file
  is taken; folders, missing files and non-local addresses change nothing. Drops are ignored while
  hashing, on the Text tab and while the file list is open. A dropped file is not checked until Check.
- **English only.**
- **New: the command line and `--job`** above.

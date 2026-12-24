# Folder Indexer contract 1

`folder-indexer` turns one folder into an HTML, text, XML or JSON index.

| Started with | What it does |
|---|---|
| No arguments | Opens its window |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `folder-indexer <version> contract 1` |
| `FOLDER` and options | Writes the index on stdout, or to `--output FILE` |

## Request

```json
{
  "Contract": 1,
  "Folder": "/home/me/Pictures",
  "Settings": { "Output": "Html", "MaxDepthLevel": 2 },
  "OutputPath": "/home/me/index.html"
}
```

- `Contract` and `Folder` are required. An unknown field is an error, so a typing mistake never
  passes silently.
- `Settings` is optional. A missing setting has the default below. The job never reads or writes the
  settings file: the caller decides everything.
- `OutputPath` is optional. With it the index goes to that file (UTF-8, no byte order mark, written
  whole or not at all) and the response names it. Without it the response carries `Content`.
- `Folder` is UTF-8. A folder whose own path is not UTF-8 needs the command line.

| Setting | Default | Applies to |
|---|---|---|
| `Output` | `Html` | `Html`, `Txt`, `Xml` or `Json` |
| `SkipHiddenFolders` | `true` | all |
| `SkipHiddenFiles` | `true` | all |
| `SkipFiles` | `false` | all |
| `MaxDepthLevel` | `0` (no limit) | all |
| `ShowSizeInfo` | `true` | all but simple JSON |
| `BinaryUnits` | `true` | all but simple JSON |
| `AddFooter` | `true` | HTML, text |
| `IndentationText` | <code>&#124;___</code> | text |
| `AddEmptyLineAfterFolders` | `false` | text |
| `UseCustomCSSFile` | `false` | HTML |
| `CustomCSSFilePath` | empty | HTML |
| `DisplayPath` | `false` | HTML |
| `DisplayPathLimited` | `false` | HTML |
| `UseAttribute` | `true` | XML |
| `CreateParseableJson` | `true` | JSON |

The names are the ones ShareX already saves, so ShareX passes its own settings on unchanged.

## Response

```json
{
  "Contract": 1,
  "Ok": true,
  "Output": "Html",
  "Extension": "html",
  "SuggestedName": "Index for Pictures.html",
  "Folders": 12,
  "Files": 340,
  "Size": 81234567,
  "Unreadable": 0,
  "OutputPath": "/home/me/index.html"
}
```

`Content` stands in place of `OutputPath` when the request named no file. `Unreadable` counts folders
that were listed but could not be opened, and entries that could not be read at all.

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "folder-not-found", "Message": "Could not find a part of the path '/x'" } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `folder-not-found`, `scan-failed`, `style-failed`, `write-failed` | The work failed |
| 2 | `bad-request`, `unsupported-contract` | The request or the arguments are wrong |

Diagnostics go to stderr and are for people. A closed stdout ends the program quietly.

## Settings file

The window and the command line share `FolderIndexer.json` in ShareX's personal folder, with the
setting names above. `--personal-folder DIR` names that folder; ShareX passes its own. Without it the
folder is the path in `Documents/ShareX/PersonalPath.cfg`, or `Documents/ShareX`.
On Windows `Documents` is `%USERPROFILE%\Documents`; a Documents folder moved elsewhere, such as to
OneDrive, is not followed.

One window is open per personal folder, held by a lock on `FolderIndexer.window.lock`. Starting a second
one prints a line to stderr and exits with 0. Jobs and command lines are not limited.

## Where it comes from

Output bytes, settings and defaults follow ShareX Canary (`fixtures/folder-indexer`). The command
line, `--job`, `--version`, the settings file and the counts in the response are new here.

Four results differ from Canary on purpose:

- `BinaryUnits` defaults to `true` (`KiB`, `MiB`, `GiB`) instead of Canary's `false`. Pass
  `BinaryUnits: false`, `--binary-units=false`, or turn off the toggle in the window for decimal
  units.
- HTML output embeds the Blood Sheet default stylesheet (`binaries/folder-indexer/assets/BloodSheet.css`)
  instead of ShareX's. ShareX's classic stylesheet still ships at
  `binaries/folder-indexer/assets/IndexerDefault.css` for use with `UseCustomCSSFile` and
  `CustomCSSFilePath` (whose behaviour is unchanged).
- A folder name that is not UTF-8 is indexed. In Canary it ends the whole index with an error.
- Names the collation calls equal are ordered by their bytes. In Canary the order is the disk's.

On Windows a folder whose name is not valid Unicode is counted as unreadable, and the window's folder
browser stays on one drive: type a path to reach another.

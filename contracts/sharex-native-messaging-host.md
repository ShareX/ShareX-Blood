# ShareX Native Messaging Host contract 1

`sharex-native-messaging-host` is what the ShareX browser extension talks to. The browser starts it,
sends one message, and gets the same message back. The host saves the message to a file and starts
ShareX with it. It has no window, and it never contacts the network.

Reference: ShareX Canary commit `09326ec4872f3ad53250a39ade933405d2e6ea6a`,
`crates/sharex-native-messaging-host/src` and `crates/sharex-nsh-app/src/settings_integration.rs`.

## Modes

| Started with | What it does |
|---|---|
| any other argument (browsers pass their own) | Handles one message, see below. Exits `0`, or `1` with the reason on stderr. |
| nothing | Says on stderr what the program is for, with the usage text. Exits `0`. |
| `--register chrome\|firefox` | **New.** Tells the installed browsers where this host is. |
| `--unregister chrome\|firefox` | **New.** Removes those files again. |
| `--status chrome\|firefox` | **New.** Prints `registered` or `not registered`. |
| `--job` | **New.** Reads one JSON job on stdin and answers on stdout. |
| `--version`, `--help` | Prints `sharex-native-messaging-host 0.1.0 contract 1`, or the usage text. |

The flags count only as the first argument. Browsers pass an extension address
(`chrome-extension://.../`) or the path of the manifest there, so a browser cannot trigger them.

**Why window mode does not apply:** the browser starts and ends this program, and its output is a
data pipe. Canary shows its two texts in a message box on Windows only.

## One message

A message is its length as a 32-bit integer in the system's byte order, then that many bytes of
UTF-8 JSON, in both directions.

1. Read the message. A length of zero or below means nothing is written, saved or started, and the
   exit code is `0`. Bytes that are not UTF-8 become U+FFFD.
2. Send the message back. If the browser no longer reads, stop: nothing is saved or started.
3. Save it in the temporary folder as `sharex-native-messaging-<pid>-<time in hex>-<attempt>.json`:
   a new file, UTF-8 with a byte order mark. ShareX deletes the file after reading it, and only when
   it has this name in this folder.
4. Start `sharex-launcher` beside the host when it is there, else `sharex`, with
   `-NativeMessagingInput <file>`, in its own session and without the browser's pipes. If it does not
   start, the file is deleted and the exit code is `1`.

Better than Canary: the file can be read only by its owner (mode 0600), and a message above 64 MiB,
the most a browser can send, is refused before anything is read.

## Registering

`--register` first removes the host's files of that browser, then writes one for each installed
browser. A symbolic link is left alone when removing.

| Browser | Linux, under the home folder | macOS, under `Library/Application Support` |
|---|---|---|
| `chrome` | `.config/{google-chrome,chromium,BraveSoftware/Brave-Browser,microsoft-edge}/NativeMessagingHosts/com.getsharex.sharex.json` | `{Google/Chrome,Chromium,BraveSoftware/Brave-Browser,Microsoft Edge}/NativeMessagingHosts/com.getsharex.sharex.json` |
| `firefox` | `.mozilla/native-messaging-hosts/ShareX.json` | `Mozilla/NativeMessagingHosts/ShareX.json` when `Firefox` exists |

A browser counts as installed when its folder exists; Google Chrome on Linux always counts. Only the
extension `nlkoigbdolhchiicbonbihbphgamnaoc` (Chrome) or `firefox@getsharex.com` (Firefox) may start
the host. Registering is refused in an AppImage, a Flatpak or a Snap, where the browser cannot reach
the program. These files are shared with other ShareX versions of the same user, so the last one
registered is the one the browser starts.

## `--job`

Request: `{ "Contract": 1, "Action": "register|unregister|status", "Browser": "chrome|firefox" }`

Answer: `{ "Contract": 1, "Ok": true, "Browser": "chrome", "Registered": true }`, or
`{ "Contract": 1, "Ok": false, "Error": { "Code": "...", "Message": "..." } }`

| Code | Meaning | Exit code |
|---|---|---|
| `bad-request`, `unsupported-contract` | The request is wrong; unknown fields are refused. | `2` |
| `unsupported` | This package or system cannot register. | `1` |
| `no-browser`, `no-home`, `not-written` | No browser, no home folder, or a file could not be written. | `1` |

## Not done yet

- The Blood `sharex` does not read `-NativeMessagingInput` yet, so the host is only useful beside a
  ShareX that does. That comes with the rest of the `sharex` shell.
- Windows: registering (registry keys) and leaving the browser's process group are missing, and
  nothing was tried there. macOS was not tried either.

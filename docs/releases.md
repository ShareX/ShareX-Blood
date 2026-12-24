# Releases

Status: normative. Accepted by Mike on 24 December 2026.

Every tool is released on its own, with its own version. Nothing is published without Mike's approval.

## Names

| Part | Form | Example |
|---|---|---|
| Tag | `<tool>-v<version>` | `network-monitor-v0.1.0` |
| Title | `<App name> <version>` | `Network Monitor 0.1.0` |
| Download | `sharex-<tool>-<version>-<os>-<arch>.<ext>` | `sharex-network-monitor-0.1.0-linux-x64.tar.gz` |
| Program inside | `<tool>` | `network-monitor` |

- `<tool>` is the folder name under `binaries/`. A tool already named `sharex-...` does not get the
  prefix twice.
- `<os>` is `windows`, `linux` or `macos`. `<arch>` is `x64` or `arm64`.
- Windows and macOS use `.zip`, Linux uses `.tar.gz`.
- The full ShareX keeps plain tags (`v1.0.0`), and only it is marked Latest on GitHub. Every tool is a
  pre-release for now.

## Contents

- One download for each system the tool was tested on. No download for an untested system.
- Each download holds the program, the libraries it needs, the licences and a short README.
- `sharex-<tool>-<version>.json` lists the name, description, version, and the system, processor type,
  size and SHA-256 checksum of each download.
- The name, description, category and supported systems are written once, in `release.json` in the
  tool's folder.
- The release stops when the tag and the program's `--version` differ, or when the icon is missing.

## Release page

In this order: name and version, one-sentence description, download table, Needs, Works without ShareX,
Uses the internet, What's new, Known limits and untested systems.

## The ShareX icon

Every binary carries the ShareX Blood icon, `docs/assets/ShareX.ico`, built from `docs/assets/ShareX_Logo.png` (never copied from ShareX Canary).

- **Windows:** put the tool's `app.rc` beside `ShareX.rc`, `ShareX.manifest` and `ShareX.ico` from
  `docs/assets/`, compile it with `rc.exe`, and link the result in place of Blood's `blood0.res`.
  Explorer reads the icon and the name from the file. The window and taskbar need the icon patch in
  `ShareX/blood`.
- **Linux:** a program file cannot hold an icon. The download includes a `.desktop` file and the icon,
  matched to the window's app id. Not built yet.
- **macOS:** the icon goes in the app bundle. Not built yet.

## No console window on Windows

A tool opened from Explorer shows only its own window. A tool started from a terminal still prints
there. `ShareX.manifest` does this on Windows 11 24H2 and later; on older Windows the console patch in
`ShareX/blood` closes the console when the window opens, so it may flash briefly.

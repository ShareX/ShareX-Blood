# Network Monitor contract 1

`network-monitor` watches the internet connection: it pings a target on a timer, shows latency and
availability, and keeps a log of disconnects and reconnects. It needs no running ShareX.

| Started with | What it does |
|---|---|
| No arguments | Opens its standalone Blood Sheet window (960x680, usable down to 740x540) and starts monitoring |
| `--probe` | Checks once and prints the answer |
| `--run` | Watches for a set number of checks, then prints checks, events and totals |
| `--job` | Reads one JSON request on stdin, writes one JSON response on stdout |
| `--version` | Prints `network-monitor 0.1.0 contract 1` |

Diagnostics and error messages go to stderr.

## Command line

| Argument | Meaning |
|---|---|
| `--target NAME` | For `--probe` and `--run`: `automatic` (default), `cloudflare`, `google`, `quad9` |
| `--method NAME` | For `--probe` and `--run`: `auto` (default), `icmp`, `command` |
| `--count N` | `--run`: settled checks to make (default 5, range 1..=10000) |
| `--interval SECS` | `--run`: `1`, `2` (default), `5`, `10` or `30` |
| `--log FILE` | `--run`: add connection changes to `FILE`. The path must be UTF-8 |
| `-h`, `--help` | Show help |
| `-V`, `--version` | Print the version line |

`--probe` and `--run` write no log unless `--log` is given.

| Exit code | Meaning |
|---|---|
| 0 | Done. `--run` exits 0 even when the connection was down |
| 1 | The log or stdout could not be written, or the window could not open |
| 2 | Bad arguments or bad job request |
| 3 | `--probe` found no connection |

## Behaviour

- Targets: Automatic pings 1.1.1.1, 8.8.8.8 and 9.9.9.9 at once and takes the first reply. The others ping one address.
- Each check times out after 2 s. A failed check is repeated once after 1 s before a disconnect is recorded; while already down it is not repeated.
- Every check, the repeat included, is a sample. Samples are kept for 24 hours, events up to the newest 1000.
- A `--run` count is in settled checks: a failed check and its repeat count as one.
- A check's time (samples, events, log lines) is the time it started.
- Pause discards a check in flight: it adds no sample, event or log line. This differs from Canary.
- On Linux a reply's latency ends when the kernel received it, so drawing adds nothing to it.
- A `--run` that cannot write its log stops at the first failed write.
- Ping method: an unprivileged ICMP datagram socket (through `std.os.Libc`, no C helper, no `unsafe` in `.blood`). Where the system refuses the socket (Linux `net.ipv4.ping_group_range`), the system `ping` command runs with fixed arguments and no shell. With no network at all the command is also not able to reach anything, and its error text is shown.
- Log: `$XDG_DATA_HOME/sharex-canary/Logs/NetworkMonitor.log` (default `~/.local/share/...`; macOS `~/Library/Application Support/...`), one line `YYYY-MM-DD HH:MM:SS - Connected.` or `... - Disconnected.`, local time, appended. Only Clear log removes lines.

## Job request

```json
{ "Contract": 1, "Action": "Run", "Target": "automatic", "Method": "auto", "Count": 3, "Interval": 2, "LogPath": "/tmp/net.log" }
```

- `Contract` is required and must be `1`. Unknown fields are rejected. Requests are at most 64 KiB.
- `Action` is `Probe` or `Run`. `Probe` takes only `Target` and `Method`.
- `LogPath` must not be empty or contain a NUL byte.

## Job response

```json
{ "Contract": 1, "Ok": true, "Action": "Probe",
  "Samples": [ { "Time": "2026-12-24 08:00:00", "Success": true, "LatencyMs": 3.1, "Detail": "Quad9" } ],
  "Events": [], "Average": 3.1, "Availability": 100.0, "Disconnects": 0 }
```

`Probe` records no event. A lost connection is still `"Ok": true` with `"Success": false`.

```json
{ "Contract": 1, "Ok": false, "Error": { "Code": "bad-request", "Message": "..." } }
```

| Exit code | Error code | Meaning |
|---|---|---|
| 0 | | Done |
| 1 | `write-failed` | The log could not be written |
| 2 | `bad-request` | Malformed request, unknown or missing field, or a value out of range |
| 2 | `unsupported-contract` | Wrong `Contract` |

## Window

- Title strip with `Dark` / `Light` tabs; `Target` tabs; `Check every` tabs; `Start` / `Pause`; status dot and line.
- Cards: Current latency, Average latency, Availability, Disconnects.
- Latency history with ranges 5 min, 15 min, 1 h, 6 h, Session. The top of the chart is `max(50, ceil(worst / 25) * 25)` ms. Replies are crimson bars; failed checks are short amber bars, so they never look like fast replies.
- Connection events, newest first, with `Copy all` (oldest first), `Clear log` and `Open log`.
- Bottom line: messages, why the last check failed, and on Linux the extra traffic readout (all interfaces except loopback, from `/proc/net/dev`, once a second).
- Shortcuts: `Ctrl+P` start or pause, `Ctrl+Shift+C` copy all, `Ctrl+Shift+T` theme, `Up`/`Down`/`PageUp`/`PageDown`/`Home`/`End` and the mouse wheel scroll events.
- Nothing is only reachable by right click.

## Parity table

Reference: ShareX Canary `08df9b4ce8c361e8b35231beebb5124737eaf144` (`crates/sharex-tools/src/network_monitor.rs`, `sys/unix.rs`, `crates/sharex-nsh-app/src/tool_network_analyze.rs`).

| Feature | Status | Notes |
|---|---|---|
| Four targets, five intervals, 2 s timeout, one retry | Done | Same defaults (Automatic, 2 s) |
| Start and Pause, status line and dot | Done | |
| Four cards | Done | |
| Chart, five ranges, scale rule, failed samples | Done | |
| 24 h of samples, newest 1000 events | Done | |
| Copy all, Clear log, Open log | Done | Open log uses `xdg-open` (`open` on macOS) |
| Log file place and lines | Done | Byte-identical lines, checked against Canary's test values |
| Interface throughput | Extra | Linux only; not in Canary |
| CLI and `--job` | Extra | |
| Windows | Missing | Not built or tested |
| macOS | Untested | |

## Intentional differences

- Monitoring starts when the window opens; the Canary window waits for Start.
- The events list is newest first and scrolls through all 1000; the Canary window shows the oldest 100, oldest first.
- Every check is recorded as a sample, as Canary's `Monitor` logic and tests describe; the Canary window only applies the final result of each check.
- Automatic answers at the first reply; Canary waits for all three.
- A missing value shows as `-`, not a long dash.
- A log write failure is shown; Canary ignores it. System error texts can differ.
- Pause discards a check in flight.
- While monitoring is paused the window says `Paused` with a grey dot; Canary keeps the last connection state.
- The window shows why a check failed; Canary shows only `Disconnected.`
- A non-UTF-8 `--log` path is refused.

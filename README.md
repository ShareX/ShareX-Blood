# ShareX Blood

**More experimental than Canary.**

ShareX Blood is ShareX rewritten one standalone binary at a time in
[Blood](https://github.com/anomalyco/blood), the pre-alpha systems language from
Anomaly. Not a port of the whole app. Not a fork of Canary. A fresh repository
where each ShareX tool becomes its own small, sharp binary that ShareX can call,
test, replace and ship independently.

Stable is for everyone. Canary is the bleeding edge. Blood is what happens when
we take that literally.

## The goal

Rewrite ShareX in individual binaries, easiest and most self-contained first,
until the whole application is Blood:

1. **Indexer** first: the folder indexer. Pure folder walk in, HTML, text, XML
   or JSON index out. No GUI, no network, deterministic output we can
   golden-test byte for byte against ShareX Canary.
2. Then the other tools, one binary each: hash checker, QR, image effects,
   OCR, and onward.
3. Each binary gets its own visible-action user interface in Blood's `ui`
   library. No hidden right-click menus: overflow buttons, selection
   toolbars, command palette, keyboard first.
4. Eventually the main application itself, when Blood is ready for capture,
   hotkeys, tray and uploaders on every platform ShareX supports.

If Blood dies, one binary dies. If Blood wins, ShareX migrates tool by tool
with no big-bang rewrite and no flag day.

## How it works

- **One binary per tool** under `binaries/`, each with a versioned contract:
  settings in as JSON on stdin, result out on stdout, exit code for errors,
  `--version` for capability checks.
- **Golden tests** under `fixtures/`: expected output captured from
  [ShareX Canary](https://github.com/ShareX/ShareX-Canary), the reference
  implementation, with the source commit named. A Blood binary is done when
  its output matches.
- **Grow together with Blood.** We carry the smallest patched fork of the
  language at [ShareX/blood](https://github.com/ShareX/blood), pin an exact
  commit, record every patch in its `PATCHES.md`, and offer each fix back
  upstream as an issue with the patch linked. When Blood ships the fix, the
  patch drops. Fix the framework, not only around it.
- **Honest status.** Blood is early pre-alpha: no backward compatibility
  before 1.0, ownership checker gaps, unaudited cryptography and TLS, Windows
  support experimental. That is why this repository exists separately from
  Canary, and why nothing here is for production use yet.

## Layout

```
binaries/    one standalone Blood binary per ShareX tool
contracts/   versioned stdin/stdout contract per binary
fixtures/    golden input/output captured from ShareX Canary
docs/        guides, such as checking a port against the original (porting.md)
```

## Licence

GPL-3.0, same as ShareX. Blood itself is MIT licensed by Anomaly.

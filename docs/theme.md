# ShareX Blood visual theme: Blood Sheet

Status: design spec (ready for `binaries/folder-indexer/window/theme.blood`)

A blood-inspired visual theme for ShareX Blood desktop windows, built for long reading sessions and crisp hierarchy. It uses a quiet monochrome grid punctuated by Blood crimson, parchment sand numerals, and warm stone labels.

- Dark preview: [`assets/theme/blood-sheet-dark.png`](assets/theme/blood-sheet-dark.png)
- Light preview: [`assets/theme/blood-sheet-light.png`](assets/theme/blood-sheet-light.png)

## Direction and inspiration

The theme combines verified patterns from Blood itself and strong crimson-on-dark editor palettes, while keeping red restrained so it stays readable and intentional:

| Source | What was taken |
|---|---|
| `blood-lang.org` (`.blood-sheet` CSS) | Obsidian ground (`#0a0a0a`), Blood red (`#dc1f3a`), kick red (`#e8324c`), quiet/faint greys (`#8a8a8a` / `#686868`), syntax tokens (red keywords, warm stone types `#a8a195`, parchment sand strings/numbers `#d1bc8c`), uppercase dark-on-red stamp button (`.bs-stamp`), dimmed-to-lit underlined tabs (`.bs-tabs`), 8 pt spacing base. |
| Cremisi (`vari-sh/Cremisi-Theme`) | Mineral secondary tones (stone, bone/sand, muted sage, cold steel, warm amber) so syntax and status colors carry meaning instead of flooding the UI with red. |
| Basileous (`basileous.com`) | Oxblood/burgundy selection tint (`#2a1016` dark) and a warm cream/parchment light companion instead of stark pure white. |
| Community blood themes (`Blood Moon`, `Alien Blood`, `Dark Blood`) | Lesson applied: avoid tinting every chrome surface red, which flattens hierarchy and fatigues eyes. Keep surfaces neutral; reserve crimson for focus, active state, primary action, and real errors. |

Note: `blood-lang.org` also includes a playful pink "hemo mode" toggle; ShareX Blood omits that from the core palette and ships two serious themes: **Obsidian** (dark) and **Parchment** (light).

## Color tokens

All colors are sRGB `#RRGGBB`. Contrast ratios are computed with the WCAG 2.1 formula against each theme's `ground` (and noted where a different surface matters).

| Token | Role | Dark (Obsidian) | Contrast | Light (Parchment) | Contrast |
|---|---|---|---|---|---|
| `ground` | Window background | `#0a0a0a` | base | `#f7f3ef` | base |
| `s1` | Inputs, segmented track | `#101010` | subtle lift | `#fffdfb` | subtle lift |
| `s2` | Hover surface | `#161616` | hover lift | `#efe9e3` | hover lift |
| `s3` | Active segment, switch off track | `#1f1f1f` | active lift | `#e6ded6` | active lift |
| `rule` | 1 pt structural hairlines, input borders | `#262626` | decorative | `#e0d6cc` | decorative |
| `rule_strong` | Hover borders, scrollbar thumb | `#3a3a3a` | UI cue | `#c9bdb1` | UI cue |
| `ink` | Titles, folder names, active tab/segment text | `#ffffff` | 19.80:1 | `#1c1415` | 16.39:1 |
| `text` | Body labels, file names, button labels | `#e2e2e2` | 15.28:1 | `#2b2223` | 14.03:1 |
| `quiet` | Metadata, counts, captions | `#8a8a8a` | 5.73:1 (4.77 on `s3`) | `#665b5d` | 5.91:1 (4.90 on `s3`) |
| `faint` | Hints, line numbers, disabled controls only | `#686868` | 3.55:1 | `#857a7b` | 3.75:1 (3.11 on `s3`) |
| `red` | Bookmark bar, active tab underline, switch on, focus border, progress fill | `#dc1f3a` | 4.05:1 (UI only) | `#c81e3a` | 5.14:1 |
| `red_hi` | Dark-mode error text, hover highlight | `#f23652` | 5.11:1 | `#e8324c` | 3.81:1 (UI only) |
| `red_deep` | Pressed crimson border/fill anchor | `#a11730` | UI only | `#8e1428` | 8.34:1 |
| `danger_text` | Unreadable folders, error labels, HTML/XML tags in source | `#f23652` | 5.11:1 (4.58 on `burgundy`) | `#c81e3a` | 5.14:1 (4.48 on `burgundy`) |
| `burgundy` | Selected tree/list row background | `#2a1016` | selection band | `#f6dfe2` | selection band |
| `burgundy_2` | Hovered selected row background | `#36171f` | selection hover | `#f2d0d6` | selection hover |
| `stone` | Uppercase section headers, CSS selectors in source | `#a8a195` | 7.73:1 | `#756b60` | 4.72:1 (avoid on `s3`) |
| `sand` | File sizes, footer numerals, source strings/numbers | `#d1bc8c` | 10.64:1 | `#7e5f1a` | 5.37:1 |
| `sage` | Success / saved / done status | `#7f9d83` | 6.65:1 | `#356e43` | 5.49:1 (4.56 on `s3`) |
| `steel` | Info / neutral link status | `#7f95ab` | 6.40:1 | `#3d6a94` | 5.16:1 |
| `amber` | Truncation warning ("first 2,000 lines shown") | `#e0ae57` | 9.77:1 | `#855a06` | 5.49:1 (4.56 on `s3`) |
| `stamp_bg` | Primary stamp button fill | `#e8324c` | — | `#e8324c` | — |
| `stamp_hover` | Primary stamp button hover fill | `#f23652` | — | `#f23652` | — |
| `stamp_ink` | Primary stamp button label | `#0a0a0a` | 4.71:1 on `stamp_bg` (5.11 hover) | `#1c0a0e` | 4.54:1 on `stamp_bg` (4.94 hover) |
| `knob` | Switch knob fill | `#ffffff` | — | `#ffffff` | — |

Accessibility rules to preserve in code:

- Never use dark-mode `red` (`#dc1f3a`) for small body text; use `danger_text` (`#f23652`).
- Never use light-mode `red_hi` (`#e8324c`) for small body text; use `danger_text` (`#c81e3a`).
- Reserve `faint` for disabled labels, line numbers, and secondary hints (all clear 3:1; not body copy).
- Avoid `stone` on `s3` in light mode (3.92:1); use `ink` or `quiet` there.
- Keep `stamp_ink` on `stamp_bg` (`#e8324c`) so the signature dark-on-crimson stamp passes WCAG AA normal text in both modes (4.71:1 dark, 4.54:1 light).

## Typography

- **UI sans:** Default system face (`Inter`, `Segoe UI`, `Helvetica Neue`, `Liberation Sans` fallback). Keep labels concise and sentence case except section headers and the primary stamp.
- **Data mono:** Monospace face (`JetBrains Mono`, `DejaVu Sans Mono`, or registered `ui.FACE_MONO`) for folder paths, tree names, file sizes, footer counts, line numbers, and source preview. Use tabular numerals where supported so counts do not jitter while scanning.

| Style | Size (pt) | Weight | Color | Usage |
|---|---|---|---|---|
| Window title | 14 | Semibold (600) | `ink` | "Folder Indexer" in title strip |
| Subtitle | 12 | Regular (400) | `quiet` | "ShareX Blood" beside title |
| Section header | 10.5 | Semibold (600), uppercase | `stone` | `FOLDER`, `OUTPUT`, `SCAN`, `OUTPUT OPTIONS`, `TREE`, `SOURCE` |
| Control label | 13 | Regular (400) | `text` | Switch rows, option names |
| Button / segment | 12.5 | Regular (400) / Semibold when active | `text` / `ink` | Ghost buttons, segmented options, tabs |
| Path / tree row | 12.5 mono | Regular (`ink` semibold for folders) | `text` / `ink` | Path input, tree entries |
| Source code | 12 mono (19 line height) | Regular | syntax map | Index output preview |
| Footer count | 13 mono | Semibold (numeral) / 11.5 regular (unit) | `sand` / `quiet` | `4,210 files`, `212 folders`, `3.2 GB total`, `1 unreadable` |
| Stamp button | 12 | Bold (700), uppercase | `stamp_ink` | Primary `SAVE` button |

## Layout, spacing, and shape

- **Grid:** 1 pt `rule` hairlines separate title strip, left rail, tree pane, source pane, and footer. No floating cards, drop shadows, or nested boxes.
- **Window:** `960 × 680` default (must stay usable down to `740 × 540` by collapsing the source pane behind a `Tree | Source` tab toggle when narrow).
- **Heights:** Title strip `44`, pane header `36`, footer bar `56`, fields and buttons `32` (`28` compact in footer), segmented track `30`, option row `28`, tree row `26`, switch `34 × 20` (16 pt knob, 2 pt inset).
- **Rail:** `300 pt` wide on default window, `16 pt` padding, `18 pt` gap between sections, `8 pt` below section header.
- **Radii:** `0` for panes and window regions, `2 pt` for the primary stamp, `3 pt` for fields, ghost buttons, and segmented control (`2 pt` inner segment), `10 pt` for switches.
- **Identity accents (the only flair):**
  1. `3 pt` inset crimson (`red`) bookmark bar on the left edge of the title strip.
  2. Drop mark in `red` (`11 × 16 pt`, `blood-lang.org` teardrop geometry).
  3. Primary uppercase `SAVE` stamp button (`stamp_bg` with `stamp_ink`).
  4. `2 pt` crimson (`red`) progress hairline sitting directly on top of the footer's top border.
  5. Parchment `sand` numerals for counts and file sizes.

## Control states

| Control | Default | Hover | Active / On | Focus | Disabled |
|---|---|---|---|---|---|
| Ghost button | Transparent bg, `rule` 1 pt border, `text` | `s2` bg, `rule_strong` border | `s3` bg, `ink` | `red` 1.5 pt border | Transparent, `rule` border, `faint` |
| Stamp button | `stamp_bg` fill, `stamp_ink` | `stamp_hover` fill | `red` fill (momentary press) | `ink` 1 pt outer cue or `red_deep` border | `s3` fill, `faint` text |
| Text / path field | `s1` bg, `rule` border, `text` | `rule_strong` border | — | `red` 1.5 pt border | `s1` bg, `rule` border, `faint` |
| Segmented item | Transparent, `quiet` | `text` | `s3` bg, `ink` semibold, 2 pt bottom `red` bar | `red` 1.5 pt border | `faint` |
| Switch | `s3` track, `knob` left | `rule_strong` track | `red` track, `knob` right | `red` 1.5 pt border | `s2` track, muted `knob` |
| Tab (`Dark` / `Light`) | Transparent, `faint` | `text` | `ink`, 2 pt bottom `red` underline | `red` 1.5 pt border | — |
| Tree row | Transparent | `s2` bg | `burgundy` bg, 2 pt left `red` bar, `ink` name | `red` 1.5 pt border | — |
| Unreadable row | Transparent, `danger_text` name, `quiet` `"unreadable"` | `s2` bg | `burgundy` bg, 2 pt left `red` bar | `red` 1.5 pt border | — |

Source syntax mapping (matches `blood-lang.org` `.tk-*` roles):

- Tags / keywords (`<title>`, `<tr>`, JSON keys): `danger_text`
- Selectors / types (`body`): `stone`
- Strings / numbers / sizes (`"Index for..."`, `4.8 MB`): `sand`
- Punctuation (`<!DOCTYPE html>`, `{`, `:`, `;`): `quiet`
- Identifiers (`font-family`): `text`
- Comments (`<!-- ... -->`): `faint` (italic if the face supports it)

## Implementing in Blood today

Keep the theme definitions in **`binaries/folder-indexer/window/theme.blood`** for now (while `folder-indexer` is the only GUI binary). Extract to `pkg/theme/` only when the second binary needs the same palette.

- **Use `ui.Style` directly** for the window frame, title strip, rail, hairline dividers, fields, tree rows, source pane, footer progress hairline, and `SAVE` stamp button. Every token above maps cleanly to `ui.Color.from_rgb(0xRRGGBBu32, 1.0)`.
- **Blood's `pkg/ui/kit` limitation:** `kit_theme(theme: ui.tokens.Theme)` in `pkg/ui/kit/surface.blood` currently only returns the hard-coded `ui.Theme.dark()` (`#111113` bg, `#18181b` surface, `#27272a` border, `#dc2626` accent) or `ui.Theme.light()` (`#ffffff` bg, `#f4f4f5` surface, `#e4e4e7` border, `#dc2626` accent). Mixing unpatched kit cards/surfaces next to `#0a0a0a` Obsidian or `#f7f3ef` Parchment will show slight cool-grey mismatch.
  - **Practical path (no fork change required):** draw custom-styled Folder Indexer controls (buttons, segmented picker, switch, tree rows, stamp, progress hairline) with `theme.blood` colors, and keep `kit` only for behavior-heavy overlays (toasts, confirm dialogs, tooltips) until the fork patch lands.
- **No letter-spacing yet:** Blood's `ui` text style does not expose letter-spacing/tracking, so uppercase section headers and the `SAVE` stamp use normal tracking (already reflected in the rendered previews).
- **No inline SVG widget:** render the `11 × 16 pt` Blood drop mark using `ui.canvas_begin` / `ui.canvas_finish` (or a small pre-rendered PNG via image drawing). Teardrop vector path from `blood-lang.org`:
  - `viewBox="354 297.48 316 450.54"`
  - `M 494.75 307.36 A 20 20 0 0 1 529.25 307.36 L 648.24 510 A 158 158 0 1 1 375.76 510 Z`
- **Fonts:** keep the default UI face for labels, and use `ui.FACE_MONO` for paths, tree, source, and numeric stats. Optional custom family registration uses `sh.font(ui.FACE_USER, ...)`.

## Cheaper option (if we want minimum custom UI code)

If speed beats exact palette fidelity for v1:

- Keep `pkg/ui/kit` controls unmodified on `ui.tokens.Theme.Dark` / `Light` (already ships with crimson accent `#dc2626`).
- Only customize the three highest-impact surfaces: the `3 pt` crimson title bookmark bar, the `2 pt` crimson footer progress hairline, and the `sand` monospace numerals for sizes and footer counts.
- Trade-off: cool-grey `#111113` / `#18181b` chrome and pure white light mode instead of Obsidian `#0a0a0a` and Parchment `#f7f3ef`.

## Optional grow-together fork patch

If exact Blood Sheet theming is wanted inside **all** `pkg/ui/kit` controls without custom control wrappers:

- Add one small patch in `ShareX/blood` (`sharex` branch) letting callers pass or install a 7-slot `ui.Theme` (or extend `kit_theme`) rather than hard-coding `ui.Theme.dark()` / `ui.Theme.light()`.
- Record the patch in `PATCHES.md`, pin the new commit in `binaries/folder-indexer/package.blood`, and offer the design as an upstream issue.
- This is optional for v1; Folder Indexer's window can ship cleanly with custom `ui.Style` values first.

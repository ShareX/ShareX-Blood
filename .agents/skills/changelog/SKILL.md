---
name: changelog
description: Generates or updates a human-friendly CHANGELOG.md from git history, contracts, and codebase state, formatted for ShareX Blood GitHub Release descriptions.
---

# Changelog

Creates or updates a clear, human-friendly root `CHANGELOG.md` for ShareX Blood, formatted so `release-packager manifest --changelog CHANGELOG.md --body-out RELEASE_BODY.md` embeds the matching release section directly into the GitHub Release description.

## Format (required by `release-packager`)

```markdown
## [ShareX <version>](https://github.com/ShareX/ShareX-Blood/releases/tag/v<version>) - YYYY-MM-DD {#v<version>}
```

- `<version>` is plain SemVer without a leading `v` (for example `0.1.0`).
- Place the newest release section immediately below the `# Changelog` header.
- Never link to `https://getsharex.com/changelog`.

## Writing guidelines

1. **Lead with a 1–2 sentence plain-English summary** of what this release gives a ShareX user.
2. **Group into clear, scannable sections:**
   - `### Highlights` — top 3–6 user-visible milestones in plain language.
   - `### Added` — new standalone binaries, UI controls, CLI/JSON capabilities, or packaging additions.
   - `### Changed` / `### Improved` — user-facing UX, performance, or workflow improvements.
   - `### Fixed` — bug fixes described by user-visible symptom rather than internal symbol names.
   - `### Known limits & platform notes` — honest pre-alpha caveats, tested vs. omitted platforms (tested-platform rule in `docs/releases.md`), and policy boundaries (`img.fish` + Amazon S3 only).
3. **Verify against git and code:**
   - Inspect `git log <prev-tag>..HEAD --oneline` (or full history for `0.1.0`).
   - Confirm exact binary count against `tools/release/pure.blood` (`all_binaries()`) and pinned `ShareX/blood` commit in `package.lock`.
   - Avoid raw commit-hash dumps or internal jargon.

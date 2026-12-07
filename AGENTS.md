## Git commits

Every commit an agent creates includes a `Co-authored-by:` trailer naming that agent, such as Claude or Codex, in the form its vendor documents (for Claude: `Co-authored-by: Claude <noreply@anthropic.com>`).

## Testing

At the end of a change, run `scripts/build-windows.ps1`, then `scripts/test-all.ps1`. `test-all.ps1` runs every `scripts/test-*.ps1` and exits non-zero if any fail.

When a change's behavior shows only in the real game, verify it there with the maintainer: see "Manual verification" in `docs/agents/domain.md`.

## Line endings

Working-tree text files are CRLF (LF for `*.sh`), set by `.gitattributes`. Write new files to match, and detect each file's line ending before a scripted edit instead of assuming one.

## Agent skills

### Issue tracker

Issues and specs are tracked in this repository's GitHub Issues. See `docs/agents/issue-tracker.md`.

### Triage labels

Use the five default triage labels: `needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, and `wontfix`. See `docs/agents/triage-labels.md`.

### Domain docs

This is a single-context repository. See `docs/agents/domain.md`.

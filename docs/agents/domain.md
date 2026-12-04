# Domain Docs

How the engineering skills should consume this repo's domain documentation when exploring the codebase.

## Before exploring, read these

- **`GLOSSARY.md`** at the repository root.
- **`docs/adr/`**: read ADRs that touch the area you're about to work in.

If these files do not exist, proceed silently. The `/domain-modeling` skill creates them lazily when terms or decisions are resolved.

## File structure

This is a single-context repository:

```text
/
├── GLOSSARY.md
├── docs/adr/
└── src/
```

## Cross-repository integration

This repository is the Amnesia: The Dark Descent game fork that exposes external game interaction and control over TCP.

Two sibling .NET repositories consume this functionality over TCP (default `127.0.0.1:5150`):

- `../amnesia-multiplayer` is the primary consumer. Its game-facing client lives under `src/Multimnesia.Client`.
- `../streamnesia` (`Streamnesia.Execution.AmnesiaClient`) uses the legacy protocol and pins an older build of this repository. The legacy protocol is intended to be retired (ADR 0004); if Streamnesia upgrades, it moves to the negotiated protocol.

When changing the TCP protocol, connection lifecycle, command handling, responses, events, encoding, framing, or default endpoint:

1. Inspect the corresponding client behavior in `../amnesia-multiplayer`, and in `../streamnesia` when touching the legacy protocol.
2. Keep Sessions that do not negotiate a Protocol Version on the legacy protocol byte-for-byte until it is deliberately retired. Legacy Commands added after Streamnesia's pinned build, such as `chat:`, are exempt (ADR 0007).
3. Account for required coordinated changes or migration work in the consuming repositories.
4. Keep each repository's issue tracking and changes scoped to its own repository.

### Manual verification

`../amnesia-csharp-controller` is an internal development tool, not a consumer. It connects to a running game, sends each typed line unchanged, and prints each received line with a timestamp. See the README section "Manual testing with the Controller" for how to run it.

When a change affects behavior that the automated harnesses cannot fully prove against the real game, verify it in the real game together with the maintainer before closing its issue. Such behavior includes game adapter hooks, Map Script behavior, timing, and in-game states such as the main menu, loading, pause, save loads, or map changes. Split the session:

- You start the game, act as the Controller by connecting to `127.0.0.1:5150` yourself and sending its lines, read the results from the game's `hpl-*.log`, and close the game afterwards, also after a failure.
- The maintainer acts in the game: moving, opening the menu, saving or loading, and reporting what they see.

Write the checklist before starting: for each step, the maintainer's action, the exact lines you send, and the lines expected back or in the log. Legacy `exec:` Commands trigger game behavior and read state during a check, for example `exec:SetPlayerPos(0, 0, 0)`, or `exec:Print("CHECK " + GetLocalVarFloat("Elapsed") + "\n");` to write a Local Variable to the log. Afterwards, report observed against expected values and post them on the issue. When the maintainer cannot join, give them the checklist instead, written for the Controller. [Real-game sessions](../testing/real-game-sessions.md) covers fixture setup and the pitfalls of timing a check.

For enemy manual verification, use the existing encounter in `../amnesia-multiplayer/resources/custom_stories/mp-test-cs/maps/multiplayer-test.map`. Before writing steps, read the entity names, IDs, positions, and activation/patrol behavior recorded in [amnesia-multiplayer#53](https://github.com/amnesia-spelos/amnesia-multiplayer/issues/53), including its comments, and check the map and Map Script in the sibling repository. Tailor Commands to that fixture; identify any additional setup a check requires explicitly.

The Controller only recognizes legacy line markers (`RESPONSE:`, `EVENT:`, and so on). Protocol Version 2 lines appear as `uncategorised`. If a missing Controller feature blocks a check, propose the change in that repository instead of working around it here.

## Use the glossary's vocabulary

When output names a domain concept—in an issue title, refactor proposal, hypothesis, or test name—use the term defined in `GLOSSARY.md`. Avoid synonyms the glossary explicitly rejects.

If a required concept is absent, reconsider whether the project already uses another term or note the genuine gap for `/domain-modeling`.

## Flag ADR conflicts

If output contradicts an existing ADR, surface the conflict explicitly rather than silently overriding it.

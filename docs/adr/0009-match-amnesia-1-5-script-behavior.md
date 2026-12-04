---
status: accepted
---

# Match Amnesia 1.5 script behavior unless it breaks older custom stories

This fork aims to run Custom Stories written for Amnesia 1.5, and to be a faithful target for testing them. Where 1.5's script behavior is known, the fork matches it exactly, quirks included. Where it is unknown, the fork picks the simplest behavior that runs real 1.5 stories and records the guess in the issue that implements it. The one exception is a 1.5 change that stops older custom stories from working: there the fork keeps the 1.4 behavior, so a story that ran on 1.4 still runs.

## Considered Options

- Deciding fidelity feature by feature was rejected. Silent differences from 1.5 make the fork a misleading test target.
- Matching 1.5 without exception was rejected. For example, 1.5 is recalled to silently skip callbacks declared without `&in`, which would break stories written for 1.4.

## Consequences

- A behavior difference from 1.5 is a bug unless it is an older-story compatibility exception.
- Each compatibility exception is named in the issue that implements it.

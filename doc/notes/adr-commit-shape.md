# ADR: Linear fast-forward commits with area prefixes and GNU ChangeLog bullets

**Status:** Decided (2026-09-13; codified 2026-09-14 and 2026-12-02)
**Commits:** `eabe8c8b`, `1b92b681`, `7d57e054`

## Context

The original Apache Subversion repository maintained a 15,578-line
`ChangeLog` file and opened every commit message with a GNU ChangeLog
date/author header (`YYYY-MM-DD  Name  <email>`). That format makes
`git log --oneline` opaque and duplicates per-file history between git
and a flat text file that causes merge churn.

## Decision

1. **`ChangeLog` stays empty (`eabe8c8b`); git history carries the
   record.** Pre-revival commits (2005–2012) and the first two revival
   days (`d14f3913`..`ec67fbd8`) remain untouched in history.
2. **Commit messages follow a four-part shape (`1b92b681`, `7d57e054`):**
   - Subject line: `<area>: <what it does>`, using one of `config:`,
     `lib:`, `tests:`, `util:`, `examples:`, `doc:`, `build:`, or
     `bin:`.
   - Prose body: explains *why* — root cause, standard paragraph, or
     design trade-off.
   - Verification note: states which configuration(s) were built or
     run and the observed result (warning count, assertion/pin diff,
     or equivalence check).
   - GNU ChangeLog bullets: `* path (symbol): change.` in the grammar
     of the historical tree.
3. **History on `master` is linear and fast-forward only** (no merge
   commits).
4. **Commits are self-contained.** Code changes, their tests, pin
   updates, affected documentation notes, and the corresponding `TODO`
   entry removal or update land in the same commit.

## Consequences

- `git log --oneline` and `git log -S<symbol>` provide both quick
  scanning and per-symbol rationale back to 2005.
- Because the queue (`TODO`) moves in lockstep with each fix, every
  revision's `TODO` reflects the actual state of that commit.
- Public tree prose (commit messages, comments, `TODO`, `doc/`) stays
  impersonal: no personal names, hostnames, or "who asked/decided"
  attributions.

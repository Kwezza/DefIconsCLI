# APPLY alias-protection investigation

Investigation date: 26 November 2026

## Executive summary

The previous CLONEICON, SETICON and SETTOOL planners compared
`NameFromLock`-derived destination strings. Their inspections could resolve
existing destination files, but the planners retained only path text for the
active/persistent safety decision. The implementation therefore could not
detect two differently spelled filesystem paths that referred to the same
existing object, and it did not use lock identity for absent targets.

This was a source-confirmed weakness in the common destination preflight.
It is a genuine risk for APPLY when a DOS assignment, link or handler exposes
the active destination as an alias of persistent storage. It is not evidence
that a particular installed Amiga filesystem has the alias.

Host planner tests reproduce the identity gap with synthetic objects: two
different path strings can be assigned one logical object identity and pass
the old path comparison. The improved planner fails closed before invoking
the clone or mutation writer. Handler behavior, soft links, RAM-handler
external hardlinks and link-specific `SameLock` results remain native
verification questions.

No native Amiga was contacted and no installed icon or assignment was
changed.

## Relevant source locations

- `icon_clone_run_with_roots`: `src/icon_clone.c:215`.
- Clone relation checks: `src/icon_clone.c:161` and
  `src/icon_clone.c:190`.
- `icon_mutation_run`: `src/icon_mutation.c:328`.
- Mutation relation checks: `src/icon_mutation.c:186` and
  `src/icon_mutation.c:215`.
- Previous `NameFromLock` target construction:
  `src/icon_clone_amiga.c:257`.
- New DOS identity inspection/classification:
  `src/icon_clone_amiga.c:344` and `src/icon_clone_amiga.c:398`.

Line references describe the 26 November 2026 implementation.

## Safety contracts

- DRYRUN reports the plan, invokes no writer and reports unsafe or
  indeterminate destination identity. Active inspection may still cause
  OS-managed lazy ENV materialization.
- APPLY writes only the active target. It does not intentionally write or
  fall back to ENVARC or the physical SYS archive.
- SAVE writes and verifies persistent state first, then active state. A
  failure in the second stage preserves the established partial-SAVE result.
- CLONEICON remains create-only and byte-preserving.
- SETICON and SETTOOL retain their REPLACE, DiskObject, Default Tool,
  ToolTypes, backup, verification and recovery contracts.

## Production trace

### CLONEICON

`icon_clone_run_with_roots` in `src/icon_clone.c`:

1. Builds the fixed active and persistent destination names.
2. Inspects both complete paths through the backend.
3. Resolves and validates the inherited/fallback source.
4. Canonicalizes the source and both proposed targets.
5. Compares canonical path strings.
6. Runs staged copy only after preflight; SAVE retains persistent-first
   ordering.

### SETICON and SETTOOL

`icon_mutation_run` in `src/icon_mutation.c` follows the same destination
inspection and canonicalization pattern. It then resolves the icon or
inherited DiskObject, performs icon-library inspection, and invokes
`install_icon` only after DRYRUN and all preflight checks.

### Common Amiga backend

`amiga_inspect` in `src/icon_clone_amiga.c` locked and canonicalized existing
objects. `canonicalize_target` locked the parent, called `NameFromLock`, and
appended the requested filename. The planners compared those strings and did
not retain existing file locks. They consequently had:

- path-string detection for equal resolved parent/name paths;
- no existing-file `SameLock` comparison;
- no direct parent-lock identity comparison;
- no separate policy check against
  `SYS:Prefs/Env-Archive/Sys/def_<type>.info`;
- no explicit DISTINCT / ALIAS / INDETERMINATE result.

## Confirmed scenarios

| Scenario | Previous behavior | Result |
| --- | --- | --- |
| Identical resolved destination text | Refused | Already protected |
| Different parents yielding the same textual target | Refused where spelling matched | Path-dependent |
| Existing files with distinct names/paths but shared identity | Not classified by identity | Confirmed weakness |
| Absent files in the same physical parent/name | Equal resolved parent text could detect it | Spelling-dependent |
| Absent files under alternative assignments to one parent | Depends on `NameFromLock` spelling | Not robust |
| Active target aliasing the SYS archive fallback | No dedicated fallback check | Confirmed weakness |
| Unexpected target or parent inspection failure | Failed preflight | Already conservative |

## Protection options

- More canonical path text is inexpensive but remains spelling- and
  handler-dependent and cannot identify distinct paths to one object.
- Existing-file `SameLock` detects object identity when both files exist, but
  cannot protect absent files alone.
- Parent `SameLock` plus the final name protects absent proposals and
  alternative directory assignments.
- The combined design is required: use lock identity when available, retain
  canonical path checks for source safety, protect parent/name identity for
  absent files, check the physical archive location, and fail closed on
  indeterminate required roots.

## Host reproduction

The clone and mutation fake filesystems can now report identity
independently of canonical path spelling. Regression cases cover:

- distinct active and persistent roots;
- different destination strings with one synthetic identity;
- absent targets whose parent/name identity is shared;
- an active target aliasing the SYS archive fallback;
- indeterminate identity;
- writer non-invocation after refusal; and
- unchanged persistent-first SAVE and partial-SAVE behavior.

These are planner-level deterministic regressions, not native filesystem
proofs.

## Unresolved native behavior

The following require separately authorized disposable-root verification:

- soft and hard file links;
- soft and external hard directory links;
- dangling links;
- RAM-handler external-hardlink behavior during lazy ENV retrieval;
- handler-specific `SameLock` behavior and identity stability;
- whether an active ENV lookup materializes an independent working file; and
- races that change identity between preflight and commit.

The implementation performs a bounded second identity preflight immediately
before the first writer call, but it does not claim protection from a
concurrent external filesystem change.

## Recommendation

Add an opaque path-relation callback to each planner file-operation table.
The Amiga backend should own all DOS locks and expose only DISTINCT, ALIAS,
INDETERMINATE or allocation failure. It should compare complete file locks
when both exist, then parent locks and case-insensitive final names. A
separate comparison must cover the active target and the physical SYS
archive path. Command-specific database output policy must remain outside
this icon mechanism.

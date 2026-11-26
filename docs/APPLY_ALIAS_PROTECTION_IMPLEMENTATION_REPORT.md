# APPLY alias-protection implementation report

Implementation date: 26 November 2026

## Implemented behavior

CLONEICON, SETICON and SETTOOL now classify destination relationships through
an opaque backend callback before any writer invocation. The portable
classification values are:

- DISTINCT;
- ALIAS;
- INDETERMINATE; and
- RELATION_OUT_OF_MEMORY.

The Amiga backend in `src/icon_clone_amiga.c` implements the callback using
DOS locks:

1. It locks each complete path. Missing target files are allowed only when
   their genuine missing-object error is observed.
2. It locks each parent directory.
3. If both files exist, `SameLock(...)=LOCK_SAME` on the file locks is an
   immediate alias.
4. If parent locks are the same and final filenames compare
   case-insensitively, the proposed destinations are aliases. This protects
   absent files without locking a nonexistent object.
5. Unexpected complete-path or parent inspection errors, and inability to
   acquire a required parent lock, return INDETERMINATE. The planners report
   an error and invoke no writer.

All acquired locks are released on all implemented return paths.
The main DOS implementation starts at `src/icon_clone_amiga.c:344`;
the relation callback starts at `src/icon_clone_amiga.c:398`.

## Physical archive protection

Each planner also compares the active destination with
`SYS:Prefs/Env-Archive/Sys/def_<type>.info`. A genuinely missing archive
directory is permitted because no archive object exists there; any other
archive inspection failure remains conservative. This is a destination
safety check only. The resolver's use of the archive as a source fallback was
not changed, and no persistent destination fallback was introduced.

## Planners and timing

`src/icon_clone.c` and `src/icon_mutation.c` now:

- validate target identity after target existence inspection;
- retain canonical-path checks for source and direct-path aliases;
- use identity checks for source/destination aliases;
- report an alias explicitly to the command diagnostic;
- repeat destination identity classification immediately before the first
  write; and
- preserve CLONEICON create-only behavior, REPLACE handling, persistent-first
  SAVE and partial-SAVE reporting.

The planner integration starts at `src/icon_clone.c:215` and
`src/icon_mutation.c:328`.

Identity information remains behind the DOS backend interface; portable
planners receive no raw BPTR values.

## Shared helper reuse

The implementation does not reuse `deficons_output_protection` directly.
That module deliberately encodes BACKUP/IMPORT/DELETE policy for installed
preference files and RESTORE is intentionally excluded. Sharing its
database-specific protected paths with icon commands would couple unrelated
policies.

The implementation follows the same low-level rules established by that
module: genuine missing-object classification, `SameLock(LOCK_SAME)`
identity, parent/name checks for absent targets and conservative unexpected
errors.

## Regression coverage

Focused host planner tests cover:

- normal distinct roots for DRYRUN, APPLY and SAVE;
- synthetic identity aliases behind different canonical paths;
- existing mutation targets sharing one identity;
- SETTOOL identity refusal;
- absent destination parent/name alias classification;
- active/physical-archive aliases;
- indeterminate identity refusal;
- no clone/install writer call after refusal; and
- existing source alias, replacement, backup and partial-SAVE contracts.

The focused clone and mutation executables were force-rebuilt and passed.
The Amiga planner/backend objects and disposable native clone-test executable
cross-compiled for CPU 68000. One warning existed in the pre-existing native
test source; no new warning was emitted by the modified production sources.
The complete `make test` host regression suite passed. The production
68000 link completed without new compiler or linker warnings. The resulting
`build/DefIconsCLI` is 134,972 bytes with SHA-256:

```text
78D55845E8F400F34A67EE1FF77CEB93E7CF309B7925A917993A3165A7BFB410
```

## Compatibility and limitations

No command syntax, icon format, library floor or dependency changed. The
same `icon.library` V44 requirement, workbench.library gate and 68000 target
remain.

The following are not proven by host tests:

- DOS-handler-specific `SameLock` semantics;
- soft, hard and dangling link behavior;
- Amiga RAM-handler external hardlinks;
- AmigaOS 3.2 lazy ENV materialization yielding independent active content;
- concurrent identity changes after the bounded pre-write check.

The new checks intentionally refuse when required identity cannot be
established. This avoids a false DISTINCT classification, but legitimate
handler-specific layouts can require native evidence if their DOS locks do
not report the expected independence.

## Proposed native verification

When separately authorized, use the disposable-root harness to verify:

1. distinct ENV and ENVARC directories with absent and existing targets;
2. a shared physical parent under alternative assignments;
3. existing hard/soft file aliases;
4. directory aliases and dangling links;
5. absent targets in a shared parent;
6. missing and inaccessible roots;
7. active physical archive aliases;
8. byte-identical preservation of persistent sentinels after APPLY;
9. valid APPLY on AmigaOS 3.2 lazy ENV storage; and
10. persistent-first SAVE plus second-stage failure.

Ordinary disposable directories cannot faithfully represent RAM-handler
external hardlinks; that case needs a dedicated, separately approved
handler-specific experiment.

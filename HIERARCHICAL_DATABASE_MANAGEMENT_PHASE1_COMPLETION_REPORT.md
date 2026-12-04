# Hierarchical Database Management Phase 1 Completion Report

## Executive assessment

**Phase 1 is ready to proceed to Phase 2 for core database management**, with
runtime reload/reboot persistence and final physical A600 acceptance still
explicitly outstanding.

Version remains the development identity `0.9.0` / Amiga `$VER` `0.9`.

## Summary of outstanding issues addressed

- Fixed SAVE no-op handling so an active MOVE or RENAME that is already
  satisfied can still synchronize divergent persistent content.
- Investigated MOVE ROOT against the official native editor and rejected it as
  editor-incompatible rather than exposing an unsafe command.
- Added isolated live APPLY/SAVE transaction coverage for recursive DELETE,
  MOVE and RENAME.
- Extended representative hierarchy fault injection to MOVE and physical-path
  alias tests to the shared installer.
- Completed native position/hierarchy checks for FIRST, LAST, BEFORE, AFTER,
  whole-subtree moves, parent rename and branching recursive deletion.

## Defects discovered and corrected

### SAVE after active no-op

Before the correction, a MOVE or RENAME no-op returned before SAVE could compare
and synchronize ENVARC with the current ENV state.

The corrected flow:

1. Resolves and validates the active-source operation.
2. Detects that the requested active mutation is already satisfied.
3. For SAVE only, synchronizes the source bytes if persistent content differs.
4. Avoids any transaction when active and persistent content already match.

**PASS** in isolated WinUAE native tests for MOVE and RENAME.

Repeating an already completed recursive deletion, or selecting a renamed type
by its old name, correctly fails because the active source no longer contains
that type.

## MOVE ROOT investigation

Status: **NOT IMPLEMENTED** / technical limitation confirmed.

The binary parser and serializer can represent multiple generation-1 records,
and a temporary prototype promoted `basic` with its `bbasic` child. DefIconsCLI
could parse and CHECK that database. However, opening it in the official
DefIcons Preferences 47.21 editor displayed only the promoted descendant root
and lost the original root hierarchy from the editor view. Attempted native
save then reported `Error processing IFF file`.

No `ROOT` switch is shipped. Existing top-level sibling ordering remains
supported. A nested type must move below an existing real parent.

## Host regression results

- **PASS**: complete `make test` host regression suite.
- **PASS**: recursive DELETE semantic tests.
- **PASS**: MOVE FIRST, LAST, BEFORE, AFTER, reparenting and no-op tests.
- **PASS**: RENAME parent/leaf, case-only, duplicate and invalid-name tests.
- **PASS**: active/persistent physically identical-path APPLY refusal.
- **PASS**: identical-path SAVE single physical write.
- **PASS**: stock 68000 production build.

## WinUAE acceptance results

Target identity:

- **PASS**: `WinUAE`, `127.0.0.1`
- AmigaOS 3.2, Workbench 47.5, 68030, Kickstart 47.111

Isolated native transaction tests:

- **PASS**: recursive DELETE APPLY changes only the disposable active file.
- **PASS**: recursive DELETE SAVE synchronizes both disposable scopes.
- **PASS**: MOVE APPLY changes only the active hierarchy.
- **PASS**: MOVE SAVE after active no-op synchronizes divergent persistent data.
- **PASS**: RENAME APPLY changes only the active database.
- **PASS**: RENAME SAVE using the current active name synchronizes persistent data.
- **PASS**: MOVE active-write fault rolls back and retains both original files.
- **PASS**: existing active/persistent write, verification and rollback fault
  coverage remains passing.

Hierarchy/position checks:

- **PASS**: MOVE FIRST and LAST.
- **PASS**: MOVE BEFORE/AFTER sibling subtrees with descendants.
- **PASS**: MOVE complete multilevel subtree to another parent.
- **PASS**: RENAME a parent containing 24 descendants.
- **PASS**: recursive deletion of a branching 25-entry subtree.
- **PASS**: generated databases passed native CHECK/INFO hierarchy validation.

Rule preservation:

- **PASS**: mutation unit tests compare opaque recognition record bytes for
  unrelated records and moved subtrees.
- **PASS**: generated WinUAE databases retained expected sizes and parsed all
  expected records.

Default icons:

- **PASS**: hierarchy paths do not contain icon-file write operations and
  native reports state files are unchanged.
- Detailed old/new dedicated-icon inspection remains **NOT IMPLEMENTED**.

## Native DefIcons Preferences compatibility

- **PASS**: the official editor opened the known baseline database.
- **PASS**: the editor opened a generated renamed-parent database.
- **PASS**: reordered/reparented and recursive-delete databases were generated
  and independently CHECK-valid.
- **FAIL**: MOVE ROOT prototype was incompatible with the editor as described
  above; the public feature was removed.
- **NOT TESTED**: save/reopen semantic equivalence for every generated database.
  Editor interaction later caused the Amigent transport to become unavailable;
  WinUAE GDB status reported the emulator running, and the session was not
  force-restarted.

## Runtime recognition and persistence

Status: **NOT TESTED**.

No verified native TEST reload/restart, deleted-name disappearance, renamed-name
classification, APPLY reboot disappearance or SAVE reboot persistence was
completed in this phase. Preference-write success is not presented as runtime
recognition evidence.

## Transaction and rollback results

- **PASS**: active MOVE write failure rolled back.
- **PASS**: active/persistent direct transaction, cleanup, verification and
  rollback paths pass through the shared existing installer.
- **PASS**: APPLY refuses physically identical ENV/ENVARC databases without
  changing either.
- **PASS**: SAVE updates an identical physical destination once.
- **PASS**: second-stage SAVE rollback coverage remains passing from the
  existing native transaction suite.
- **NOT TESTED**: a new-command-specific fault at every possible SAVE stage.

## Remaining limitations

- No verified provider reload API; restart/reboot remains necessary when the
  native installation requires it.
- MOVE ROOT is unsupported because of native editor compatibility.
- MOVE and RENAME only provide a generic inherited-icon association warning;
  they do not inspect and separately report old-name/new-name dedicated icons.
- Hierarchy edits never rename, copy, delete or modify icon files.
- Runtime recognition and reboot persistence remain outside the completed
  disposable offline/direct transaction evidence.

## Updated executable

- Target: stock 68000
- Size: 167,984 bytes
- SHA-256: `596D544DF3D543E17FDD67ACC4D46D1F7F09966285B94C88B26B846550EFF966`

## Outstanding items carried to Phase 2

- Detailed old/new icon association inspection and reporting.
- Coordinated database/icon features, if selected for Phase 2.
- Any editor-save limitations requiring broader native compatibility work.

## Outstanding final physical acceptance

All physical A600 validation remains **NOT TESTED**. No physical A600 and no
fleet-wide command was used.

## Phase 2 readiness

**PASS for Phase 2 readiness.** Core hierarchical mutations, SAVE no-op
synchronization, isolated transaction behavior, host regressions and stock
68000 build are established. Runtime recognition/reboot testing and graphical
editor save/reopen coverage must remain explicit Phase 1 limitations rather
than being represented as passed.

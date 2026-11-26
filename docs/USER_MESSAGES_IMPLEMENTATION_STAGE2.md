# DefIconsCLI User Messages - Stage 2 Implementation

**Implementation date:** 26 November 2026  
**Scope:** diagnostics, fallback handling, transaction reporting and final presentation  
**Status:** Complete; 26 November follow-up natively verified

## A. Executive summary

Stage 2 removed routine lookup noise, added verified transaction-state
information, improved AmigaDOS error presentation, and corrected silent
failure paths while preserving command syntax, search order, file transaction
algorithms, return codes and protected machine-readable formats.

The implementation updated 23 audit message families. Expected missing-file
fallbacks are now quiet. Genuine access and read failures retain the affected
path and DOS error, with an operating-system description on Amiga when
`dos.library/Fault()` supplies one. Failed restores now report per-destination
state and recovery artifacts only when the existing transaction records
support them.

## B. Message families affected

| Families | Area | Source locations |
|---|---|---|
| MSG-007, MSG-008 | Database selection and parse failures | `src/main.c`, `src/deficons_import_amiga.c` |
| MSG-013 through MSG-019 | TEST, LIST, INFO, CLONEICON and mutation reports | `src/commands.c`, `src/icon_resolver.c` |
| MSG-021 | Icon-root fallback and probe diagnostics | `src/icon_resolver_amiga.c` |
| MSG-023 through MSG-027 | BACKUP and RESTORE reports/recovery | `src/deficons_backup_amiga.c` |
| MSG-028, MSG-029, MSG-031, MSG-033, MSG-034 | IMPORT INI and DELETE failures/reports | `src/deficons_import_amiga.c` |
| MSG-037, MSG-039 | Host INI and JSON merge failures | `src/deficons_merge_ini.c`, `src/deficons_merge_json.c` |
| MSG-040 | Host validator headings | `src/deficons_validate_ini.c`, `src/deficons_validate_json.c` |

## C. Development diagnostics removed

Expected missing `ENV:` and `ENVARC:` lookups no longer emit filesystem-probe
warnings. The icon resolver also suppresses missing root/icon probes that are
followed by an expected persistent or generic fallback.

The following production details were removed or replaced:

- the `Filesystem lookup failed` report for normal missing-file fallback;
- `Operation: Lock/Open/...` and `Fallback: Attempted` probe wording;
- unexplained merge `Detail` values;
- unexplained parser `Detail` values where the status and byte offset already
  provide the meaningful reason;
- duplicate aggregate compatibility errors after per-rule detailed findings;
- raw `Cannot merge type` wording where the operation can be described as an
  import or insertion.

## D. Expected fallback improvements

Database and icon search order is unchanged. Missing objects remain normal
fallback conditions. Other DOS errors are still reported.

On successful fallback:

```text
DefIconsCLI: Info: The active database is unavailable.
  Using persistent database: ENVARC:deficons.prefs.
```

The selected database is then identified by the command report. Routine
missing-file attempts are not listed.

On an unexpected icon-location error, the resolver reports:

```text
DefIconsCLI: Warning: Cannot inspect the default icon location.
  Path: <path>
  DOS error: <number> (<AmigaDOS text>).
```

## E. AmigaDOS error reporting

`deficons_dos_error_text()` and `deficons_diagnostic_dos_error()` now provide
one bounded, native error-formatting path. Numeric errors remain authoritative.
When `Fault()` returns a non-empty description, output includes both forms.

```text
  DOS error: 205 (Object not found).
```

If `Fault()` is unavailable or returns no text, output remains:

```text
  DOS error: 205.
```

Newly corrected paths capture `IoErr()` immediately after close, write, flush
and rollback operations before cleanup calls can change it. Cleanup warnings
capture their own error separately, so they cannot replace the primary cause.

## F. Silent failure paths corrected

| Operation | Corrected condition | User-visible result |
|---|---|---|
| BACKUP | staged-path construction failure | Cannot prepare the staged backup path |
| BACKUP | staging-directory cleanup failure | Warning identifies the retained directory |
| BACKUP | staged close failure | Original close DOS error is retained and reported |
| RESTORE | staging-path construction failure | Cannot prepare the restore staging paths |
| RESTORE | staged write/flush failure | Cannot write the staged restore, with captured DOS error |
| RESTORE | failed preparation | Per-destination `Not changed` report and `Status: Failed` |
| IMPORT INI | output-directory/staging-path failure | Explicit output-path or staging diagnostic |
| IMPORT INI | host INI parse, import and merge failure | Operation, file, field/type, reason and location |
| Host JSON merge | temporary-file cleanup failure | Warning identifies the retained temporary output |

Generic secondary messages are not added where a detailed cause has already
been reported.

## G. Transaction and recovery reporting

### Successful RESTORE

The report now names only destinations actually selected and verified. An
explicit `DATABASE=` invocation lists one destination. Implicit restore lists
the persistent and active destinations selected by the existing logic.

### Failed RESTORE

The following per-destination states are used from verified recorded state:

- `Not changed`;
- `Original restored`;
- `Created file removed`;
- `Recovery required`.

Incomplete rollback reports held originals, recovery copies and retained
newly-created files only when their existence is supported by the transaction
state. A cleanup failure after all requested destination writes were committed
does not change the committed result into a failed restore.

### CLONEICON, SETICON and SETTOOL

Target states now use sentence case. SAVE partial reports identify the
destination that failed and show recovery guidance only when an actual backup
path is recorded. Updating an active icon file is not described as refreshing
an already displayed Workbench icon.

## H. Remaining Stage 1 formatting corrections

- the version is defined once in `src/deficons_version.h`;
- BACKUP, RESTORE, IMPORT INI and DELETE reports now include `0.8.0`;
- icon and target status values use sentence case;
- version headings, blank lines and final status placement are more consistent;
- the Stage 1 CLONEICON example was corrected: its inherited source and
  persistent target are now different paths;
- command help retains DRYRUN defaults, APPLY/SAVE descriptions and the UNSAFE
  warning.

## I. Before-and-after examples

These examples are illustrative, not native runtime captures.

### Expected missing-file fallback: before

```text
DefIconsCLI: Warning: A filesystem lookup failed.
  Operation: Lock
  Path: ENV:Sys
  DOS error: 205
  Fallback: yes
```

### Expected missing-file fallback: after

```text
DefIconsCLI 0.8.0 - Default Icon Inventory
Database: ENV:deficons.prefs
Scope: Persistent default icons (ENVARC:Sys)
...
```

The normal missing lookup is not displayed.

### Successful rollback

```text
DefIconsCLI: Error: The restored destination failed verification.
  Destination: ENV:DefIcons.prefs
  DOS error: 212 (Object in use).

DefIconsCLI: Error: Restore failed.

Results
  ENV:DefIcons.prefs: Original restored

Status: Failed
Rollback completed.
```

### Incomplete rollback

```text
Results
  ENV:DefIcons.prefs: Recovery required

Status: Failed
Rollback failed.
DefIconsCLI: Warning: Manual recovery is required.
  Destination: ENV:DefIcons.prefs
  Held original: <actual retained path>
  Recovery copy: <actual retained path>
Do not delete the recovery files.
```

### Import failure

```text
DefIconsCLI: Error: Cannot import the type definition.
  Type: flac
  Reason: parent type not found.
```

### Partial SAVE

```text
Results
  Persistent (ENVARC:): Saved and verified
  Active (ENV:):        Update failed

DefIconsCLI: Error: SETICON failed.
  Reason: <recorded operation reason>.
  DOS error: <captured DOS error>.

Status: Partially completed
```

## J. Source files modified

- `src/deficons_diagnostics.{c,h}`: bounded DOS fault-text lookup and fallback.
- `src/deficons_version.h`: single application report-version definition.
- `src/main.c`: quiet expected discovery fallback and improved error detail.
- `src/commands.c`: output consistency and DOS descriptions in reports.
- `src/icon_resolver.c`: sentence-case human-readable statuses.
- `src/icon_resolver_amiga.c`: expected fallback suppression and meaningful
  unexpected-probe warnings.
- `src/icon_clone_amiga.c`: consolidated low-level errors and retained cleanup
  warnings with captured DOS error text.
- `src/deficons_backup_amiga.c`: silent-path diagnostics and restore state.
- `src/deficons_import_amiga.c`: fallback suppression, staging diagnostics and
  import/delete presentation.
- `src/deficons_merge_ini.c`, `src/deficons_merge_json.c`: host utility parser,
  merge and cleanup diagnostics.
- `tests/test_backup_restore.c`, `tests/test_import_output_protection.c`:
  regression assertions and host DOS-description stubs.
- `Makefile`: dependency and diagnostic-helper linkage updates.

## K. Build and test results

Commands executed:

```text
make -f Makefile test
make -f Makefile all test ^
  build\deficons_export_ini.exe ^
  build\deficons_validate_ini.exe ^
  build\deficons_merge_ini.exe ^
  build\deficons_export_json.exe ^
  build\deficons_validate_json.exe ^
  build\deficons_merge_json.exe
git diff --check
```

All commands exited 0. The Amiga 68000 target, all relevant host utilities and
the complete existing host/native-build test set succeeded.

Regression coverage added or strengthened:

- explicit `DATABASE=` RESTORE reports only the selected destination;
- successful restore reports destinations as verified;
- failure before commit reports `Not changed`;
- successful rollback reports `Original restored`;
- incomplete rollback reports `Recovery required`;
- retained recovery-copy paths remain asserted.

### Native runtime verification

The configured WinUAE target was positively identified on 26 November 2026 as
AmigaOS 3.2 with DOS V47.30. The release-acceptance follow-up verified intact
IMPORT/DELETE reports, the `Fault()` description for DOS 205, clean
machine-readable output and the OS Shell's `>data *>errors` separation form.
The original ordinary `>` result was confirmed as deliberate Shell merging of
the command output and error-output channels. See
`RELEASE_ACCEPTANCE_TEST.md` for the retained before/after captures.

## L. Behavioural compatibility

The implementation preserved:

- command syntax and accepted options;
- database and icon search order;
- icon resolution and archive-first behaviour;
- transaction, commit, rollback and recovery algorithms;
- overwrite and alias protections;
- return codes;
- stdout/stderr destinations;
- INI and JSON schemas;
- `LIST FLAT` and other protected machine-readable output;
- the supported operating-system and toolchain requirements.

The complete existing host test suite passed with byte-identity and
transaction assertions intact.

## M. Outstanding work

- Existing low-level DOS errors in unchanged rare branches still display only
  their numeric value, although new shared error-reporting paths use `Fault()`.
- No unrelated transaction or resolution defect was found.


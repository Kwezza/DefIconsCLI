# DefIconsCLI User Messages - Stage 1 Implementation

**Implementation date:** 26 November 2026  
**Scope:** wording, terminology, report presentation and help text  
**Status:** Complete

This document records the first implementation stage defined by
[`USER_MESSAGES_AUDIT.md`](USER_MESSAGES_AUDIT.md) and
[`USER_MESSAGES_PROPOSAL.md`](USER_MESSAGES_PROPOSAL.md). It does not replace
those historical documents.

## Summary

Stage 1 applied one user-facing style across the production command reports,
diagnostics and host INI/JSON utilities:

- errors use `DefIconsCLI: Error: ...`;
- warnings use `DefIconsCLI: Warning: ...`;
- contextual information uses `DefIconsCLI: Info: ...`;
- complete diagnostic sentences use a final full stop;
- prose uses British English and ASCII text;
- `Active (ENV:)` and `Persistent (ENVARC:)` are distinguished consistently;
- `DRYRUN`, `APPLY` and `SAVE` outcomes use the approved status vocabulary;
- report headings and status placement are consistent;
- `LIST FLAT` and the INI/JSON document schemas remain unchanged; and
- no progress reporting, timing or new filesystem probes were added.

Thirty-eight of the 43 audited message families received presentation updates.
The remaining five families were retained intentionally because they are
protected data formats, host usage, progress-policy decisions or low-level
length validation.

## Command presentation standardised

Presentation was standardised for these commands:

- `BACKUP`
- `RESTORE`
- `LIST`
- `LIST VERBOSE`
- `LIST ICONS`
- `LIST INHERITED`
- `CHECK`
- `INFO`
- `TEST`
- `CLONEICON`
- `SETICON`
- `SETTOOL`
- `IMPORT INI`
- `DELETE`
- `EXPORT INI`

The supporting INI/JSON export, validation and merge utilities were also
aligned where their output is human-readable. Machine-readable `LIST FLAT`,
exported INI and exported JSON remain unchanged.

## Source files modified

- `src/main.c`
- `src/commands.c`
- `src/deficons_workbench.c`
- `src/deficons_backup_amiga.c`
- `src/deficons_import_amiga.c`
- `src/icon_resolver_amiga.c`
- `src/icon_clone_amiga.c`
- `src/deficons_export_ini.c`
- `src/deficons_export_json.c`
- `src/deficons_merge_ini.c`
- `src/deficons_merge_json.c`
- `src/deficons_validate_ini.c`
- `src/deficons_validate_json.c`
- `tests/test_backup_restore.c`

## Original message IDs affected

The following original audit families were updated:

- MSG-001, MSG-002, MSG-003
- MSG-005 through MSG-034, except MSG-004
- MSG-036 through MSG-040

MSG-004 was retained as useful length validation. MSG-035 host utility usage
remains accurate. MSG-041 and MSG-042 are protected data formats. MSG-043 keeps
the explicit decision not to introduce progress messages.

## Significant deviations from the proposal

1. The common `DefIconsCLI: Error:`, `Warning:` and `Info:` convention was
   applied to supporting host utilities as well as the main Amiga executable.
   The task requires one presentation style throughout the application; the
   proposal's suggestion to defer a host prefix would otherwise leave two
   visible styles.
2. Validator success output now includes an operation heading and one final
   `Status: Validation passed` line. Labels such as `Recognition rules` improve
   meaning without changing the validated data or return code.
3. Successful `RESTORE` output does not enumerate inferred persistent and
   active destinations. An explicit `DATABASE=` restore affects only that
   destination, and carrying verified per-destination data into the report is a
   Stage 2 diagnostic change.
4. `CLONEICON` and mutation reports display an outcome once in the top-level
   `Status` field. The proposal's separate final success sentence was omitted to
   avoid repeating the same outcome.
5. Development-oriented fallback labels are now written as `Warning` reports
   with labelled operation, path, DOS error and fallback fields. Suppressing
   expected unsuccessful fallback attempts remains a Stage 2 control-flow
   change.
6. A `SAVE` partial mutation offers recovery instructions only when a backup
   path is present in the report.

## Representative before and after reports

### Database backup

Before:

```text
Source: ENV:DefIcons.prefs
Backup: Work:Backups/DefIcons.prefs
Types: 124
Bytes copied: 18240
Backup verification: PASS

Backup completed successfully.
```

After:

```text
DefIconsCLI - Database Backup

Source:       ENV:DefIcons.prefs
Destination:  Work:Backups/DefIcons.prefs
Types: 124
Bytes copied: 18240
Verification: Passed

Status: Completed successfully
```

The before example was written to the diagnostic stream; Stage 1 preserves its
output stream.

### CLONEICON DRYRUN

Before:

```text
DefIconsCLI 0.8.0

Database:        ENV:DefIcons.prefs
Operation:       CLONEICON
Type:            sound
Mode:            DRYRUN
Status:          SUCCESS

Action:          Would create a dedicated icon
No changes made.
```

After:

```text
DefIconsCLI 0.8.0 - Clone Default Icon

Database:        ENV:DefIcons.prefs
Operation:       CLONEICON
Type:            sound
Mode:            DRYRUN
Status:          Validation passed

Source type:     sound
Source icon:     ENVARC:Sys/def_project.info
Source status:   Valid
Source scope:    PERSISTENT
Active target:   ENV:Sys/def_sound.info (NOT PRESENT)
Persistent target: ENVARC:Sys/def_sound.info (Not present)
Action:          Would create a dedicated default icon
No icon files changed.
```

### IMPORT INI

Before:

```text
DefIconsCLI - IMPORT INI

Database: ENV:deficons.prefs
Imported type: flac
Parent: sound

Original types: 124
Resulting types: 125
Recognition records preserved: 124
Hierarchy validation: PASSED
Position validation: PASSED
Output verification: PASSED

Output: Work:DefIcons-new.prefs
Original database unchanged.
Installed preferences unchanged.
```

After:

```text
DefIconsCLI - Import Type Definition

Source database: ENV:deficons.prefs
Imported type: flac
Parent: sound

Original types: 124
Resulting types: 125
Recognition types preserved: 124
Hierarchy validation: Passed
Position validation: Passed
Output verification: Passed

Results
  Output database: Created and verified
  Selected source database: Unchanged
  Active DefIcons database: Unchanged
  Default icons: Unchanged

Output: Work:DefIcons-new.prefs
Status: Completed successfully
```

### LIST ICONS

Before:

```text
DefIconsCLI 0.8.0
Database: ENV:deficons.prefs
Resolution: filesystem-derived; not the live Workbench cache
Inventory: PERSISTENT=ENVARC:Sys; ENV: is not probed
Active metadata can be inspected with INFO TYPE=<name>.
```

After:

```text
DefIconsCLI 0.8.0 - Default Icon Inventory
Database: ENV:deficons.prefs
Scope: Persistent default icons (ENVARC:Sys)
Basis: Filesystem-derived; not the live Workbench cache
Active icons: Not inspected
Use INFO TYPE=<name> to inspect active icon metadata.
```

## Development-oriented wording removed

The following wording was removed from normal report presentation:

- `OK (production parser)`;
- `Native identification test`;
- `failed flushing INI output`;
- raw `ERROR:` and `WARNING:` severity labels;
- `SUCCESS`, `PARTIAL` and `OUT OF MEMORY` as displayed operation outcomes;
- `Saved and activated` as an active Workbench claim;
- repeated `No changes made` wording that did not state its scope;
- `preferences` where `DefIcons database` or `output database` is accurate;
- raw `DOS operation=... path=... fallback-attempted=...` formatting; and
- `ACTIVE=NOT INSPECTED` row suffixes.

## Remaining development-oriented output

The remaining low-level text is deliberately not suppressed in Stage 1:

- Parser and serializer status strings can still appear as the reason for an
  operation-specific error.
- Expected `Object not found` and `Directory not found` fallback attempts can
  still produce warning blocks before a successful fallback.
- Some merge failures still include an uninterpreted numeric `detail` or
  `escaped characters` value.
- INI merge utility parse, import and merge helpers still have silent failure
  paths.
- A few report branches can emit both a generic command failure and retained
  lower-level detail.
- DOS error numbers are retained, but AmigaDOS fault descriptions are not yet
  displayed.

## Outstanding diagnostic work for Stage 2

The following work was not implemented because it requires additional
diagnostic or control-flow logic:

1. Suppress expected unsuccessful fallback attempts.
2. Preserve and classify the original `IoErr()` before later DOS calls.
3. Add AmigaDOS fault descriptions.
4. Remove remaining raw low-level diagnostic strings from normal output.
5. Consolidate lookup errors into operation-specific messages.
6. Capture and report silent staging-path, write, flush and cleanup failures.
7. Interpret merge detail values only where a status gives them meaning.
8. Add missing host INI parse/import/merge diagnostics.
9. Aggregate verified rollback and recovery state by destination.
10. Report additional verified restore destinations without assuming defaults.
11. Improve silent failure paths and verify recovery information.
12. Consider any stdout/stderr stream destination changes separately.

No part of that list was started in Stage 1.

## Build and test results

The following completed with exit code 0:

```text
make -f Makefile all test ^
  build/deficons_export_ini.exe ^
  build/deficons_validate_ini.exe ^
  build/deficons_merge_ini.exe ^
  build/deficons_export_json.exe ^
  build/deficons_validate_json.exe ^
  build/deficons_merge_json.exe
```

This rebuilt the Amiga 68000 target, rebuilt all named host utilities and ran
the repository's complete `make test` target. The rollback wording assertions
were updated to require the new `Manual recovery is required`,
`Held original` and `newly created file` information.

## Runtime behaviour requiring further verification

No WinUAE/Amiga runtime session was used for Stage 1. The following remains
reviewed statically or covered only by host tests:

- wrapping in an 80-column Amiga Shell;
- real `ENV:`/`ENVARC:` fallback and assignment display;
- expected and unexpected native filesystem fallback sequences;
- all rare `RESTORE` rollback and incomplete-recovery branches;
- DRYRUN/APPLY/SAVE report variants on the configured Amiga target;
- AmigaDOS fault text; and
- redirected stdout and stderr behaviour.

Application control flow, command syntax, accepted options, safety checks,
return codes, output stream destinations, transaction behaviour and INI/JSON
schemas were not changed. No progress messages were introduced.

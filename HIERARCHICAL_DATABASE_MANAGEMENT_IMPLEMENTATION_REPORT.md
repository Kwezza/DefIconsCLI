# Hierarchical Database Management Implementation Report

> Superseded for completion status by
> `HIERARCHICAL_DATABASE_MANAGEMENT_PHASE1_COMPLETION_REPORT.md`.

## 1. Implementation summary

Phase 1 implements one-mutation recursive `DELETE`, complete-subtree `MOVE`,
and hierarchy-preserving `RENAME`. All operations reuse the existing parser,
serializer, compatibility checks, output-path protection, and transactional
database installer.

Overall result: **PASS** for host coverage and disposable WinUAE offline
acceptance. Live installed-database APPLY/SAVE acceptance and physical A600
testing are **NOT TESTED** in this phase.

## 2. Version number changes

- `DEFICONS_CLI_VERSION`: `0.9.0`
- Embedded Amiga `$VER`: `DefIconsCLI 0.9`
- Built-in usage text: updated with all hierarchy commands

## 3. Final command syntax

```text
DefIconsCLI DELETE TYPE=<name> [RECURSIVE] [DATABASE=<path>]
    [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
DefIconsCLI MOVE TYPE=<name> [PARENT=<parent>]
    [FIRST|LAST|BEFORE=<type>|AFTER=<type>] [DATABASE=<path>]
    [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
DefIconsCLI RENAME TYPE=<name> NEWNAME=<new-name> [DATABASE=<path>]
    [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

MOVE requires `PARENT` or a positioning option. PARENT without a position uses
LAST. Omitted destination mode remains DRYRUN.

## 4. Architectural decisions

- Hierarchy is edited as a pre-order permutation of parsed records.
- Original record bytes remain opaque and are copied unchanged except for the
  name bytes in the selected RENAME record.
- Parent indices, generations, child flags and traversal transitions are
  rebuilt before full serialization and reparsing.
- Top-level entries support sibling repositioning. There is no synthetic
  root-parent representation, so MOVE cannot name a root parent.
- Case-only rename is supported because the database can store the new
  spelling and comparisons remain case-insensitive.

## 5. Source files modified

Primary files:

- `src/deficons_merge.c` and `src/deficons_merge.h`
- `src/deficons_import_amiga.c` and `src/deficons_import_amiga.h`
- `src/deficons_import_args.c` and `src/deficons_import_args.h`
- `src/main.c`
- `src/deficons_workbench.c` and `src/deficons_workbench.h`
- `src/deficons_backup_amiga.c`
- `src/deficons_version.h`
- `tests/test_merge.c`
- `tests/test_import_args.c`

Documentation includes `README.md`, `CHANGELOG.md`, `docs/CommandList.md`,
and `docs/PROJECT_STATUS.md`.

## 6. Hierarchy editing algorithms

Recursive DELETE locates one unambiguous type, removes the contiguous subtree
from its first record through the point before the next non-descendant, and
rebuilds parent relationships for all remaining records.

MOVE removes the selected contiguous subtree from an index list, resolves the
destination parent and sibling reference, inserts the subtree at one new
position, and changes only the selected root's external parent. Descendant
relationships and relative order remain unchanged.

RENAME replaces only the NUL-terminated name at the start of the selected raw
record. The following recognition action stream, hierarchy position, parent and
descendants remain unchanged.

## 7. Transaction and rollback integration

All writes use the existing shared output or installed-database transaction
services. Proposed databases are serialized, reparsed and compatibility-checked
before a write. APPLY and SAVE retain existing verified write and rollback
behavior.

APPLY now fails before starting a transaction if active and persistent
database paths resolve to the same physical database. SAVE continues to update
an identical physical database once.

## 8. Default icon implications

- **PASS**: no hierarchy command writes, renames or deletes `.info` files.
- MOVE and RENAME reports warn that inherited icons and Default Tools may
  change.
- Live dedicated-icon inspection and old/new-name association reporting are
  **NOT TESTED**; offline operations do not associate the output with the
  installed icon collection.

## 9. Automated test results

- **PASS**: complete existing host `make test` regression suite.
- **PASS**: recursive leaf, parent, branching and multilevel subtree deletion.
- **PASS**: move FIRST/LAST/reparent, subtree preservation, no-op, cycle and
  reference rejection.
- **PASS**: rename leaf/parent shape preservation, case-only spelling,
  duplicate, invalid-path-character and exact no-op behavior.
- **PASS**: stock 68000 production build.

Full fault-injection matrices for every new command and exhaustive destination
mode coverage are **NOT TESTED**. The operations use the same installer that is
covered by existing IMPORT/DELETE transaction tests.

## 10. WinUAE acceptance test results

Target identity was verified as WinUAE at `127.0.0.1`, AmigaOS 3.2,
Workbench 47.5, 68030, Kickstart 47.111.

- **PASS**: recursive DELETE DRYRUN reported the complete 12-entry `sound`
  subtree (11 descendants), 125 to 113 entries.
- **PASS**: recursive DELETE OUTPUT created and verified a 113-entry database.
- **PASS**: MOVE moved `flac` from `sound` to `picture`; native INFO confirmed
  the new parent and generation.
- **PASS**: RENAME changed `flac` to `flacaudio`; native INFO confirmed the
  new name under `sound`.
- **PASS**: native CHECK reported valid hierarchy structure for all generated
  databases with zero database errors.
- **PASS**: recursive deletion of `sound` was confirmed absent by INFO RC 10.
- **PASS**: MOVE FIRST DRYRUN completed without modifying the source.

Warnings from CHECK concerned existing icon/default-tool environment findings,
not database structure.

## 11. Existing regression test results

**PASS**: the complete existing host suite, including parser, serializer,
compatibility, INI import/export, IMPORT/DELETE merge, argument validation,
icon resolution, icon mutation, backup/restore and output protection.

## 12. Known limitations

- MOVE ROOT is unsupported. Multiple generation-1 records are decodable, but
  the official editor loses the original root view and cannot reliably save
  the promoted arrangement. Existing top-level siblings can still be reordered.
- No verified DefIcons runtime reload interface is used.
- Default icon file association is only warned about, never coordinated with
  the database transaction.
- A RENAME does not rename old dedicated icons or create new-name icons.

## 13. Unverified behaviour

- **NOT TESTED**: new-command live APPLY and SAVE on installed preferences.
- **NOT TESTED**: restart persistence and native recognition reload after MOVE
  or RENAME.
- **NOT TESTED**: official graphical DefIcons editor open/save/reopen of all
  new operation outputs.
- **NOT TESTED**: every fault-injection point and protected alias topology for
  each new command.

## 14. Outstanding physical A600 acceptance tests

All physical A600 testing is **NOT TESTED** and remains a separate phase. No
physical A600 or fleet-wide command was used.

## 15. Final executable

- Target: stock 68000
- Size: 167,984 bytes
- SHA-256: `596D544DF3D543E17FDD67ACC4D46D1F7F09966285B94C88B26B846550EFF966`

## 16. Example commands

```text
DefIconsCLI DELETE TYPE=sound RECURSIVE DRYRUN
DefIconsCLI DELETE TYPE=sound RECURSIVE SAVE
DefIconsCLI MOVE TYPE=wav FIRST DRYRUN
DefIconsCLI MOVE TYPE=flac PARENT=picture LAST SAVE
DefIconsCLI MOVE TYPE=wav AFTER=mp3 APPLY
DefIconsCLI RENAME TYPE=flac NEWNAME=flacaudio DRYRUN
DefIconsCLI RENAME TYPE=flac NEWNAME=flacaudio SAVE
DefIconsCLI MOVE TYPE=flac PARENT=picture DATABASE=RAM:source.prefs OUTPUT=RAM:moved.prefs
```

## 17. Recommended next steps

1. Add native APPLY/SAVE and rollback fault-injection coverage for MOVE and
   RENAME on disposable WinUAE assignments.
2. Open and save generated databases in the official DefIcons editor.
3. Verify runtime recognition and reboot persistence using disposable
   installed-database copies.
4. Run the separate approved physical A600 acceptance plan.
5. Publish the final 0.9 binary only after those limitations are resolved or
   explicitly accepted.

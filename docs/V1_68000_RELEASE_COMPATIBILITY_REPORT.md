# DefIconsCLI v1.0 68000 Release Compatibility Report

Date: 4 December 2026

## Target and release candidate

- Target: WinUAE at `127.0.0.1:6801`
- System: AmigaOS 3.2, Kickstart 47.102, Workbench 47.5
- Processor: Motorola 68000, no FPU
- Initial memory: 1,849,720 bytes Chip RAM and 5,879,560 bytes Fast RAM
- Initial Shell stack: 65,536 bytes
- DefIcons: 47.9
- Executable: `build/DefIconsCLI`
- Version: DefIconsCLI 1.0 (4.12.2026)
- Size: 214,000 bytes
- SHA-256: `A1B42E945267A0479043C0CE0887B19FA20348DB493F31BDFC6D8A0F8500E65E`
- Git revision: `99d67215daa0f8f07b63c00c80383b9118f325ab`
- Working tree: modified production source, documentation and test files; the
  release executable remained the identified 214,000-byte build above.

## Exercise results

| Exercise | Result | Evidence |
|---|---|---|
| A: Basic execution and inspection | PASS | Introduction, HELP, `LIST VERBOSE`, `INFO TYPE=mod`, `TEST`, and `CHECK ALL QUIET` executed on the 68000 build. The text fixture was identified as `ascii`. |
| A: CHECK ALL pre-existing findings | NOT APPLICABLE to application failure | The 124-type baseline had two pre-existing icon errors, two warnings, and two unverified Default Tool findings; the database and icons were otherwise valid. |
| B: Backup/export/import/restore | PASS | BACKUP created a 2,752-byte verified backup. EXPORT INI produced a complete 124-type representation. IMPORT REPLACE OUTPUT produced a structurally valid 124-type database. Explicit RESTORE reproduced the backup byte-for-byte. |
| C: Temporary recognition and rename | PASS | `dic68000test` was imported with APPLY, repositioned before `ascii`, and recognised by native TEST. `RENAME ... SAVE` created `dic68000saved` in both scopes; native TEST resolved that name. |
| D: Default icon management | PASS | CLONE, SETTOOL, SETTOOLTYPE, BACKUPICON, DELETETOOLTYPE and RESTOREICON completed; INFO verified `SYS:Tools/TextEdit` and `DIC68000TEST=verified` in active and persistent icons. |
| D: CLONEICON SAVE | FAIL | CLONEICON SAVE returned RC 10/DOS 203 on the active lazy-ENV stage after creating the persistent dedicated icon. INFO showed the resulting active and persistent icon state as identical; the command did not itself complete cleanly. |
| E: Reboot persistence | PASS | A controlled WinUAE reboot preserved `dic68000saved`, its dedicated icon, Default Tool and Tool Type. Native TEST continued to identify the fixture after reboot. |
| F: 16 KB Shell stack | FAIL / NOT SAFE | The bounded 16 KB `Execute` script interrupted Amigent connectivity and the guest subsequently restarted; it is not counted as a successful workload. The original 65,536-byte Shell stack was restored by reboot. |
| F: 8 KB Shell stack | NOT TESTED | Not attempted after the 16 KB guest restart. |
| F: Stack declaration and memory | NOT APPLICABLE / inconclusive | No embedded executable stack declaration was found in the source. Chip and Fast RAM were not profiled as peak consumption; they are whole-system before/after observations only. |
| G: Cleanup and restoration | PASS | The temporary type and dedicated icon were removed, both databases were restored from independent baselines, and host SHA-256 values matched exactly. CHECK ALL reported no recovery artifacts after cleanup. |

## Representative commands

```amiga
Version Work:DefIconsCLI68000Release/DefIconsCLI FULL
DefIconsCLI HELP
DefIconsCLI LIST VERBOSE
DefIconsCLI INFO TYPE=mod
DefIconsCLI TEST <fixture>
DefIconsCLI CHECK ALL QUIET
DefIconsCLI BACKUP FILE=<backup>
DefIconsCLI EXPORT INI >database-export.ini
DefIconsCLI IMPORT INI FILE=<ini> REPLACE OUTPUT=<prefs>
DefIconsCLI RESTORE FILE=<backup> DATABASE=<restored> SAVE
DefIconsCLI IMPORT INI FILE=<ini> APPLY
DefIconsCLI MOVE TYPE=dic68000test BEFORE=ascii APPLY
DefIconsCLI TEST <binary-fixture>
DefIconsCLI RENAME TYPE=dic68000test NEWNAME=dic68000saved SAVE
DefIconsCLI CLONEICON TYPE=dic68000saved SAVE
DefIconsCLI SETTOOL TYPE=dic68000saved TOOL=SYS:Tools/TextEdit SAVE REPLACE
DefIconsCLI SETTOOLTYPE TYPE=dic68000saved KEY=DIC68000TEST VALUE=verified SAVE REPLACE
DefIconsCLI BACKUPICON TYPE=dic68000saved FILE=<icon-backup> SCOPE=PERSISTENT REPLACE
DefIconsCLI DELETETOOLTYPE TYPE=dic68000saved KEY=DIC68000TEST SAVE REPLACE
DefIconsCLI RESTOREICON TYPE=dic68000saved FILE=<icon-backup> SAVE REPLACE
DefIconsCLI DELETEICON TYPE=dic68000saved SAVE
DefIconsCLI DELETE TYPE=dic68000saved SAVE
DefIconsCLI RESTORE FILE=<ENV-baseline> SAVE
```

## Observed compatibility defects

1. **CLONEICON SAVE DOS 203**
   - `CLONEICON ... SAVE` returned RC 10 and DOS 203 for the active lazy-ENV
     stage after successfully creating the persistent icon.
   - Subsequent INFO and mutation commands showed both scopes with the
     dedicated icon. This is a release-blocking inconsistency if the reported
     return result is expected to be the authoritative transaction outcome,
     although the visible result was usable and later operations completed.

2. **16 KB Shell stack guest restart**
   - `CHECK ALL QUIET` in a disposable 16 KB stack script lost Amigent
     connectivity and the guest restarted. Debug log contained no diagnostic
     output, and the Amiga status reported that the system had started again.
   - The 65,536-byte Shell stack was restored after reboot.
   - This is a release-blocking unknown for the limited 16 KB scenario until
     reproduced and diagnosed; no 8 KB test was attempted.

The explicit active-only database RESTORE also initially returned DOS 203 and
created recovery files because of lazy-ENV. The subsequent persistent-then-
active `RESTORE ... SAVE` succeeded and restored both exact baseline databases.
The temporary held/recovery artefacts were removed after successful restoration.

## Database restoration

All independent original and final files were 2,752 bytes. The original ENV
and ENVARC baselines, database backup, and final restored ENV/ENVARC copies
all had SHA-256:

`3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`

The export/import round trip reconstructed 124 types semantically. The
offline imported file had a different canonical byte/padding value but
preserved the complete hierarchy and was accepted as structurally valid.

## Memory and stack observations

- Initial status: 1,849,720 bytes Chip RAM; 5,879,560 bytes Fast RAM.
- Post-persistence status before stack testing: 1,849,720 bytes Chip RAM;
  5,754,200 bytes Fast RAM.
- Post-restart status: 1,996,088 bytes Chip RAM; 6,200,408 bytes Fast RAM.
- These system-wide observations do not establish peak or attributable memory
  consumption.
- No embedded minimum stack declaration was identified in the current source.
  The conservative tested setting remains 65,536 bytes.

## Final environment

- Temporary recognition type absent.
- Temporary dedicated icon absent.
- Active and persistent recognition databases both contain 124 types.
- Active/persistent databases are byte-identical to the original baselines.
- CHECK ALL has no recovery artifacts.
- Remaining CHECK ALL findings match the original pre-existing configuration
  warnings/errors.
- DefIcons remains running and the target returns to AmigaOS 3.2 68000 state.

## Conclusion

**FAIL: The 68000 release compatibility exercise found two release-blocking
compatibility concerns: a CLONEICON SAVE DOS 203 partial-transaction result and
a guest restart during the 16 KB CHECK ALL workload.**

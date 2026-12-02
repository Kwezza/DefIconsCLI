# Direct recognition database editing Phase 2B regression

Date: 2 December 2026

## Result

**READY FOR PHYSICAL A600 ACCEPTANCE WITH KNOWN LIMITATIONS**

The final 68000 production executable passed the complete host regression,
the installed WinUAE direct-database sequence, twenty disposable native
direct-transaction cases, and ten repeated SAVE/DELETE cycles. Phase 2B found
and fixed one additional active-shadow defect: a failed `Close` during a
shadow copy was previously not propagated.

Two requested acceptance areas remain uncompleted: an independently configured
native alias topology and Open/Save As/reopen in the official preferences
editor. These do not reduce the demonstrated installed-database integrity
results, but they remain explicit limitations.

## Identified executable

- Version: DefIconsCLI 0.8.0.
- Build: VBCC 2022-04-28, `+aos68k`, `-c99 -cpu=68000 -O2 -size -final`.
- Source base: commit `349191c797cee0f1d5cdb15bcafd893fb324defc` plus the
  recorded uncommitted Phase 2/2B source and test work.
- Binary size: 153,184 bytes.
- Binary SHA-256:
  `15D63ECC1DCE5E78C7FCC71606D3CAF806FA536A09C4EFAC06BD659C34755140`.
- The exact binary above was transferred to
  `Work:DefIconsDirectPhase2B/DefIconsCLI` and used for all Phase 2B installed
  WinUAE acceptance operations.

All evidence below after the close-propagation fix belongs to this identified
binary. The earlier Phase 2 hash
`A416782B6A6CDAE1B83DE03C623272EBD481EDB1FF4414DDB9102F5973E241C2`
is historical evidence only.

## Environment and scope

- Target: WinUAE at `127.0.0.1`; identity confirmed before disposable work.
- AmigaOS 3.2, Kickstart 47.111, Workbench 47.5.
- 68030/68882, 2 MiB Chip RAM and 256 MiB Fast RAM.
- No physical A600 or fleet-wide operation was performed.
- Installed writes were limited to the documented disposable WinUAE database
  sequence. Original active and persistent databases were backed up first.

## Complete host regression

`make -B all`, followed by the complete `make -B test`, exited 0. The run
contained exactly 349 `PASS` markers and zero `FAIL` markers.

Covered commands and behavior included:

- LIST, INFO, CHECK and TEST support.
- EXPORT/IMPORT/REPLACE/DELETE INI.
- Direct argument modes, omitted-mode DRYRUN, conflicts and DATABASE refusal.
- BACKUP, RESTORE, CLONEICON, SETICON and SETTOOL.
- Offline OUTPUT create-only protection.
- Parser, serializer, hierarchy, positioning and editor-compatibility checks.
- Recovery, rollback, partial-write, cleanup and fault-injection paths.

## Defect discovered: ignored shadow-copy close failure

The first enhanced native run injected a failed `Close` while writing the
active shadow. The database bytes happened to have reached the destination,
but the transaction code ignored the close result and could report a verified
commit. Phase 2B changed the shared copy routine to require successful close
of both the destination and source handles. Close failure now makes the
commit fail and invokes rollback.

The rebuilt production executable and the complete host suite passed after
the correction.

## Native active-shadow transaction matrix

The 68000 test-only direct-database harness used
`RAM:DefIconsDirect-Phase2/` only. It was linked with the native DOS fault
injector and completed with RC 0 and 20 `PASS` results.

| Case | Result |
|---|---|
| Initial disposable database preparation | PASS |
| DRYRUN byte preservation | PASS |
| APPLY active-only update | PASS |
| Duplicate APPLY refusal | PASS |
| Recovery-copy creation/open failure | PASS; active remained original |
| Recovery-copy verification failure | PASS; active remained original |
| Active destination open failure | PASS; original restored |
| Partial active destination write | PASS; original restored |
| Active destination close failure | PASS; original restored |
| Final active verification failure | PASS; original restored |
| Recovery cleanup failure | PASS; committed bytes retained and RC warning reported |
| Failed rollback | PASS; failure reported and recovery retained |
| Divergent-scope SAVE preparation | PASS |
| Divergent-scope synchronization | PASS |
| REPLACE SAVE hierarchy preservation | PASS |
| IMPORT/DELETE SAVE byte-identical round trip | PASS |
| Initially missing persistent destination | PASS |
| Missing persistent destination creation/verification | PASS |

The failed-rollback scenario retained a specifically reported `recovery.prefs`
inside its transaction directory. No failure silently left a new verified
database represented as original data.

The two persistent-first rollback paths additionally remain covered by the
existing native RESTORE fault harness and the host direct-SAVE tests.

## Installed WinUAE acceptance sequence

The original active and persistent files were both:

- 2,752 bytes.
- 124 recognition types.
- SHA-256
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.

Baseline LIST returned 124. CHECK returned RC 5 with zero errors, three
warnings and two unverified tool paths. Baseline TEST identified the
controlled content as `ascii`.

| Step | Result |
|---|---|
| IMPORT omitted mode | PASS, RC 0; correctly treated as DRYRUN |
| IMPORT DRYRUN | PASS, RC 0; no installed change |
| IMPORT APPLY | PASS, RC 0; ENV 125, ENVARC 124; immediate `flac` recognition |
| Reboot after APPLY | PASS; 124 restored and TEST returned `ascii` |
| IMPORT SAVE | PASS data commit, RC 5; both 125; cleanup directory warning |
| REPLACE DRYRUN | PASS, RC 0 |
| REPLACE APPLY | PASS, RC 0; active corrected rule verified |
| Reboot after APPLY replacement | PASS; persistent original-offset rule returned |
| REPLACE SAVE | PASS data commit, RC 5; corrected rule persisted |
| DELETE DRYRUN | PASS, RC 0 |
| DELETE APPLY | PASS, RC 0; active 124, persistent 125 |
| Reboot after DELETE APPLY | PASS; persistent 125 returned |
| DELETE SAVE | PASS data commit, RC 5; both 124 |
| Final reboot | PASS; both 124 and native TEST returned `ascii` |
| Final database comparison | PASS; both hashes exactly matched originals |

The corrected-recognition check was repeated using `.txt` files to avoid the
rule's `#?.flac` filename alternative. A file containing `fLaC` at offset zero
identified as `ascii`; a file containing it at offset ten identified as `flac`.
Both results returned RC 0.

APPLY-only deletion after this focused check restored the active database to
124 types. No final persistent modification remained.

## Icon preservation

Before testing:

- ENV contained one materialized `def_*.info` file.
- ENVARC contained 39 `def_*.info` files.
- All relevant files were copied to the Windows evidence area and hashed.

After the installed sequence and post-reboot comparison:

- All 39 persistent icon names and SHA-256 hashes were unchanged.
- The active lazy-ENV materialization returned to its six-file pre-test
  inventory after reboot, including the same one `def_*.info`.
- No default icon was deleted or created.
- No Default Tool or ToolType changed.
- CHECK continued to report the same 27 direct icons and 97 inherited types.
- Deleting `flac` did not delete an associated icon.

Temporary lazy materialization is therefore distinguished from modification.

## Repeated SAVE and cleanup

Ten complete `IMPORT SAVE / DELETE SAVE` cycles executed with the final
production binary. All 20 database commits were verified and every cycle ended
at the original 124-type state.

- RC 0: 8 operations.
- RC 5: 12 operations, each with a committed and verified database plus DOS
  202 recovery-directory cleanup warning.
- No RC 10, partial-write, recovery-file retention or data loss occurred.

Fifteen empty `ENVARC:DBK...` directories were present before cleanup:
three from the main sequence and twelve from the warning results. Each was
individually listed and confirmed empty. No directory held `recovery.prefs`,
`held.prefs`, `stage.prefs` or any other recovery data.

Available total memory changed from 263,086,496 to 263,059,056 bytes during the
twenty-operation run, a 27,440-byte decrease. Job, daemon and filesystem
activity prevent attributing this to an application leak, but no progressive
operation failure or incomplete database write occurred.

After reboot, all fifteen specifically enumerated empty directories were
deleted successfully. A final wildcard-limited listing found no transaction
directory.

An RC 5 cleanup warning remains the documented, truthful result when an
empty transaction directory is temporarily retained by AmigaDOS.

## Alias protection

Host tests passed all direct and icon destination alias cases, including:

- Distinct paths resolving to one DOS identity.
- Active aliases of persistent or physical archive targets.
- Indeterminate identity.
- Aliased existing and missing destination classifications.

The configured WinUAE installation exercised normal independent lazy ENV and
ENVARC, but no independently configured native physical alias topology was
established. Creating one would require assignment changes outside this phase.

Native alias acceptance is therefore **PARTIAL / NOT TESTED at topology level**.

## Official preferences editor

The official editor binary was already running as the system `DefIcons`
provider. `amiga_start` refused a second
`Workbench:Prefs/DefIcons` instance with the precise result that it was
already running as `DefIcons`. Starting it exclusively would require disrupting
the recognition provider.

Representative imported, replaced and deleted fixture databases remain
structurally and host-editor compatibility validated, and prior separate
official-editor evidence remains historical. Phase 2B did not independently
complete Open/Save As/reopen in the official GUI for this exact binary.

GUI acceptance is **NOT TESTED** for Phase 2B.

## Corrected Phase 2 evidence count

The earlier Phase 2 statement that "11 scenarios passed" but listed eight
numbered scenarios mixed the eight behavioural scenarios with transaction
preparation/final-state assertions.

Phase 2B does not aggregate that historical result into the new build:

- 349 host PASS markers: final Phase 2B build.
- 20 direct native disposable cases: final Phase 2B test-only harness and
  fault injection.
- 8/8 RESTORE native fault cases: historical separate evidence, not rerun in
  this Phase 2B sequence.
- Production installed WinUAE sequence: final 153,184-byte Phase 2B binary.
- Official-editor and independent native alias checks: not executed here.

## Acceptance matrix

| Requirement | Classification |
|---|---|
| Identified final 68000 production executable | PASS |
| Complete host regression | PASS |
| Active-shadow creation/write/close/verify/rollback | PASS |
| Recovery data retained and reported after failed rollback | PASS |
| Installed IMPORT/REPLACE/DELETE DRYRUN/APPLY/SAVE sequence | PASS |
| Reboot session/persistent behavior and original hash restoration | PASS |
| Immediate native recognition on tested WinUAE topology | PASS |
| Default icon, Default Tool and ToolType preservation | PASS |
| Ten repeated SAVE/DELETE cycles and cleanup | PASS |
| ENV/ENVARC alias protection in host simulations | PASS |
| Independent native alias topology | PARTIAL |
| Official preferences editor Open/Save As/reopen | NOT TESTED |
| Physical A600 acceptance | NOT TESTED |

## Remaining limitations

- RC 5 is expected for a verified commit when AmigaDOS temporarily retains an
  empty transaction directory. Reboot makes it removable.
- No supported DefIcons reload API was established; reboot persistence and
  immediate observation are reported separately.
- Independent native destination aliasing remains outside this configuration.
- The official editor cannot be opened concurrently with the running provider
  in this setup.
- No physical A600 test was performed in Phase 2B.

Final recommendation: **READY FOR PHYSICAL A600 ACCEPTANCE WITH KNOWN
LIMITATIONS**.

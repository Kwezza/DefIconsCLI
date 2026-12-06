# DefIconsCLI project status

Status date: 4 December 2026 (source and command-reference reconciled)

Project version: **1.0.0** (Amiga `Version` string: **1.0 (4.12.2026)**);
production branch: `main`

The final compatibility-correction pass adds the documented VBCC
`size_t __stack = 65536UL` application-stack declaration, verified
post-persistent CLONEICON lazy-ENV semantic handling, and destination-based
explicit active RESTORE routing. The clean 68000 executable is 214,280 bytes
with SHA-256
`A6B1A7341B46DCABF56FC4973B40CC49A4DF7FF50B4A48943EC1D582B905824F`.
VBCC assembly and vlink evidence confirms the declaration and startup
reference. Direct WinUAE 68000 Shell probes from 16 KB and 4 KB invoking
Shell stacks reported a 64 KB application stack, and direct 4 KB Shell
`CHECK ALL QUIET` completed. Native CLONEICON SAVE was also verified with a
temporary recognition type: both dedicated icon scopes matched the source
bytes exactly, RC 0 was reported, and the original databases and icons were
restored. See [the compatibility corrections report](V1_68000_COMPATIBILITY_CORRECTIONS_REPORT.md).
The 4 KB Execute execution method remains untested after earlier Execute
guest interruptions.

**Release status: PHASE 3 COMPLETE - READY FOR FINAL RELEASE PACKAGING.**
The earlier focused 1.0 pre-release correction pass is complete. Quoted and unquoted
`VERBOSE` forms now match, plain `make` selects the production target,
RESTORE no longer performs a duplicate held-original deletion, and icon
operation reports and REPLACE refusals identify the command and safety rule.
That earlier 68000 host build was 214,000 bytes with SHA-256
`A1B42E945267A0479043C0CE0887B19FA20348DB493F31BDFC6D8A0F8500E65E`.
Its `$VER` identity is `DefIconsCLI 1.0 (4.12.2026)`, shared with the newer
214,280-byte build above, which supersedes it. Full host regression and
targeted disposable A600 checks passed; WinUAE was not registered in this
session. See [the corrections report](PRE_RELEASE_V1_CORRECTIONS_REPORT.md).
The accepted Phase 3 0.9.0 development build remains 207,200 bytes, SHA-256
`B22DEF4F036B6AB3297323BF0CDD262713C3644A3E0E14E465BE9AB1F9384210`.
The later help-only worktree build is 212,332 bytes, SHA-256
`CC53EF73C3AB5F967816AD49766A56269B46C08E099788B9FB79995C2D285938`.
It adds a no-argument introduction, styled paged `HELP`, early argument
validation and the audited command reference without changing operational
command semantics. Its WinUAE checks cover redirected HELP, normal and tall Shell
paging, Space/Q/Ctrl+C and normal Shell input after exit. The new help build
does not replace the Phase 3 operational acceptance evidence for the earlier
binary.
CHECK ALL independently validates active and persistent databases, compares
semantic records while ignoring harmless terminal padding, diagnoses associated
icons and reports bounded DefIconsCLI recovery artifacts. Full host regression,
WinUAE APPLY/SAVE and reboot persistence, physical A600 CHECK/RESTORE
acceptance, and corrected physical filename-rule recognition passed. Orphaned
default icons, automatic repair and cleanup remain deliberately outside 1.0.
Physical Workbench visual inspection is not a release blocker and was not
repeated in Phase 3B.

Phase 3B is complete. CHECK ALL adds independent installed database-scope
inspection, semantic comparison, associated active/persistent icon validation,
and bounded `DBK`/`DIC` recovery reporting without filesystem-wide orphan
inventory. RESTORE exposes DRYRUN, APPLY and SAVE while retaining legacy
restore, and its active-only path now correctly uses a direct lazy-ENV shadow
write. WinUAE and physical A600 tests confirmed restoration, reboot
persistence and exact return to their original installed database hashes. See
[the Phase 3B completion report](../PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md).

Default-icon Phase 2 implementation is complete in the current worktree:
DELETEICON, SETTOOLTYPE and DELETETOOLTYPE are implemented, SETICON preserves
target application metadata by default, CHECK diagnoses duplicate and malformed
application ToolTypes, and INFO reports bounded application ToolTypes without
printing NewIcons payloads. Phase 2C completed native DELETEICON state and
rollback coverage, SAVE synchronization, the nine-format SETICON matrix,
ten successive exact-payload Colour edits, real-file recognition, lazy ENV
behavior, recognition reload/reboot, APPLY/SAVE/deletion reboot persistence,
final host regressions and a clean stock 68000 build. The Phase 2C WinUAE run
also fixed stable KEY/VALUE ownership, true SAVE no-op verification, active
SETICON shadow routing and legacy NewIcons marker classification.

Phase 2C was ready for physical A600 acceptance. Amigent screenshot
serialization failed, but the documented Windows-side capture script completed
normal/selected Workbench visual checks for Classic, NewIcons and Colour icons.
Workbench Information-dialog evidence also verified the generated Default Tool,
stack, standalone flag and enabled/disabled ToolType state. The installed
databases and `def_mod.info` were restored byte-for-byte and verified after a
final reboot. No physical A600 was contacted. See the
[Phase 2C acceptance report](../DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md).

Phase 2D then completed the physical A600 pass. It discovered a DOS 203 race
when a newly created persistent icon became visible through lazy `ENV:` before
the active SAVE stage. The correction is host tested and was revalidated on
WinUAE and the physical A600. The final default-icon build is 182,360 bytes
with SHA-256
`0B78406A636DA7E214D31E500A012BC21FA5F88C6F4701A9EC29838890E89A05`.
Physical Classic/NewIcons/Colour, ToolType, APPLY/SAVE/no-op, deletion,
lazy-ENV, reboot and restoration acceptance passed. The disposable rule's
failure was later explained: its opaque binary sample was placed below the
`ascii` predicate. Valid rules below `project` and a content rule both
activated immediately and survived reboot on WinUAE. See the
[Phase 2D A600 acceptance report](../DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md)
and the
[runtime recognition activation investigation](../A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md).
The corrected rule was not rerun on the physical A600, and physical visual
inspection remains not tested. A separate requester correction subsequently
produced a 182,532-byte 68000 executable with SHA-256
`27D1F4C336D0159C1B6DC036D7112D20A14EEB92765DE80CC1BFE50547FDECE5`.
Unavailable-volume CHECK handling passed WinUAE and the physical A600. See
[the requester investigation report](../CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md).

This is the current-state summary. Historical reports below describe
previously identified 0.8.0/1.0 source states and remain scoped to their exact
builds; they do not validate the new hierarchy implementation.
Source code is authoritative for implementation; cited reports describe only the
specific builds and environments tested. The accepted production executable
was built from a recorded commit plus a working-tree patch. The Phase 2C clean
build was 0.9.0, 182,272 bytes, SHA-256
`77CE9D9FAF1F5D7DEA2ADEAD268B3C12D10429A189F476F1C412B8038C89CFAD`. Phase 2D
corrected the physical lazy-ENV race and produced the 182,360-byte binary
identified above. The original
status and its historical details are preserved in
[the dated archive](archive/PROJECT_STATUS_20261125.md).

## 1. Overview

DefIconsCLI is a standalone AmigaShell utility, independent of iTidy2 at
build and runtime. It inspects DefIcons recognition databases and default
icons, exchanges recognition definitions, creates offline database variants,
manages icons, identifies files through the native provider, backs up or
restores binary databases, imports complete INI databases, and backs up or
restores complete default-icon files.

The production exchange format is **DefIcons INI version 1**, not JSON.
The historical `JSON` branch and JSON reference sources/tests remain; JSON
is not linked into the current production executable. IMPORT supports either
one `Scope=Type` definition or a complete `Scope=Database` reconstruction;
the latter requires REPLACE and forbids positioning. Recursive or leaf DELETE,
MOVE and RENAME share create-only offline OUTPUT, DRYRUN and verified
transactional APPLY/SAVE. RESTORE is the separate database backup installation
command. BACKUPICON and RESTOREICON preserve complete icon files as opaque
bytes. Complete database round trips preserve all 124 definitions and all
supported recognition rules, but canonical reconstruction may omit a
redundant final hierarchy ascent and extend zero alignment padding. Native
identification passed all 14 fixtures before and after reconstruction. A
successful write is still distinct from a separately demonstrated runtime
reload.

Phase 3A host and targeted WinUAE acceptance completed without contacting the
physical A600. BACKUPICON and RESTOREICON preserve Classic, NewIcons and Colour
files byte-for-byte; lazy ENV active writes use in-place or physical-shadow
transactions as required. The original database and `def_mod.info` hashes were
restored after testing. A full Phase 3A acceptance report is recorded at
[PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md](../PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md).

Phase 1 hierarchical database management was implemented in version 0.9.0.
The complete host suite passes, and the stock 68000 WinUAE build completed
disposable recursive DELETE, reparent MOVE and RENAME acceptance. The generated
databases passed native CHECK hierarchy validation, and INFO confirmed moved
parents and renamed types. Disposable isolated APPLY/SAVE transaction acceptance, no-op SAVE
synchronization, rollback fault injection and active/persistent alias handling
passed. MOVE ROOT was investigated and rejected because the official editor
does not preserve a pre-existing root alongside an additional promoted root.
Later Phase 2B, physical Phase 4 and Phase 3B acceptance established direct
installed persistence and representative runtime recognition on WinUAE and
the A600 for the supported operations. Historical Phase 1 reporting should not
be read as a limit on those later passes.

Phase 2 direct recognition-database acceptance completed on disposable WinUAE
with controlled installed testing. The full host suite passed, native direct
transactions passed, APPLY/ SAVE/REPLACE/DELETE persisted correctly, and
running identification observed edits immediately on the tested AmigaOS 3.2
installation. Final active and persistent databases were restored to the
original 124-type, 2,752-byte SHA-256 exactly. Phase 2 found and fixed a DOS 203
lazy-ENV rename collision by using a verified active shadow write. Persistent
commits may retain an empty ENVARC transaction directory until reboot and now
return RC 5 with its path. See
[the Phase 2 acceptance report](DIRECT_DATABASE_EDIT_PHASE2_ACCEPTANCE_REPORT.md).

The BACKUP/RESTORE investigation classifies its tested milestone as
**ready with known limitations**. This is not a blanket validation of every
current command or build. The 26 November native INI milestone verifies
current 0.8.0 export, single-definition import, positioned insertion,
leaf replacement/deletion, operand-length policy and disposable official-editor
round trips. The 1 December Phase 3C run subsequently verified native
parent replacement,
representative malformed-input rejection, offline backup/restore and editor
round trips on databases produced by the accepted A600 executable. Broader
malformed-input permutations, live installation and activation, the historical
WinUAE exception, and several fault paths remain separate evidence gaps.
Icon mutation now records per-scope transaction outcomes, primary/cleanup/
rollback DOS errors, recovery paths and semantic destination verification.
The AmigaOS 3.2 RAM external-hardlink 203 regression passed disposable
WinUAE APPLY and SAVE tests and the 1 December physical A600 workload and
representative icon-management acceptance tests: active updates use a
verified shadow write,
while SAVE avoids a redundant active replace when the full intended icon
semantics are already visible after the persistent commit. A protected
held-original cleanup still reports DOS 222, now as committed with cleanup
error rather than as an ordinary failed replacement. The 27 November
completion rerun passed S01-S13 in the current external-link implementation,
verified warning-only CLI return code 5 and combined partial-failure code 10,
and passed representative classic/NewIcons/Colour icon preservation checks.
The remaining direct-write failure cases are covered by a 68000 native
WinUAE fault-injection probe.
Post-write/corrupt-write/verification failures, restoration success and
failure, cleanup after recovery, originally absent destinations, retry
collisions/exhaustion and an injected unwritable creation failure passed on
disposable RAM roots. The full traditional independent-directory S01-S20
matrix, remaining external/protected CLEAR combinations, isolated R03/R06
states and Workbench launch and reboot acceptance remain open.

On 1 December 2026, release acceptance Phase 1 passed on the physical A600.
The original backup was verified, 58 live files were backed up, and the
restored baseline was verified before and after an approved reboot.
Both databases matched the original backups, with 124 recognition types
and 27 direct icons. All 26 targeted children returned to inheritance.
See the [A600 rollback report](A600_ROLLBACK_REPORT.md).

Release acceptance Phase 2 also passed on the A600 on 1 December 2026.
All 29 SAVEs returned 0, including Archive CLEAR and both ADF replacements.
The replay verified all 26 new dedicated icons in both scopes and preserved
the disabled ADF Tool Type. No DOS 203 occurred. The final inventory held
124 recognition types and 53 direct icons, with zero CHECK errors, five
expected warnings and one existing unverified tool path. Both recognition
databases retained their original SHA-256. See the
[A600 replay report](A600_REPLAY_REPORT.md).

Release acceptance **Phase 3B (remaining icon management) passed** on the
same physical A600 and exact production executable: 45 CLI invocations,
including 15 successful previews, 16 successful mutations and 14 expected
RC 10 refusals with unchanged destinations. CLONEICON APPLY/SAVE produced
byte-identical copies; SETICON preserved the target Default Tool by default
and used the supplied icon's Default Tool with USESOURCE (both use supplied
Tool Types). Classic, NewIcons and Colour Icon fixtures passed independent
metadata and artwork checks. SETTOOL APPLY and CLEAR APPLY left the archive
unchanged; SAVE synchronized deliberately divergent active and persistent
states. Repeated SAVE/CLEAR and overwrite/invalid-argument rejection passed.
No unexpected DOS 203, partial SAVE, cleanup warning or metadata loss
occurred. All temporary test icons were removed and the Phase 2 inventory
and database hashes were restored/verified. The historical 45-call report is
not retained in the current tree; see the surviving
[physical Phase 2D icon acceptance report](../DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md)
for the retained A600 topology, mutation and restoration evidence.

Release acceptance **Phase 3C (offline database commands) passed** on the
same executable: 84 A600 command cases (43 RC 0, 10 expected CHECK RC 5,
31 expected refusals RC 10) and four official-editor checks on separate
WinUAE. BACKUP default/explicit, full/single INI export, all five insertion
modes, leaf and parent REPLACE, leaf-only DELETE, offline CHECK and explicit
RESTORE to new and distinct existing destinations passed. Independent binary
and INI readers checked sequences, parents, descendants and raw operands.
Deleting the imported test leaf recovered the exact original database;
RESTORE recovered byte-identical backup contents. Four A600-generated
databases opened and saved byte-identically in official Default Icons editor
47.21. The installed databases, icon hashes and recovery files were unchanged.
The historical 84-call Phase 3C report is not retained in the current tree; see
the surviving
[A600 Phase 4 direct-database acceptance report](DIRECT_DATABASE_EDIT_A600_PHASE4_ACCEPTANCE_REPORT.md)
and [Phase 3B completion report](../PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md).

### Release acceptance progress

All three A600 execution phases used production 0.8.0, 146,104 bytes,
SHA-256 `10E2CB5452B52C994EA46C2311BBFF604CACABD127775A9006DE3B169CB20B10`;
the Phase 2 forced 68000 rebuild and 336 host PASS markers apply to
this same binary. In total, Phases 2 and 3B completed 45 successful live icon
mutations with no unexpected failures or DOS 203 on the examined topology.

| Phase | Scope | Result / remaining work |
|---|---|---|
| 1 | A600 recovery backup and original baseline | PASS; approved reboot verified 124 types / 27 direct icons |
| 2 | A600 real-world SETTOOL workload | PASS; 29/29 SAVEs; 124 types / 53 direct icons |
| 3A | Post-replay persistence, native TEST and restoration | PASS in later Phase 3A/3B evidence; physical Workbench visual launch checks remain separately deferred |
| 3B | Remaining icon management commands and safety | PASS; 45/45 invocations; restored Phase 2 configuration |
| 3C | Offline database command coverage | PASS; 84/84 A600 command cases and 4/4 official-editor checks |
| 4 | Physical A600 live direct-database recognition, persistence and recovery acceptance | PASS; Phase 2B WinUAE plus physical A600 Phase 4 completed with exact restoration |
| 5 | Final 1.0.0 stock 68000 build, release-source identity, documentation and targeted correction verification | Complete; release packaging remains a packaging task |

Phase 2B direct-database regression passed on WinUAE with an identified
0.8.0, 153,184 bytes, SHA-256
`15D63ECC1DCE5E78C7FCC71606D3CAF806FA536A09C4EFAC06BD659C34755140`.
The complete host suite passed 349 markers; twenty disposable native
transaction/fault cases passed; the installed DRYRUN/APPLY/SAVE and reboot
sequence restored the exact original 124-type databases; and ten complete
IMPORT SAVE/DELETE SAVE cycles produced only expected RC 0/cleanup-warning RC 5
outcomes. Phase 2B found and fixed a close-failure propagation defect in
active-shadow copying. Persistent icons and original database hashes were
unchanged. Later Phase 3C closed representative parent replacement and
official-editor gaps. Independent native alias topology remains a portability
question. See
[the Phase 2B regression report](DIRECT_DATABASE_EDIT_PHASE2B_REGRESSION_REPORT.md).

**Current acceptance assessment:** the historical 0.8.0 icon, offline-database
and direct-recognition A600 phases passed on their identified executable.
The newer 0.9.0 build passes host, WinUAE and representative physical A600
default-icon acceptance after the Phase 2D lazy-ENV correction. WinUAE
Workbench visual and Information-dialog verification is complete. The Phase 2D
disposable-rule failure is resolved as an `ISASCII` parent mismatch; valid
filename and content rules activate immediately and survive reboot on WinUAE;
the corrected filename rule was subsequently repeated on the physical A600.
Unavailable-volume and invalid-path operations now complete without modal DOS
requesters using process-local suppression. Physical full CHECK, native
restoration-state checks and unavailable input-path checks passed. The
corrected filename rule was later accepted on the physical A600. Physical
visual inspection remains not repeated and must not be inferred from WinUAE.

### Current production command acceptance summary

| Command | Acceptance summary, scoped to the evidence cited above |
|---|---|
| LIST | PASS; tree, flat, verbose, persistent icons, inherited and explicit offline database |
| INFO | PASS; affected types and active/persistent scope divergence |
| CHECK / CHECK ALL | PASS; type/scoped and independent active/persistent checks passed; unavailable volumes were reported without modal requesters |
| EXPORT INI | PASS; full and individual records, explicit database, raw operands |
| IMPORT INI | Type and full-database REPLACE PASS in offline forms; direct DRYRUN/APPLY/SAVE and immediate native recognition PASS on WinUAE and the physical A600 |
| DELETE | Leaf and recursive modes implemented; representative direct DRYRUN/APPLY/SAVE and reboot persistence PASS on WinUAE and the physical A600 |
| MOVE / RENAME | Offline, direct and hierarchy-preserving paths implemented and host verified; representative WinUAE direct acceptance passed |
| CLONEICON | PASS; implicit/explicit DRYRUN, APPLY, SAVE, existing target refusal |
| SETICON | PASS; DRYRUN, APPLY, SAVE, REPLACE, USESOURCE, representative Classic/NewIcons/Colour Icon formats |
| SETTOOL | PASS; DRYRUN, APPLY, SAVE, CLEAR, REPLACE and repeated operations |
| BACKUP | PASS; default/explicit source, exact bytes, representative ordinary-path refusals |
| RESTORE | PASS; DRYRUN, active APPLY, persistent/active SAVE, legacy syntax and explicit offline destinations are accepted with verified restoration and reboot persistence |
| DELETEICON | PASS; DRYRUN, active-only APPLY, persistent APPLY refusal, SAVE and no-op |
| BACKUPICON / RESTOREICON | PASS; active/persistent/effective backup scopes and byte-preserving DRYRUN/APPLY/SAVE restoration for representative icon formats |
| SETTOOLTYPE / DELETETOOLTYPE | PASS; values, flags, enable/disable, delete/no-op, quoted values, exact-key matching and protected graphical entries |
| TEST | PASS for the 14 standard fixtures on the physical A600; the failed disposable rule was invalid for its binary sample, while corrected filename/content rules passed immediate and rebooted native recognition on WinUAE |

Representative passes do not imply exhaustive option, fault or handler
coverage. See section 10 for historical and current evidence and section 12
for remaining release gates.

The current A600 baseline is 124 recognition types, 53 direct icons and
71 inherited types. Final Phase 3B CHECK ALL reports the two existing malformed
application ToolTypes (`officedocs`, `pdf`), five unset-Default-Tool warnings,
the unverified `System:Prefs/Pointer` path, and 15 retained historical
transaction directories as informational recovery evidence. The directories
are not modified or classified as safe to delete. Both 2,752-byte installed
databases retain SHA-256
`f9167de6ee7e54d4677a456feb7e22da1e6ac29474a6d17828d6d2edb1442569`.

The protected-destination implementation is **complete**, the full host
regression and focused output-protection suites are **verified**, and the
current production executable is **68000-built and source-aligned with the
audited command reference**. Native custom-handler/link runtime verification of
the BACKUP/IMPORT/DELETE policy remains a portability gap. RESTORE remains
deliberately outside this refusal policy because it is the installation
command.

## 2. Platforms and compatibility

- The default VBCC target is Motorola **68000**. This is a CPU instruction
  target, not a claim that every OS running on a 68000 is supported.
- The supported policy requires installed `workbench.library` **V47 or
  later**. V47 has native coverage; a later major passes the floor but is
  not thereby verified.
- The startup guard opens `workbench.library` with minimum version zero,
  reads and closes the library node, and diagnoses Exec and DOS versions
  separately. It does not infer the installed Workbench from Kickstart or
  Exec. Missing/older Workbench is rejected with return 10 before application
  operations.
- `UNSAFE` overrides only that invocation's Workbench floor, with a warning
  that the Amiga may crash or reset. It does not override other version,
  argument, path, verification, or transaction guards. It is accepted for
  all listed command families **except TEST**.
- SETICON and SETTOOL separately require `icon.library` V44 or later.
  TEST requires `icon.library` V47 and a compatible global identification
  hook; DefIcons 47.8 is the documented minimum provider supporting the
  identification tags. A hook alone does not establish support.
- Workbench V40-V46, including AmigaOS 3.1 installations below the floor,
  are not supported. Historical pre-guard 3.1 read-only successes do not
  establish compatibility: empty database and valid JSON import tests reset
  the guest, and authorized later `UNSAFE` LIST and JSON IMPORT experiments
  also produced `80000004`. A normal V40.5 guard check returned 10 before
  database access. The guard does not fix those underlying faults.
- On 4 December 2026, the recorded 0.9.0 binary was smoke-tested on a mixed
  Workbench 2.04 / Kickstart 3.1 (40.63) 68000 guest. LIST, CHECK, TEST and
  IMPORT INI all **passed graceful refusal** with RC 10 at the V47 guard: each
  returned control to the Shell, attempted no database operation and caused
  no crash or reset. This verifies the guard on that baseline, not older-OS
  support. See the [smoke report](../test-output/DefIconsCLI-AF-6804-20261204-124735/REPORT.md).
- Those 3.1 defects block an older-OS compatibility claim; no separate
  decision that they block the current V47-supported release is established.
  Traditional eager-copy ENV arrangements are a storage layout, not an
  endorsement of older operating systems.

See [API compatibility](AMIGAOS_API_COMPATIBILITY.md), the
[historical OS 3.1 record](archive/PROJECT_STATUS_20261125.md), and
[command compatibility](AMIGAOS_COMMAND_COMPATIBILITY.md). Older reports
may describe superseded implementations.

## 3. Implemented commands

The 19 public primary command families below use AmigaDOS keyword arguments.
`CHECK ALL` is the additional documented form of `CHECK`. Quote paths containing
spaces.
Command and type lookup is ASCII case-insensitive; a case-insensitive type
collision is rejected as ambiguous. `UNSAFE` may be added to each family
below except TEST. It is not a persistent setting.

| Command | Behavior and restrictions |
|---|---|
| `LIST [FLAT\|VERBOSE\|ICONS\|INHERITED] [DATABASE=<path>]` | Tree by default; FLAT is names only; VERBOSE adds hierarchy; ICONS and INHERITED use persistent icon inventory. At most one mode. |
| `INFO TYPE=<name> [DATABASE=<path>]` | One type's hierarchy and independent active/persistent icon resolution and association comparison. |
| `CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]` | Read-only structural, editor-compatibility, icon, inheritance and Default Tool diagnostics for one selected database. |
| `CHECK ALL [VERBOSE\|QUIET]` | Independently validates active and persistent databases, semantic relationship, associated icons and bounded recovery artifacts; it does not repair configuration. |
| `EXPORT INI [TYPE=<name>] [DATABASE=<path>]` | Deterministic INI on stdout: full ordered database by default, or one portable type. |
| `IMPORT INI FILE=<ini-file> [DATABASE=<path>] [REPLACE\|FIRST\|LAST\|BEFORE=<type>\|AFTER=<type>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Import one `Scope=Type`, or reconstruct an entire `Scope=Database` with explicit REPLACE. |
| `DELETE TYPE=<name> [RECURSIVE] [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Remove one leaf, or its complete subtree with RECURSIVE; no icon deletion. |
| `MOVE TYPE=<name> [PARENT=<parent>] [FIRST\|LAST\|BEFORE=<type>\|AFTER=<type>] [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Reposition or reparent one complete subtree. |
| `RENAME TYPE=<name> NEWNAME=<new-name> [DATABASE=<path>] [OUTPUT=<prefs-file>\|DRYRUN\|APPLY\|SAVE]` | Rename a type without moving its subtree or changing associated icon filenames. |
| `CLONEICON TYPE=<name> [DRYRUN\|APPLY\|SAVE]` | Create a dedicated byte-identical copy of an inherited or fallback icon; never overwrite. |
| `SETICON TYPE=<name> ICON=<path> [DRYRUN\|APPLY\|SAVE] [REPLACE] [USESOURCE]` | Install a supplied DiskObject; default preserves each target scope's effective Default Tool, USESOURCE uses the source's tool and ToolTypes. |
| `SETTOOL TYPE=<name> {TOOL=<path>\|CLEAR} [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Set or explicitly clear Default Tool on a dedicated icon; TOOL and CLEAR are mutually exclusive. Missing tool executable is a warning. USESOURCE is invalid. |
| `BACKUP FILE=<backup-file> [DATABASE=<path>]` | Validate and copy a selected database to a new, verified recovery file outside protected ENV/ENVARC roots and the installed SYS archive preference. |
| `RESTORE FILE=<backup-file> [DATABASE=<path>] [DRYRUN\|APPLY\|SAVE]` | Validate a backup and preview, restore active, restore persistent plus active, or target one explicit destination. Omitted mode retains legacy installed restore and writes immediately. |
| `TEST <filename> [EXPECT <type>]` | Query the active native identification hook and icon metadata; DATABASE and UNSAFE are rejected. |
| `DELETEICON TYPE=<name> [DRYRUN\|APPLY\|SAVE]` | Remove dedicated default icons without changing recognition rules. |
| `BACKUPICON TYPE=<name> FILE=<backup> [SCOPE=ACTIVE\|PERSISTENT\|EFFECTIVE] [REPLACE]` | Copy a resolved complete icon file with source attribution. |
| `RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Restore a complete validated icon file byte-for-byte. |
| `SETTOOLTYPE TYPE=<name> KEY=<key> {VALUE=<value>\|FLAG\|ENABLE\|DISABLE} [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Add, replace, flag, enable or disable one application ToolType. |
| `DELETETOOLTYPE TYPE=<name> KEY=<key> [DRYRUN\|APPLY\|SAVE] [REPLACE]` | Remove one application ToolType; a missing key is a successful no-op. |

`OUTPUT`, `DRYRUN`, `APPLY` and `SAVE` are mutually exclusive. Omitting all four
on IMPORT, DELETE, MOVE or RENAME defaults to DRYRUN. `DATABASE` is accepted
for offline OUTPUT and DRYRUN, but direct APPLY/SAVE always use
`ENV:DefIcons.prefs` as the active source/destination.
`REPLACE` on icon mutation authorizes replacing an existing target;
it has a different meaning for IMPORT. Icon mutation commands reject
`DATABASE`. IMPORT positioning switches are mutually exclusive and cannot be
combined with REPLACE; repeated IMPORT/DELETE/BACKUP/RESTORE keywords are
rejected. BEFORE/AFTER name an unambiguous immediate child of the imported
type's parent. AFTER keeps that sibling's descendants together.

Examples:

```text
DefIconsCLI EXPORT INI TYPE=mp3 DATABASE=RAM:source.prefs >RAM:mp3.ini
DefIconsCLI IMPORT INI FILE=RAM:flac.ini BEFORE=wav OUTPUT=RAM:merged.prefs
DefIconsCLI IMPORT INI FILE=RAM:flac.ini REPLACE OUTPUT=RAM:replaced.prefs
DefIconsCLI DELETE TYPE=flac DATABASE=RAM:merged.prefs OUTPUT=RAM:deleted.prefs
DefIconsCLI BACKUP FILE=RAM:backup.prefs DATABASE=RAM:source.prefs
DefIconsCLI RESTORE FILE=RAM:backup.prefs DATABASE=RAM:destination.prefs
DefIconsCLI TEST Work:example.lha EXPECT lharc
```

### Return codes and output

- **0:** successful operation or plan. A missing icon may be a valid
  read-only resolution result; a missing SETTOOL executable is a warning.
- **5:** CHECK warnings or unverified conditions; a committed and verified
  icon update with a non-critical cleanup error; a valid empty database in
  applicable read-only commands; or TEST expectation mismatch / successful
  identification without the associated/default icon.
- **10:** invalid arguments, unsupported Workbench without UNSAFE, data,
  path, I/O, output, resolution, mutation, verification or rollback error;
  CHECK errors and partial icon SAVE also return 10.
- **20:** allocation failure, and TEST's unsupported V47 identification
  provider/API condition. Failure to open icon.library itself returns 10.

TEST returns 0 only for successful identification with applicable expectation
and icon conditions satisfied; it does not treat an empty identification
buffer as a successful `project` result. BACKUP/RESTORE map their ordinary
transaction errors to 10 and their explicit out-of-memory status to 20;
not every internal parser failure necessarily receives the latter mapping.
Normal command output uses the DOS output handle and diagnostics use the
separate DOS V47 error handle when available, with a C `stderr` fallback on
older DOS. EXPORT INI keeps its generated data free of banners. On the tested
AmigaOS 3.2 Shell, ordinary `>` redirects both command output and diagnostics;
use `>data *>errors` when a machine-readable export must keep pre-export errors
separate. BACKUP/RESTORE status is also diagnostic output.

## 4. Recognition database architecture

The bounded parser accepts one Amiga loadable hunk with a single HUNK_DATA
or HUNK_CODE segment and HUNK_END. It validates framing, hierarchy
transitions, type names, supported action and operand boundaries,
termination and padding. It rejects unsupported actions, exact duplicate
names and malformed framing. General limits are 128 KiB per database,
512 types, 128 generations and 255 bytes per name. BACKUP/RESTORE use a
separate **64 KiB** input limit.

The ordered type array records parent indexes, generations and child state.
The owned `DeficonsDatabase` retains the validated bytes, raw recognition
records and transition ranges. The serializer reconstructs hunk framing
and lengths from those records, preserving operands. Merge reconstructs
hierarchy transitions, serializes and reparses the result, and checks
preserved records, ordering and parent relationships.

Rules are **parsed, structurally validated, retained, imported, exported and
editable**, not merely skipped. INI represents END, MATCH, SEARCH,
SEARCHSKIPSPACES, FILESIZE, NAMEPATTERN, PROTECTION, OR, ISASCII and
MACROCLASS, preserving signed lengths and binary operand bytes. Some
evaluator semantics, including negative lengths and FILESIZE, remain
unresolved; retaining bytes is not proof of interpretation. DefIconsCLI
does not independently execute the parsed rules to classify arbitrary files.
TEST delegates identification to the running native provider.

`EXPORT INI` emits ordered `Scope=Database` or selected `Scope=Type` data.
IMPORT accepts one `Scope=Type` definition or a complete `Scope=Database`.
Complete-database input requires explicit REPLACE and no positioning switch;
it is reconstructed, validated and serialized as a complete database rather
than merged record by record. A root has an empty `Parent` value. Strict syntax,
action order and limits are specified in the
[INI specification](DEFICONS_INI_SPECIFICATION.md).

Insertion rejects a duplicate type and defaults to the parent's last child.
Type REPLACE requires a uniquely existing type and matching parent; it changes
only the recognition action stream, preserving stored spelling, position,
hierarchy and descendants. It is not an upsert, move or rename. DELETE
rejects parent removal unless RECURSIVE is explicit, missing/ambiguous names,
and removal of the final database entry.
Deleting and reimporting without restoring position can change rule
precedence.

Offline writers impose the OS 3.2 editor compatibility policy: variable
operands with an escaped display length **greater than 80** are rejected.
Printable bytes count one, quote/backslash two, and control/non-ASCII bytes
four. Ordinary insertion checks source and imported record; replacement and
deletion can repair a targeted incompatible record but the resulting database
must pass. This is a conservative editor-safety policy, not a binary format
limit; parsing and export do not impose it, and CHECK reports it as a warning.
See the [editor investigation](DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md).

The eight historical database fixtures demonstrate that only the OS 3.2
fixture is accepted by the current parser; other variants can contain
duplicate names or additional opcodes. Do not promise universal DefIcons,
AROS, Scalos or older-format support. See
[format compatibility](DEFICONS_FORMAT_COMPATIBILITY.md).

## 5. Icon and native identification architecture

Icon resolution uses the parsed hierarchy and independently searches each
scope for a direct icon, then the nearest usable ancestor. If neither exists,
the CLI tries `def_project.info`, then `def_tool.info`, in that scope. This
generic fallback is a CLI policy, not a universal Workbench guarantee.
Results are `OWN`, `INHERITED`, `FALLBACK`, `MISSING`, or `ERROR`;
inaccessible or corrupt icons are not silently treated as missing.

`LIST ICONS` and `LIST INHERITED` inventory persistent icons and do not
probe every active icon. `INFO` explicitly inspects both scopes. Association
comparison uses resolution status, source type, Workbench icon type and
Default Tool; it does not compare icon bytes, ToolTypes, stack or images.
Fallback, missing and error results are not comparable.

The resolver reads DiskObjects with icon.library and frees them; metadata
and image handling are not pixel editing. CLONEICON copies complete `.info`
bytes, including extended data, but not filesystem timestamps, comments or
protection bits. SETICON/SETTOOL serialize through icon.library: semantic
preservation, not container byte identity, is the intended contract.
Production staged and final checks compare supported semantic fields: type,
stack, gadget state/position/size, Default Tool, ToolTypes and classic image
data. Fields not exposed by the loaded representation are not claimed as
verified, and byte equality is not required after icon.library serialization.

The retained 29-icon collection has 17 classic planar, 10 GlowIcon/
ColorIcon and 2 NewIcons fixtures. A historical real-hardware sweep loaded
all 29 and checked clone byte equality and mutation metadata. Later
representative WinUAE tests of one of each format additionally compared
extended NewIcons and GlowIcon artwork. These are representative results,
not exhaustive compatibility across icon.library implementations. The
historical sweep initially left format classification UNKNOWN; later
signature analysis classified the same collection.

TEST calls the active global identify hook using V47 `GetIconTagList` tags,
then separately requests file-associated and named default DiskObjects.
It reports a real versus generated/default icon, bounded metadata and
optional hierarchy context. It reads hierarchy only from
`ENV:DefIcons.prefs`; if unavailable or invalid, identification can continue
without hierarchy. Candidate ENV/ENVARC paths are filesystem-derived, not
proof of the actual runtime template or Workbench cache. TEST neither
evaluates database rules itself nor installs, reloads or activates them.
See [native identification](NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md).

## 6. ENV and ENVARC policy

Except TEST, direct database edits and RESTORE destination selection, the normal database source
order is `ENV:DefIcons.prefs`, `ENVARC:deficons.prefs`, then
`SYS:Prefs/Env-Archive/deficons.prefs`. An explicit DATABASE reads that path
only; no installed fallback is substituted after failure. BACKUP uses the
same order but stops on non-missing source errors. IMPORT/DELETE use DATABASE
only as an offline or DRYRUN input. Direct modes require the active database,
and TEST always uses it.

Persistent icon inventory uses `ENVARC:Sys`; active inspection uses
`ENV:Sys`. If a requested icon root is unavailable, the resolver may use
`SYS:Prefs/Env-Archive/Sys` and labels it persistent fallback. Logical
assignments and physical paths must not be conflated: `NameFromLock` reports
the resolved location where available, and an active logical path can be
backed by persistent storage.

Some configurations lazily retrieve archive files through an ENV handler;
others eagerly copy or use independent stores. A historical scratch-path
test observed independent active/persistent files on one real-hardware boot;
it does not establish every handler or link behavior. Archive-first listing
avoids unnecessary active probing. INFO, DRYRUN and other reads can still
cause OS-managed materialization in RAM: this is a lookup side effect, not
an intentional application write.

Do not introduce automatic bulk copying of ENVARC icons into ENV to enumerate,
inspect, resolve or mutate icons. Keep persistent inventory archive-first and
restrict active inspection to operations that need it. Individual OS-managed
lazy materialization is distinct from deliberate bulk copying.

In the examined startup configuration only, `RAM:Disk.info` is a soft link
to `ENVARC:Sys/def_RAM.info`, separate from the RAM handler's external
hardlink for on-demand ENV retrieval. Thus `def_RAM.info` also relates to
the RAM Disk icon; changing the archived file must not be assumed to refresh
an icon already displayed by Workbench.

Icon APPLY writes a verified active shadow only. On an external hardlink,
the operation uses icon.library at the active path after retaining a
verified backup; the archive remains unchanged. SAVE verifies persistent
first, then compares complete supported icon semantics at the active path.
It skips the active writer only when the complete desired state is visible;
otherwise it installs and verifies an active shadow. It does not use
Default Tool equality alone. Both targets pass alias preflight. An incomplete
second SAVE stage remains partial and returns an error; it does not
automatically undo the successful persistent stage. Workbench may cache icons
or rules, and no refresh or automatic activation is guaranteed.

Current Phase 2 injected native evidence uses a dedicated test-only
`DEFICONS_ICON_NATIVE_FAULT_TEST` build. It exercises the production staging,
active `PutIconTagList` replacement and recovery decisions rather than
mocking the transaction's final state. Verified cases include partial/corrupt
active content followed by restoration, final-verification failure, failed
restoration with a retained recovery path, cleanup failure after successful
restoration, absent-target creation failure and deletion of a corrupt partial
new target. The normal production 68000 executable does not contain this
fault control. The final injected run also passed temporary-directory cases
T01-T05 and an injected S18 terminal DOS 223 creation failure.
See [ENV/ENVARC design](DefIconsCli_ENV_ENVARC_Design_Notes.md).

## 7. Safety and transaction contracts

### Database editing

IMPORT, recognition REPLACE and DELETE support create-only OUTPUT or direct
modes. OUTPUT forms reject aliases of input, protected ENV/ENVARC locations and known
installed preference paths. Validated output is staged in a private
destination-side directory, verified, renamed and read back. Omitted OUTPUT
means DRYRUN. APPLY and SAVE instead use the RESTORE transaction primitives:
stage and verify the generated bytes, preserve originals, commit, verify and
roll back on failure. SAVE is persistent-first and synchronises ENV; it
reports if the active and persistent databases differed before the operation.
Alias-equivalent ENV/ENVARC destinations are updated once. Required recovery
copies are retained if rollback cannot restore a destination. These operations
never mutate default icons. Same-volume rename is used as the
create-only guard; filesystem-wide atomicity against concurrent external
writers is not guaranteed. APPLY and the active half of SAVE use a verified
direct shadow write because a lazy ENV handler can recreate a destination
during Rename and return DOS 203. ENVARC retains staged Rename.

File verification is distinct from running-engine activation. DefIconsCLI
does not currently use an established DefIcons reload API. On the tested
WinUAE installation native identification observed changed rules immediately;
this empirical result is not an API guarantee for every DefIcons
installation. The command therefore reports activation as not established
and warns that DefIcons or the Amiga may require restart.

BACKUP uses the same narrowly scoped validator. Direct ENV/ENVARC outputs and
their exact protected-parent identities are refused for every filename;
the SYS archive comparison is filename-specific to `deficons.prefs`. Direct
logical protected paths are refused without first requiring a lock on the
possibly absent final file. A genuinely missing protected root permits an
otherwise legitimate ordinary output, but an unexpected inspection or
identity error fails closed before staging. This policy does not apply to
RESTORE.

### Icon writes

DRYRUN plans without invoking the writer; APPLY/SAVE require explicit mode.
CLONEICON refuses existing direct targets in either scope and copies from
the nearest usable ancestor or generic fallback via staged, verified bytes.
SETICON/SETTOOL require REPLACE for an existing target. Before replacement
they retain a verified sibling backup as `original.info`, stage the new
DiskObject and compare its supported semantic fields before commit. Persistent
destinations retain the same-volume rename strategy; active destinations use
a verified icon.library shadow path so an external-link fallback cannot
reappear into a vacated rename name. Installation or verification failure
attempts verified restoration and reports primary, cleanup and rollback
errors independently. Successful replacement backups are retained and
reported for manual recovery. A commit with a cleanup-only failure is a
warning, while unverified or rollback-failed destinations remain errors.
A partial SAVE is a per-scope icon result, not the database
RESTORE rollback contract. Routine development tests must not write
installed icons through Amigent.
Separately authorized, scoped A600 release acceptance in Phases 2 and 3B
was an exception with verified backups and independent readback.

For all three commands, the DOS backend now exposes an opaque destination
classification rather than relying only on canonical path text. It compares
existing file locks with `SameLock`; it also compares parent locks and the
case-insensitive proposed filename, so absent targets are protected without
requiring a lock on a nonexistent file. Resolved path strings remain an
additional source/path guard. APPLY also checks the active target against the
fixed `SYS:Prefs/Env-Archive/Sys/def_<type>.info` fallback location.

Unexpected inspection or parent-lock failures are INDETERMINATE and refuse
the operation before a writer is called. A genuinely absent physical archive
parent is allowed because no fallback object exists there. The destination
identity check is repeated immediately before the first write. This closes
the source-confirmed path-spelling weakness for identities exposed through
DOS locks. Disposable WinUAE tests now cover the examined AmigaOS 3.2
RAM-handler external-hardlink APPLY/SAVE topology. The 1 December A600
Phases 2 and 3B additionally verify normal APPLY/SAVE
operations on the examined physical external-hardlink topology, including
active-only changes with unchanged archived bytes and divergent-scope SAVE.
Explicit alternative identity aliases, other custom handlers, link types,
concurrency and physical-hardware Workbench launch/cache behavior remain
separate verification gaps. The resolver's
SYS archive use remains a *source* fallback, never a destination fallback.
See the [APPLY investigation](APPLY_ALIAS_PROTECTION_INVESTIGATION.md) and
[implementation report](APPLY_ALIAS_PROTECTION_IMPLEMENTATION_REPORT.md).

### BACKUP

BACKUP reads and parses the selected source (maximum 64 KiB), requires a
destination that does not exist and an accessible, explicitly specified
parent directory, and checks source aliases using file locks or matching
parent locks and names. These checks depend on the relevant locks resolving.
It shares a create-only validator with IMPORT and DELETE. All direct logical
`ENV:`/`ENVARC:` paths are refused case-insensitively before object lookup.
For physical destinations, protected parent locks are compared with the
destination parent using `SameLock`; only `LOCK_SAME` matches. Any filename
is protected under the ENV/ENVARC roots, while the SYS archive parent protects
only `deficons.prefs`. The known SYS logical path is also refused directly.
The implementation fixes the 26 November source-confirmed and host-reproduced
absent-file weakness without changing source reads, staging, verification or
rollback. A genuinely missing protected parent permits an unrelated backup;
an unexpected lock/identity error refuses the operation rather than assuming
the destination is unrelated. Custom handlers and alternative physical aliases
not exposed by the DOS lock identities remain native filesystem uncertainties.
See the [protected-destination implementation
report](BACKUP_PROTECTED_DESTINATION_IMPLEMENTATION_REPORT.md) and the
[original investigation](BACKUP_PROTECTED_DESTINATION_INVESTIGATION.md).
BACKUP is intended for recovery copies, not installation; RESTORE deliberately
restores files. BACKUP writes and flushes a staged file in a private sibling
directory, compares bytes before and after rename, and attempts to remove an
unverified final file on failure. The original source is not intentionally
changed. Staging and final-name safety rely on DOS operations; do not infer
general filesystem atomicity.

### RESTORE

RESTORE reads and parses the backup before preparing destinations; the
backup itself is not intentionally modified. With DATABASE it targets only
that explicit path, whether absent or existing, including an installed path
if explicitly selected. Without DATABASE it targets
`ENVARC:deficons.prefs` first and `ENV:deficons.prefs` second; if the two
resolve to the same physical destination it treats them as one. Source
aliases of any destination are refused, including same-parent/name checks
for absent paths where the relevant parent locks can be resolved.

Each destination is staged and verified before commit. Existing files are
copied and verified as recovery files, then moved to a held path during
commit. Destinations are committed and read back in persistent-first order.
On commit/verification failure the implementation attempts rollback in
reverse order. Successful rollback cleans transaction artifacts; failed
rollback returns 10, reports retained held/recovery paths or a newly created
file left in place, and requires manual recovery. Successful RESTORE cleans
its recovery files; unlike icon replacement, it does not promise to retain
them after success. Cleanup diagnostics can still be emitted.

These are intended safeguards and tested scenarios, not a guarantee against
all filesystems, crashes, races or interrupted power. Native physical alias,
write-protection and distinct-original dual-destination rollback need further
verification. Restoring database bytes does not prove live rule activation;
the command reports that DefIcons may require a restart.
See [transaction validation](BACKUP_RESTORE_VALIDATION_REPORT.md).

## 8. Production source architecture

Production objects are specified by `AMIGA_OBJECTS` in [Makefile](../Makefile):

- `main`, `commands`, `deficons_diagnostics`: ReadArgs, dispatch, output,
  return mapping and diagnostics.
- `deficons_database`, `deficons_parser`, `deficons_serializer`:
  source selection, validated hierarchy/raw records and binary reconstruction.
- `deficons_requester`: invocation-wide process-local DOS requester
  suppression with exact state restoration.
- `deficons_ini`, `deficons_import_args`, `deficons_import_amiga`,
  `deficons_merge`, `deficons_compatibility`: INI exchange, offline editing,
  output protection, positioning and editor guard.
- `deficons_output_protection`: shared BACKUP/IMPORT/DELETE create-only
  logical, physical and alias destination classification.
- `deficons_backup_args`, `deficons_backup_amiga`: backup and restore
  validation, staging, commit and rollback; RESTORE does not use the protected
  output policy.
- `deficons_workbench`, `deficons_workbench_amiga`: V47 policy and actual
  installed library probe.
- `deficons_check`, `deficons_check_amiga`: diagnostics and Amiga tool probe.
- `icon_resolver`, `icon_resolver_amiga`: scope-aware inheritance and DOS/
  icon.library adapter.
- `icon_clone`, `icon_mutation`, `icon_clone_amiga`: icon planning and
  destination identity preflight, staged binary/DiskObject backends and
  Amiga DOS lock classification.
- `icon_tooltypes`: bounded application ToolType parsing and transformation,
  disabled/standalone entries and protection of graphical `IM1`-`IM8` data.
- `deficons_test`, `deficons_test_amiga`: native provider identification,
  report ownership and metadata.

Host INI exporter, validator and merge utilities are separate entry points,
not additional production command implementations. JSON sources and host
tests are retained as historical references and are not production objects.

## 9. Build and test infrastructure

GNU make, VBCC configured for `+aos68k`, AmigaOS NDK headers/libraries and
GCC for host tests are required. Default compile flags are
`+aos68k -c99 -cpu=68000 -O2 -size -Isrc`; link flags are
`+aos68k -cpu=68000 -O2 -size -final -lamiga -lauto`. `CPU` is
overridable; the default is 68000.

Key targets:

- `make`, `make test`: production build and current host suite.
- `make test-ini`, `make test-merge`, `make test-backup-restore`,
  `make test-import-output-protection`: focused INI, hierarchy editing,
  BACKUP/RESTORE transaction/backend and IMPORT/DELETE output-protection
  tests.
- `make test-amiga-clone`, `make test-amiga-icon-formats`,
  `make test-amiga-backup-restore`, `make test-native-diagnostics`: build
  native disposable-root harnesses/diagnostics; building is not running.
- `make test-amiga-serializer`, `make test-amiga-ini`,
  `make test-amiga-merge`: cross-compile individual objects.
- `make prepare-68000-test-fixtures` and `make analyze-amiga-regression
  RUN=<run-directory>` prepare or analyze native regression evidence.
- `make test-icon-format-manifest` and `make test-icon-format-native-results`
  inspect fixture classifications and downloaded native results.
- `make test-json` and `make test-json-import` are historical host-reference
  targets, not proof of JSON production support.

Host inventory includes parser/format and serializer round trips, all 124
archived INI recognition-record reconstructions, INI malformed-input tests,
merge/position/replace/delete and argument tests, editor length and
Workbench guard tests, database search, CHECK, resolver, clone/mutation,
TEST support, BACKUP/RESTORE DOS fault injection and full-command IMPORT/DELETE
destination validation. Native harnesses use disposable roots and separate
component diagnostics. Test targets may write build and test-output files.

The 26 November 2026 host run added production identity-classification cases
for CLONEICON, SETICON and SETTOOL, including different paths with one
synthetic identity, physical archive aliases, indeterminate identity and
writer non-invocation after refusal. It added 10 production BACKUP protection
scenarios and 9 full-command IMPORT/DELETE scenarios. The pre-fix BACKUP run
reproduced 7 protected-output failures (41/48 scenarios); after the fix,
BACKUP/RESTORE is 49/49 and IMPORT/DELETE is 9/9. The complete host `make test`
suite passed, including the focused clone and mutation tests.

The recorded 0.9.0 source state at
`6e893f566ea95eb6662a0ae5769a33324cec22c9` completed the full `make test`
suite on 4 December 2026. This source state produces the 207,200-byte
development executable identified at the top of this document. Historical
PASS counts below remain scoped to their recorded binaries and must not be
substituted for the current suite.

On 27 November 2026 the retained Phase 2 worktree cross-compiled for Motorola
68000 and the complete host `make test` run passed with 336 `PASS` markers.
The resulting `build/DefIconsCLI` is **146,104 bytes**, SHA-256
`10E2CB5452B52C994EA46C2311BBFF604CACABD127775A9006DE3B169CB20B10`.
That executable hash is unchanged by the test-only fault instrumentation.
The earlier identified `78D5...B410` build completed the 44-case extended
native suite, 124 individual type exports, all supported insertion positions,
leaf replacement/deletion, exact-80 editor compatibility and disposable
official-editor round trips. The source reports 0.8.0 in command output and
embeds
`$VER: DefIconsCLI 0.8 (24.11.2026)`.

The 1 December Phase 2 run rebuilt with `make -B CPU=68000 all` and
`make -B test` (both RC 0, 336 PASS markers). The executable matched
the 146,104-byte SHA-256 above and all A600 readbacks in Phases 2, 3B and
3C. The tested source provenance is `main` commit
`c724101585fb2aa1ff2427da76b11a308d6297b2` plus the recorded pre-existing
working-tree patch, not a clean build from that commit alone. The later
reference checkout was `349191c797cee0f1d5cdb15bcafd893fb324defc`;
its equivalence to the tested build must be confirmed for release.
No production source edits or replacement build were made during 3B/3C.

## 10. Validation matrix

Current evidence includes the 27 November 2026 host and fault-injection
runs and the 1 December A600 release acceptance Phases 2, 3B and 3C. `Host` means
reported host verification; `WinUAE`, `Hardware`, and `Editor` identify actual
native, physical and official-editor evidence respectively. A dash means not
established by the cited evidence, not necessarily a failure.

| Feature / tested build | Implemented | Host | WinUAE | Hardware | Editor |
|---|---|---|---|---|---|
| Final 68000 compatibility corrections, 214,280-byte build `A6B1...824F` | Yes | Full `make test` passed; 50/50 backup/restore and focused CLONEICON lazy-ENV tests passed | 68000/no-FPU 4.12.2026 WinUAE build passed direct 16 KB and 4 KB Shell stack probes, direct 4 KB Shell CHECK ALL, native CLONEICON SAVE lazy-ENV verification, and explicit active/RAM RESTORE RC 0 checks; original ENV/ENVARC hashes were restored exactly; 4 KB Execute remains untested after earlier guest interruptions | Not established | N/A |
| Accepted Phase 3 0.9.0 `B22D...4210` / commit `6e893f5` | Yes | Full `make test` pass on 4 Dec 2026; command syntax audited against production dispatch | Phase 3B direct database, CHECK ALL, RESTORE and requester acceptance on WinUAE | Phase 3B physical A600 CHECK/RESTORE and corrected recognition acceptance | Exact-80 compatibility and representative generated databases accepted in prior editor evidence |
| Help-only worktree `CC53...5938` | Yes | Clean VBCC build and full `make test` pass; redirected HELP is LF-only, prompt/control-free and at most 72 columns | Bare/whitespace blurb, mixed-case HELP, specific invalid syntax, white/bold headings and styled interactive HELP, redirected plain HELP, 640x130 and 640x464 Shell paging, Space, Q, Ctrl+C and prompt-line replacement passed; Shell input remained normal afterward | Not established | N/A |
| Parser, LIST/INFO, CHECK; historical 0.7.0 JSON build `19F0...400C` | Yes | Pass | 44-case OS 3.2 baseline pass; CHECK may warn | Earlier versions passed selected cases | N/A |
| Earlier 0.8.0 INI build `78D5...B410` | Yes | Full `make test` pass, 124 records | 44/44 extended cases; 124/124 type exports; all positions; leaf replace/delete; 80/128 policy | Not established | Original, all insertion positions, replacement, deletion and exact-80 database opened; original/combined/80 Save As and reopen byte-identical |
| INI exchange and offline edits; older 0.8.0 build `574E...1E8A` | Yes | Pass, 124 records | Historical run blocked at endpoint | Not established | Not established |
| INI edit/restore workflow; 25 Nov backup build `AEBB...DC83` | Yes | Pass | Partial: import, replace, delete and full export workflow reported successful; not a complete INI regression | Not established | Not established for this INI build |
| Positioned import, REPLACE and DELETE; older JSON builds | Yes, now INI | Historical pass | Historical JSON pass superseded for current common INI operations by `78D5...B410` | Historical JSON import cases | Historical generated databases opened; current INI round trips now established separately |
| Icon clone/mutation | Yes | Pass | Disposable-root and representative format cases passed for historical build | v0.3/v0.4 disposable-root harness and 29-icon sweep passed | N/A |
| Phase 2 direct-write/recovery, current `10E2...B10` production source | Yes | Complete `make test`: 336 PASS markers | 68000 injected native probe passed D02-D04, D06-D09, core R01/R02/R04-R07 paths, T01-T05 and terminal S18 | Not established | N/A |
| A600 release acceptance Phase 2, production `10E2...B10` | Yes | Full `make -B test`: 336 PASS markers | — | All 29 SAVEs passed on AmigaOS 3.2, both scopes verified, no DOS 203 | N/A |
| A600 release acceptance Phase 3B, same production `10E2...B10` | Yes | Same 336 PASS build evidence | — | 45/45 calls (15 previews, 16 mutations, 14 intended refusals); CLONEICON/SETICON/SETTOOL APPLY/SAVE, CLEAR, REPLACE, USESOURCE, repeat/rejection cases and 3 representative formats; no DOS 203; baseline restored | N/A |
| A600 release acceptance Phase 3C, same production `10E2...B10` | Yes | Same 336 PASS build evidence; independent Python binary and INI verification | A600-generated fixtures verified in separate 68030 WinUAE | 84/84 calls; BACKUP, EXPORT, all 5 insertion modes, leaf/parent REPLACE, DELETE, explicit RESTORE, offline CHECK and expected refusal cases; installed data unchanged | 4/4 fixtures in editor 47.21 (inserted leaf, replaced parent, deleted leaf, restored); byte-identical Save As |
| Post-replay reboot, native TEST and Workbench integration (Phase 3A/3B) | Yes | — | Native TEST, direct recognition activation and reboot persistence passed | 14 standard fixtures and corrected-rule recognition/reboot evidence passed on tested A600 reports; physical visual Workbench inspection remains not repeated | WinUAE visual and Information-dialog evidence passed |
| Phase 2 traditional/CLEAR completion | Harnesses prepared | Matrix probe builds; host mutation tests pass | Not completed: `amigentd` did not return after stopping a malformed-script runaway | Not established | N/A |
| APPLY destination identity protection, current worktree | Yes | Synthetic distinct-path file/parent aliases, absent-target identity, physical SYS archive aliases and indeterminate identity pass; writers remain uncalled on refusal | Cross-compile only for this change; native handler/link verification outstanding | Not established for this change | N/A |
| BACKUP/RESTORE, `AEBB...DC83` | Yes | 49/49 current transaction/protection scenarios for present worktree; historical 39/39 fault scenarios for identified build | Explicit cases, 10/50 cycles and 8 initial rollback cases passed for identified older build; 300-cycle JIT-enabled run failed; JIT-off rerun passed | Not established | Restored files: awaiting verification |
| Shared BACKUP/IMPORT/DELETE output protection, current worktree | Yes | Before fix: 7/48 cases reproduced the defect; after fix: 49/49 BACKUP/RESTORE, 9/9 IMPORT/DELETE and full `make test` passed | 68000 production cross-compile passed; native runtime outstanding | Not established | N/A |
| TEST native provider | Yes | Comparison/report support tested | Representative 25 Nov 0.8.0 run passed on 68030, DefIcons 47.9; report does not record executable hash | Not established | N/A |
| Live installed RESTORE and rule activation | Yes | Transaction and fault coverage pass | APPLY/SAVE and restoration pass; controlled direct-edit activation is separately established | RESTORE/rollback and reboot state passed; RESTORE-specific changed-rule activation is not separately isolated from direct-import acceptance | N/A |
| Workbench guard | Yes | Version matrix passed | V47 pass; 4 Dec mixed Workbench 2.04/Kickstart 3.1 V40 rejection passed graceful refusal; authorized V40 UNSAFE operations crashed | Not established for current guard | N/A |

The earlier native milestone is documented in the
[native INI regression report](NATIVE_INI_REGRESSION_REPORT.md). It verifies
the common production INI workflow for one identified executable, including
official-editor round trips. It does not claim exhaustive native parent
replacement, all malformed-input permutations, native custom-handler output
protection or live activation. Phase 3C closes the representative parent
replacement and current-build offline database/editor acceptance gaps; its
output-protection checks deliberately used only disposable ordinary files.
The Phase 2 deterministic fault evidence is
documented in
[the implementation report](../test-output/DefIconsCLI-Phase2-Implementation-Report.md)
and [the native fault log](../test-output/DefIconsCLI-Phase2-Completion/native-fault-results.log).
It does not replace the still-outstanding traditional-directory and
external/protected CLEAR matrices.

Historical JSON validation, editor results and executable identities remain
in [archived status](archive/PROJECT_STATUS_20261125.md) and
[OS 3.2 regression report](../AMIGAOS32_REGRESSION_REPORT.md). They do not
prove native validation of the INI implementation.

### 25 November BACKUP/RESTORE stress evidence

On WinUAE `127.0.0.1`, AmigaOS 3.2, 68030/68882, the 123,592-byte
`AEBB5D5C1145036B632887B3301F85A71499A33E4F7443D34D1731EFB745DC83`
build passed native single operations and separate 10- and 50-cycle runs.
A requested 300-cycle run with user-confirmed JIT enabled stopped after
26 cycles with illegal-instruction `80000004` during the next BACKUP.
Mapped return addresses after DOS calls are caller evidence, not the fault
PC. Component isolation, including the production verifier/copy and an
eight-case rollback harness, passed without reproducing the fault.

After a clean reboot, the same executable passed 300 BACKUP and 300 RESTORE
operations with user-confirmed JIT disabled and matching source, backup and
destination bytes. JIT state was not independently exposed by Amigent;
reboot, monitoring and wrapper differences also changed. This does **not**
establish that JIT caused the crash or that disabling it is a production fix.
The original suspended task was lost at reboot and is no longer available.
Resource-leak assessments are inconclusive due to retained test/job data and
system activity. See [crash investigation](BACKUP_RESTORE_CRASH_INVESTIGATION.md),
[component diagnostics](NATIVE_COMPONENT_DIAGNOSTICS_REPORT.md), and
[JIT comparison](BACKUP_RESTORE_JIT_COMPARISON_REPORT.md).

### Environment identity and safety

The configured local target is WinUAE at `127.0.0.1:6801`, with GDB at
`127.0.0.1:2345`; expected configuration is 68030, 2 MiB chip, 256 MiB fast,
Kickstart 47.111 and MMU disabled. The 25 November stress report verified
WinUAE, 68030 and the listed OS/memory environment; MMU and JIT settings
were not independently exposed. A 23 November status instead reported a
68040 and Amigent 1.5.0; it is a historical configuration, not evidence that
the current session matches it. The earlier real-hardware v0.2/v0.4 icon
tests identify `192.168.11.195` as a 68040 machine.

The archive calls `192.168.0.86` both an earlier WinUAE endpoint and a later
real Amiga target. The surviving statements do not resolve whether this was
address reuse or a labeling error; do not infer identity from the address.
The separately registered physical A600 requires explicit authorization
for a scoped session. The 1 December Phase 1 acceptance run used that
authorization for backup, restoration and an independently approved reboot.
Phase 2 was separately authorized for the documented 29 icon SAVEs.
Phase 3B was separately authorized for temporary test icon mutations and
restoration; Phase 3C was separately authorized for offline database tests.
The reports identify profile `A600` at `192.168.11.195` as physical 68040,
Kickstart 47.111, AmigaOS 3.2, Workbench 47.5, workbench.library 47.42,
icon.library 47.5, DefIcons 47.9 and AmiGent 1.6.0 (protocol 6).
ENV: resolved to RAM Disk:ENV and ENVARC: to Workbench:Prefs/Env-Archive,
with the startup external RAM link. These are recorded test observations,
not a live connection claim. The usual development and emulator tests
remain WinUAE-only unless a new scoped physical-hardware session is
explicitly authorized.

Before any future Amigent actions, read the
[testing plan](AMIGENT_1_4_TESTING_PLAN.md), select the machine authorised
for the test, and positively identify it by returned name/address; stop and
ask if it does not match. WinUAE remains the default development and
regression target. Discover the current tool catalog. Never use
`Assign <name>:` alone to inspect an assignment: it removes it. Use `Assign`
or `Assign <name>: EXISTS`. Do not change system assignments, installed
icons, rules, startup files or memory in ordinary development sessions.
Explicitly authorised physical-hardware or installed-database acceptance
must follow a documented backup, verification, restoration and reboot plan.
Fleet-wide operations require separate explicit authorisation. Preserve
execution history. GDB memory reads and checkpoint saves have been
unreliable; after debugger errors check status and resume the CPU if needed.

## 11. Known issues and limitations

- The original WinUAE `80000004` exception is unresolved; fault PC and
  root cause are unknown. No production fix has been established.
- Direct installed recognition-database IMPORT/REPLACE/DELETE and native
  recognition activation are now validated on the physical A600, including
  APPLY scope discard and SAVE persistence after reboot. Live installed
  RESTORE state and restoration transactions are separately validated, but
  a changed-rule RESTORE activation sequence was not isolated as its own
  experiment and must not be inferred solely from direct-edit acceptance.
- The historical 0.8.0 native INI and offline edit/recovery acceptance is verified
  on the A600, including representative parent replacement and malformed input.
  Broader malformed-input permutations and native custom-handler output
  protection remain evidence gaps; host fault injection does not prove all
  real filesystems.
- BACKUP/IMPORT/DELETE protected-output behavior is host-regression verified and
  68000 cross-compiled. Native custom handlers, external links and alternative
  physical aliases still require disposable filesystem verification; host
  success does not prove comprehensive native alias coverage.
- APPLY alias protection is host-verified for synthetic identity aliases and
  68000 cross-compiled. Ordinary active-only writes and SAVE on the tested
  RAM-handler external-hardlink topology passed WinUAE and A600 acceptance;
  deliberate native alias-refusal cases, additional custom handlers and link
  types remain verification gaps.
  The check protects existing file identity, absent-target parent/name
  identity and the physical SYS archive where those relationships are
  exposed through DOS locks; it is not a claim of handler-independent
  filesystem identity.
- Current parser supports a bounded subset of known database formats and
  actions; evaluator semantics and a live HUNK_CODE example remain uncertain.
  Complete `Scope=Database` INI REPLACE is supported, but other historical
  exchange formats are not linked into production.
- Icon format coverage is representative, not exhaustive; production
  SETICON/SETTOOL verification does not compare every image or metadata
  field, and icon file metadata is not retained by clone.
- Representative icon reboot and persistence cases passed in later
  Phase 2C/2D and Phase 3B evidence. Remaining icon coverage gaps include an
  isolated persistent-only CLONEICON refusal, physical Workbench visual launch
  and cache refresh, and some custom-handler cases. Repeated identical SAVEs
  can retain recovery evidence; some invalid inputs have generic diagnostics.
  These are limited coverage or usability observations, not demonstrated
  data-loss defects.
- Active/persistent observations and filesystem paths do not establish the
  Workbench cache. Archive-first inventory deliberately omits active-only
  overrides; CHECK does not scan orphan icons, validate artwork, repair,
  launch tools or refresh Workbench.
- UNSAFE on unsupported Workbench can crash/reset. Earlier 3.1 defects
  remain unresolved; compatibility with additional systems is unproven.
- GDB memory reads/checkpoint creation and some Amigent job/screenshot
  behavior have reported infrastructure limitations; they are not CLI
  test passes. Sanitizer runtimes were unavailable in the recorded host
  investigation.
- The target identity historically associated with `192.168.0.86` is
  contradictory; resolve from independent evidence before making claims.

## 12. Outstanding development and verification

### Focused remaining release acceptance (recommended)

Phases 1, 2, 3B, 3C and direct-database Phase 4 are complete for their
identified builds. The following are the remaining recommended release
gates; they are not yet recorded as passes. Subject to explicit
authorization and the safety rules above:

1. **Final physical visual/launch check, if release policy requires it.**
   Database and icon persistence, corrected recognition, CHECK and requester
   handling are already accepted on tested WinUAE and physical targets.
   Remaining physical-only Workbench evidence is display refresh, Information
   dialog and representative double-click launching. Do not use this gap to
   relabel completed recognition or transaction passes.
2. **Focused alias/handler completion on disposable WinUAE.**
   RESTORE APPLY/SAVE and direct database persistence are complete on the
   final acceptance build. Remaining work is an independently configured
   native alias/refusal topology for BACKUP/IMPORT/DELETE and icon APPLY
   (including absent targets, alternative assigns, custom handlers and known
   physical archive identities). Existing host and injected native tests
   remain applicable evidence; keep installed physical A600 preferences out
   of failure tests.
3. **Bounded stability retest.** Retest the historical
   BACKUP/RESTORE `80000004` exception on the identified production
   executable under controlled conditions; if it recurs capture actual
   fault PC, registers and task state. Do not equate JIT-off with a fix.
   Record any unresolved non-reproduced historical limitation.
4. **Phase 5: Final documentation and release build/package.**
   Align README, examples, changelog and known limitations with the selected
   release identity,
   then perform a stock 68000 smoke test on supported Workbench V47+; review
   source provenance and the recorded patch, produce a clean identified
   release commit/build, compare binary SHA-256 and revalidate differences if
   needed. Re-run the host suite, check the unsupported-Workbench guard and
   validate the actual distribution archive from a clean installation.

### Deferred or conditional verification

The following historical gaps remain documented; they need not trigger
another broad regression campaign unless evidence or release priorities
require them:

- Full traditional independent-directory S01-S20 matrix, remaining
  external/protected CLEAR combinations, isolated R03/R06 states and
  isolated persistent-only CLONEICON refusal beyond the focused safety
  cases above.
- Exhaustive malformed-input permutations, additional handler/link
  combinations and unusual icon/database variants.
- Earlier OS 3.1 UNSAFE crashes; older-OS support is outside the current
  Workbench V47+ release policy.
- Contradictory historical endpoint provenance at `192.168.0.86`;
  do not rely on that address alone.
- Expanded diagnostics or optimization of repeated identical SAVEs,
  additional exchange formats, and automatic Workbench refresh or provider
  reload are not required new features for the first release.

Release sign-off should require no unresolved reproducible normal-use
crashes or data-loss defects on supported configurations, completed
mandatory gates, documented limitations and a distribution archive
traceable to the accepted executable. The completed A600 matrices should
not be repeated wholesale unless the release executable changes or a new
regression is identified.

## 13. Supporting documentation

- [DefIcons technical reference](DefIcons_Technical_Reference.md) and
  [research evidence index](research/DefIcons_Technical_Reference_Evidence_Index.md):
  independent reverse-engineered format, recognition, icon, environment and
  runtime documentation. The first edition distinguishes official,
  source-verified, binary-verified and native evidence from unresolved
  questions without treating DefIconsCLI policies as operating-system rules.
- [A600 rollback acceptance](A600_ROLLBACK_REPORT.md),
  [real workload replay](A600_REPLAY_REPORT.md),
  [physical icon acceptance](../DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md),
  and [direct-database acceptance](DIRECT_DATABASE_EDIT_A600_PHASE4_ACCEPTANCE_REPORT.md):
  retained physical hardware and associated editor evidence. The separately
  named 45-call icon and 84-call offline-database reports are not present in
  this checkout.
- [User Manual](DefIconsCli_Manual.md) and [Command List](CommandList.md):
  authoritative user guidance and concise command syntax for 1.0.0.
  [USER_MANUAL_VERIFICATION_REPORT.md](USER_MANUAL_VERIFICATION_REPORT.md)
  is a retained historical draft, not the current manual or a standalone
  test report.
- [README](../README.md) and [changelog](../CHANGELOG.md): usage and history;
  some older prose may lag this source-reconciled status.
- [Original status archive](archive/PROJECT_STATUS_20261125.md): full
  historical test records, hashes, decisions and superseded statements.
- [INI implementation](INI_IMPLEMENTATION_REPORT.md),
  [INI specification](DEFICONS_INI_SPECIFICATION.md),
  [native regression](NATIVE_INI_REGRESSION_REPORT.md) and
  [AI agent guide](AI_AGENT_GUIDE.md).
- [Binary format](DEFICONS_BINARY_FORMAT_INVESTIGATION.md),
  [serializer](DEFICONS_SERIALIZER_DESIGN.md),
  [merge](DEFICONS_MERGE_DESIGN.md),
  [positioning](DEFICONS_IMPORT_POSITIONING_DESIGN.md),
  [replacement](DEFICONS_REPLACE_DESIGN.md) and
  [deletion](DEFICONS_DELETE_DESIGN.md): design history; older documents may
  use JSON examples.
- [BACKUP/RESTORE validation](BACKUP_RESTORE_VALIDATION_REPORT.md),
  [protected-destination investigation](BACKUP_PROTECTED_DESTINATION_INVESTIGATION.md),
  [protected-destination implementation](BACKUP_PROTECTED_DESTINATION_IMPLEMENTATION_REPORT.md),
  [crash investigation](BACKUP_RESTORE_CRASH_INVESTIGATION.md),
  [JIT comparison](BACKUP_RESTORE_JIT_COMPARISON_REPORT.md) and
  [native diagnostics](NATIVE_COMPONENT_DIAGNOSTICS_REPORT.md).
- [APPLY alias-protection investigation](APPLY_ALIAS_PROTECTION_INVESTIGATION.md)
  and [implementation report](APPLY_ALIAS_PROTECTION_IMPLEMENTATION_REPORT.md).
- [Native identification](NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md),
  [Amiga 68000 manual tests](DEFICONS_68000_MANUAL_TESTS.md),
  [OS 3.2 regression](../AMIGAOS32_REGRESSION_REPORT.md),
  [Amigent plan](AMIGENT_1_4_TESTING_PLAN.md) and
  [reliability log](AMIGENT_RELIABILITY_LOG.md).
- [68000 compatibility corrections](V1_68000_COMPATIBILITY_CORRECTIONS_REPORT.md)
  records the final 64 KB stack declaration, CLONEICON lazy-ENV verification,
  explicit active RESTORE routing and the remaining untested 4 KB Execute
  execution method.

# Direct recognition database editing Phase 2 acceptance

## Result

**READY FOR RELEASE WITH KNOWN LIMITATIONS**

The final 68000 production executable was accepted for file-level database
transactions and native recognition behavior on the configured disposable
WinUAE installation. The official preferences-editor GUI acceptance and
physical-A600 Phase 4 checks were not executed.

## Executable and environment

- Production: DefIconsCLI 0.8.0, 68000 VBCC build.
- Final size: 153,164 bytes.
- Final SHA-256:
  `A416782B6A6CDAE1B83DE03C623272EBD481EDB1FF4414DDB9102F5973E241C2`.
- WinUAE at `127.0.0.1`, AmigaOS 3.2, Kickstart 47.111, Workbench 47.5.
- CPU 68030 with 68882 FPU, 2 MiB Chip and 256 MiB Fast RAM.
- No physical A600 was contacted.

## Host regression

The complete `make -B test` run exited 0 with 349 PASS markers. Relevant
results include:

- 49/49 BACKUP/RESTORE filesystem cases.
- 12/12 IMPORT/DELETE output-protection and direct-transaction cases.
- all parser, serializer, editor-compatibility and database-search tests;
- all INI import/merge/replacement/deletion and positioning tests;
- malformed INI, invalid hierarchy, duplicate type, invalid parent, parent
  deletion, missing type and final-type refusal cases;
- exact all-record round trips and byte-identical import/delete round trip.

The final focused test also reran after the two Phase 2 fixes and passed.

## Disposable native transaction matrix

A 68000 test-only native harness used isolated `RAM:` active and persistent
database paths. All 11 scenarios passed:

1. DRYRUN left both databases byte-identical.
2. APPLY changed active only.
3. Duplicate APPLY was refused without mutation.
4. Divergent scopes were reported and synchronised by SAVE.
5. REPLACE SAVE preserved the 125-type hierarchy and verified both scopes.
6. SAVE import/delete returned the original database bytes.
7. A missing persistent destination was created and verified.
8. Applied databases matched the host-generated merged and replaced fixtures.

The existing native fault-injection harness passed 8/8 RESTORE transaction
cases: recovery-copy creation, stage creation/verification, destination rename,
final verification, rollback of existing/new destinations, failed active
update after persistent commit, and retained recovery after failed rollback.
This is directly relevant because generated database editing reuses those
transaction primitives.

## Installed WinUAE sequence

Verified backups were taken before mutation:

- ENV: 124 types, 2,752 bytes.
- ENVARC: 124 types, 2,752 bytes.
- Both SHA-256:
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.

Observed sequence:

| Step | Result | RC |
|---|---|---:|
| Baseline LIST/CHECK/TEST | Valid 124-type database; test files identified as `ascii`; CHECK retained baseline warnings | 0 / 5 |
| IMPORT DRYRUN | No installed change | 0 |
| IMPORT APPLY | ENV became 125 types; ENVARC remained 124; native TEST immediately returned `flac` | 0 |
| Reboot after APPLY | ENV returned to 124 types; TEST returned `ascii` | 0 |
| IMPORT SAVE | Both databases became 125 types; TEST returned `flac` | 0 plus cleanup warning in initial build |
| REPLACE SAVE | Offset changed from 0 to 10; zero-offset file became `ascii`; offset-10 file became `flac` immediately | 0 plus cleanup warning in initial build |
| DELETE DRYRUN | Proposed 125-to-124 change; no installed mutation | 0 |
| DELETE APPLY | ENV became 124; ENVARC remained 125; TEST immediately returned `ascii` | 0 |
| Reboot after DELETE APPLY | The persistent 125-type corrected definition returned; TEST returned `flac` | 0 |
| DELETE SAVE | Both databases returned to 124 types; TEST returned `ascii` | 0 |
| Final reboot | Both databases remained 124 types; TEST remained `ascii`; original hashes returned exactly | 0 |

Final active and persistent files were 2,752 bytes, 124 types, and
byte-for-byte identical to their pre-test backups.

## Recognition activation findings

Recognition-level behavior was tested with controlled files:

- `fLaC` at offset 0 matched the inserted rule immediately after APPLY/SAVE.
- The corrected rule at offset 10 stopped matching the offset-0 file and
  immediately matched the offset-10 file.
- Deletion stopped the matching definition immediately without restart.
- Rebooting removed APPLY-only additions/deletions and restored persistent
  state.
- No documented reload command was established. `DEFICONS`/`deficons` ARexx
  ports exist, but a `HELP` request produced no evidence of a supported
  reload interface.

In this tested WinUAE AmigaOS 3.2 configuration, native identification observed
file changes immediately. A reboot remains the verified way to discard
session-only APPLY state and reload persistent SAVE state.

## Defects found and fixed

### ENV lazy-loading Rename collision

The first installed APPLY hit DOS 203 when a staged file was renamed over
`ENV:DefIcons.prefs`. The rollback Rename also returned 203. The active file
was nevertheless read back byte-identically from persistent storage.

The transaction was changed to use the same verified active-shadow pattern
used by icon mutation: retain and verify the original recovery copy, copy the
staged database directly into the active path, verify it, and restore the
recovery bytes if the copy or verification fails. ENVARC retains staged rename.
Subsequent native APPLY, DELETE APPLY and SAVE paths passed.

### Misleading cleanup success

Successful persistent commits could leave an empty `ENVARC:DBK...` directory
with DOS 202 because a running object kept the directory in use. The databases
were correct, but initial builds returned 0. The implementation now retries
object release, reports the exact directory and returns warning RC 5 when
cleanup remains incomplete. The directory becomes deletable after reboot.

Host fault coverage verifies a committed result with cleanup failure returns
`DEFICONS_IMPORT_AMIGA_WARNING`. A native installed IMPORT SAVE subsequently
returned RC 5, while all bytes and both databases were verified.

### Offline DRYRUN reporting

DRYRUN with explicit `DATABASE=` initially listed ENV/ENVARC as intended
targets. It now reports the selected database as unchanged and explicitly says
installed databases are not targeted.

## Native refusals

All representative invalid operations returned RC 10 without installed
mutation:

- parent deletion;
- nonexistent deletion;
- duplicate import;
- malformed INI;
- malformed database hierarchy;
- `DATABASE` with APPLY or SAVE;
- `OUTPUT` with a direct mode;
- conflicting APPLY/SAVE modes.

## Failure, alias and protection results

- Host filesystem failure coverage passed write, verification, rename,
  rollback and partial-SAVE cases.
- Native injected RESTORE rollback passed 8/8.
- ENV/ENVARC lazy external-link behavior was directly exercised and fixed.
- ENV and ENVARC alias logic and protected-root identity remain covered by
  host tests; a conclusive independently configured native alias topology was
  not constructed.
- Direct protection of `ENV:`, `ENVARC:` and installed system preferences was
  not weakened.

## Editor compatibility

The 124/125-type databases passed the existing structural, rule-length and
host editor-compatibility suites. The running DefIcons provider prevented
opening a second `DH0:Prefs/DefIcons` instance through the available Amigent
start operation. Consequently, Phase 2 did not complete a GUI Open/Save As/
reopen acceptance in the official preferences editor; historical editor tests
of generated offline databases remain separate evidence.

## Known limitations and physical A600 recommendation

- A committed SAVE can require RC 5 for cleanup when AmigaDOS retains an
  empty ENVARC staging directory; the directory is safe to remove after the
  relevant running object closes or the system reboots.
- Native official-editor Open/Save As/reopen remains outstanding.
- A fully independent native physical alias configuration remains outstanding.
- No supported explicit recognition-engine reload command is established.

Recommended physical A600 Phase 4 tests:

1. Repeat only the focused installed sequence with unique test type.
2. Verify active-only APPLY and rollback on the real lazy-ENV topology.
3. Verify one persistent SAVE and both cleanup outcomes (RC 0 and RC 5).
4. Confirm immediate native TEST behavior and reboot persistence.
5. Restore and compare both original SHA-256 hashes.
6. Use the official editor separately if an exclusive editor session can be
   opened without disturbing the running DefIcons provider.


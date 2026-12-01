# DefIconsCLI Phase 2 implementation report

Date: 27 November 2026  
Initial revision: `c724101585fb2aa1ff2427da76b11a308d6297b2`  
Initial worktree: clean

## Final Phase 2 Safety Validation

### Executive summary

The final safety-validation exercise was started on 27 November 2026 from the
retained Phase 2 worktree. The configured WinUAE target was positively
identified as WinUAE at `127.0.0.1` with AmigaOS 3.2, Kickstart 47.111,
Workbench 47.5 and a 68030. No physical A600 or fleet-wide operation was
attempted.

Deterministic native direct-write, restoration, absence and retry tests passed
on disposable RAM paths. The traditional S01-S20 retry was prepared, but its
first script transfer exhibited the known CRLF runaway symptom. Ctrl-C/Ctrl-F
did not end the job; a clean restart stopped it. Both scripts were subsequently
verified as LF-only, but `amigentd` did not return after the restart. The
WinUAE CPU remained running under the emulator; it was explicitly resumed and
its final GDB status verified `running`, with no debugger stop.

Therefore the remaining matrix and external CLEAR work is **NOT TESTED** in
this retry. Production behavior and recognition definitions were not changed.
The only source instrumentation is excluded unless the dedicated
`DEFICONS_ICON_NATIVE_FAULT_TEST` build define is supplied.

### Baseline and final build

Baseline and final production executable results matched:

- Git revision: `c724101585fb2aa1ff2427da76b11a308d6297b2`.
- Initial retained Phase 2 worktree: modified, as recorded before validation.
- Host regression suite: exit 0, 336 `PASS` markers.
- 68000 production build: exit 0.
- Executable: `build/DefIconsCLI`.
- Size: 146,104 bytes.
- SHA-256:
  `10E2CB5452B52C994EA46C2311BBFF604CACABD127775A9006DE3B169CB20B10`.
- `git diff --check`: clean.

### Requested final cases

| Area | Classification | Reason |
|---|---|---|
| D02-D04, D06-D09 | PASS (injected) | Real staging, active replacement and rollback paths executed |
| D05 verified restoration | PASS (injected) | Successful rollback followed by verified original semantics |
| D07 cleanup failure after recovery | PASS (injected) | Primary and cleanup DOS 223 retained independently |
| R01, R02, R04, R05-R07 | PASS/PARTIALLY VERIFIED (injected) | Correct absent, partial-delete and unverified-state handling; R03/R06 were not isolated |
| T01-T04 | PASS (injected) | No collision, one/multiple collisions and exhaustion |
| T05 | PASS (injected) | Collision followed by terminal DOS 223 |
| S18 unwritable destination | PASS (injected) | Terminal DOS 223 at production temporary-directory boundary |
| Traditional independent-directory S01-S20 | NOT TESTED | `amigentd` did not return after stopping the CRLF runaway |
| External-hardlink CLEAR C-EXT01-C-EXT07 | NOT TESTED | Guest daemon unavailable after restart |
| Protected CLEAR C-P01-C-P05 | NOT TESTED | Guest daemon unavailable after restart |
| Failed-APPLY archive integrity | PARTIALLY VERIFIED | Existing successful APPLY checksum retained; no new injected-archive checksum rerun |

### Configuration preservation

No installed assignment, recognition database, startup file or installed icon
was modified. Earlier completion checksums remain the authoritative
configuration-preservation evidence; no fresh checksum pass was possible
after the daemon stopped responding.

### Release blockers and verdict

**Final Phase 2 verdict: INCOMPLETE.**

The remaining blocker is execution-environment availability for the
traditional matrix and CLEAR/archive-integrity cases. Direct-write recovery
and deterministic retry safety now have native injected evidence.

Readiness for real A600 acceptance testing: **NOT READY**. `amigentd` must be
restored, then every outstanding matrix/CLEAR case must be executed and
classified before moving to physical-A600 acceptance testing.

## 1. Executive summary

Phase 2A, 2B and 2C are implemented. Phase 2D host, 68000 build and focused
native WinUAE validation passed. The original external-hardlink DOS 203 was
resolved in the reproduced disposable SAVE and APPLY scenarios by replacing
the active rename assumption with a verified active shadow write and by
rechecking SAVE after the persistent commit.

Full Phase 2 completion is **not claimed**: the complete S01-S20 rerun,
Workbench launch/reboot acceptance and physical A600 acceptance were not
performed.

## Phase 2 completion exercise

### Completion exercise summary

The 27 November 2026 completion exercise revalidated the current worktree on
WinUAE at `127.0.0.1` (AmigaOS 3.2, Kickstart 47.111, Workbench 47.5, 68030).
It did not contact the physical A600. The original 203 failure was not observed
in the corrected S01-S20 external-link execution. Actual CLI coverage verified
the warning return code 5 and the combined partial-failure return code 10.

Phase 2 is **not yet complete**. The full traditional-directory S01-S20 rerun,
deterministic S19 collision/exhaustion matrix, post-write direct-write
corruption/recovery cases and several format/CLI combinations remain
outstanding. These limitations are not evidence that the corrected paths fail;
they are work not verified by this exercise.

### Baseline and final build

- Baseline revision for the Phase 2 diff: `c724101585fb2aa1ff2427da76b11a308d6297b2`.
- Exercise started from the retained worktree at that revision's descendant.
- Final host regression: exit 0, 336 `PASS` markers.
- Final 68000 production build: exit 0.
- Executable: `build/DefIconsCLI`.
- Final size: 146,104 bytes.
- Final SHA-256: `10E2CB5452B52C994EA46C2311BBFF604CACABD127775A9006DE3B169CB20B10`.
- `git diff --check`: clean.
- VS Code diagnostics on the changed C/Makefile surfaces: no errors.

### S01-S20 external-link results

The retained native probe linked each disposable RAM active root to its FFS
archive and recorded transaction state, primary/cleanup/rollback errors and
final tools.

| Case | Result | Evidence classification |
|---|---|---|
| S01 | Both destinations saved and verified; no 203 | PASS |
| S02 | Unmaterialised archived source saved and verified; no 203 | PASS |
| S03 | Pre-accessed/materialised source saved and verified; no 203 | PASS |
| S04 | Active-only original followed by SAVE; both verified | PASS |
| S05 | Identical metadata replaced; both verified | PASS |
| S06 | Different Default Tools converged; both verified | PASS |
| S07 | Unrelated active artwork converged to source semantics; both verified | PASS |
| S08 | Existing Default Tool replaced; both verified | PASS |
| S09 | Three repeated identical saves verified; no 203 | PASS |
| S10 | `C:List`/unset alternation remained successful and repeatable | PASS |
| S11 | Existing targets correctly refused without REPLACE | PASS |
| S12 | APPLY changed active only; archive remained byte-identical | PASS |
| S13 | APPLY then SAVE remained independently correct | PASS |
| S14 | Protected held original produced verified persistent commit and partial active failure | PASS for protected cleanup/refusal contract |
| S15 | Protected active path produced genuine active failure after persistent commit | PASS |
| S16 | Protected persistent held original produced cleanup 222 plus active failure | PASS |
| S17 | Missing destination directories failed safely with DOS 205 | PASS |
| S18 | Destination directory `-W` did not prevent FFS creation; genuine unwritable condition not established | PARTIALLY VERIFIED |
| S19 | Ordinary no-collision execution passed; required deterministic collision states were not executed | PARTIALLY VERIFIED |
| S20 | Separate independent-directory reproduction committed persistent state and reported active DOS 212 | PASS |

The original S01-S20 matrix used the old implementation as a reproduction
exercise; this rerun uses the current production transaction implementation.
The external-link save/apply results therefore replace the Phase 1 defect
expectation for the reproduced topology.

### Supplemental P14, P15, P222 and DOS 203

- P14 and P15 retained the Phase 1 safe-refusal/protection evidence.
- P222 was repeated through the production transaction.
- A separate warning-only CLI run committed both scopes, retained cleanup DOS
  222 and recovery/held-original paths, and returned **WARN / 5**.
- A persistent cleanup warning combined with a genuine active DOS 212 failure
  returned **ERROR / 10**.
- No corrected applicable S01-S13 execution produced DOS 203.
- The 203 remains a valid possible causative error and is not globally
  suppressed; verification and transaction state still distinguish genuine
  failure from committed state.

### Native CLEAR and CLI results

Actual native CLI evidence established:

- CLEAR of an existing `C:List` value in an independent disposable active root.
- Repeated CLEAR when the value was already unset.
- CLEAR APPLY with archive preservation and explicit `NULL` verification.
- CLEAR SAVE with persistent and active `NULL` verification.
- CLEAR on inherited `zip`, which created only `def_zip.info`.
- CLEAR DRYRUN with no destination modification.
- CLEAR without required REPLACE, CLEAR+TOOL and empty TOOL refusal.
- Protected active write refused with DOS 223 and `FAILED WITHOUT CHANGE`.
- INFO, CHECK and TEST exercised their production paths.

External-hardlink CLEAR SAVE, independently modified active-artwork CLEAR,
protected-destination combinations and the full C01-C15 matrix were not all
completed. The actual parser and mutation engine, rather than a synthetic enum
boundary, were exercised for the cases listed above.

### Direct write, rollback and recovery

Native coverage now includes:

- Direct active write refusal before modification (DOS 223).
- Verified `FAILED WITHOUT CHANGE` state and retained recovery copy.
- Persistent success followed by genuine active failure (DOS 212).
- Independent cleanup warning plus successful active commit.
- Combined cleanup warning and active failure with return code 10.

Post-modification partial writes, write-success/verification-failure and
restoration-failure injection remain outstanding. Source review identified and
corrected an absence-restoration edge case: when a new destination never
materialised, the rollback path now accepts a separately confirmed missing
destination instead of treating `DeleteFile()`'s DOS 205 as a rollback failure.
That branch requires dedicated deterministic failure injection before Phase 2
can be declared complete.

### Extended icon metadata and artwork

The existing native format harness passed for representative:

- traditional Workbench/OS 1.3 icon data;
- NewIcons data;
- Colour/Glow-style icon data.

For each fixture it verified SETTOOL semantic preservation, SETICON
PRESERVETOOL/USESOURCE/SAVE, CLONEICON, normal/selected classic images, Tool
Types, positions, stack, gadget fields and exact discovered extended-image
payload bytes. Source fixtures remained byte-for-byte unchanged. Raw payload
identity is established only for the tested files, not as a universal format
guarantee. Workbench visual comparison was not performed.

### APPLY archive integrity

The external S12 archive icon was SHA-256-identical before and after APPLY:

```text
B033D480CCB178E0B72E37CC14D0008D1D0247BAAFE3E75663BDFDC61C73CED7
```

The active-only result was a different, correctly requested icon. SETTOOL
CLEAR and SETICON format cases likewise left the corresponding persistent path
absent/unchanged in the exercised independent scopes. Not every APPLY command
family was checksum-tested.

### Production review findings

No transaction, alias-safety or 68000 compatibility blocker was found in the
reviewed core diff. Four concrete completion findings were corrected:

| Finding | Severity | Source/function | Correction |
|---|---|---|---|
| Native format/link test executables omitted diagnostic objects | Medium build defect | `Makefile` native test link rules | Link `deficons_diagnostics.o`. |
| Native format probe used an obsolete resolver callback signature | High test-harness defect | `format_probe()` | Supply Tool Type count/readability outputs expected by the current callback ABI. |
| SETTOOL APPLY reported the requested active tool as if it were the persistent result | Low reporting defect | `icon_mutation_run()` | Leave persistent Default Tool unchanged for APPLY and add a host regression. |
| New-target rollback treated already-absent state as DeleteFile failure | Medium recovery defect | `restore_direct_replacement()` | Confirm absence with `Lock()` and accept it as restored state. |

The active write still verifies complete available icon semantics and retains
recovery data on unverified state. The review did not establish every
post-write injected-failure branch.

### Tests, configuration and final status

- New native SAVE-matrix probe: `tests/native/test_save_matrix.c`.
- Isolated native CLI build target added, with mutation roots confined to
  disposable `RAM:` and `Workbench:` paths.
- Existing Phase 2 host tests remain complete and passing at 336 markers.
- Installed active/persistent `DefIcons.prefs` copies both SHA-256
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.
- Installed active/persistent `def_archive.info` copies both SHA-256
  `07F79A1B021B342478EDD3F362A034EE750016199F7A1984786FA94315FD7656`.
- `ENV:` remained `RAM Disk:ENV`; `ENVARC:` remained
  `Workbench:Prefs/Env-Archive`; no installed icon/database was written by the
  completion tests.
- An AmigaDOS script with Windows line endings caused a runaway output job;
  it did not crash the guest. Ctrl-C attempts did not stop it, so WinUAE was
  cleanly restarted and revalidated. LF-normalised scripts subsequently ran
  successfully.
- Disposable RAM roots and protected held originals were retained rather
  than recursively deleted.

### Outstanding limitations and Phase 3 recommendation

The following remain completion gaps:

1. Full current S01-S20 independent-directory matrix.
2. Native S18 genuine unwritable destination or deterministic API injection.
3. S19 first-success, collision, repeated-collision, exhaustion and different-error cases.
4. D02-D09 partial/corrupt/verification/restore failure injection.
5. Full C01-C15 CLEAR matrix, especially protected/external combinations.
6. Complete SETICON/CLONEICON end-to-end CLI mutation matrix.
7. Visual Workbench comparison and Workbench launch/reboot persistence.
8. Stock 68000 runtime and physical A600 acceptance.

**Recommendation:** do not declare Phase 2 complete and do not publish a
release yet. The corrected 203 and 222 contracts are sufficiently supported to
advance into a separately approved, isolated Phase 3 hardware-acceptance plan
only after the deterministic direct-write/retry gaps above are closed or
explicitly accepted as residual risk.

## 2. Original confirmed defects

The implementation addresses the Phase 1 operation-level evidence:

- Active staged `Rename()` returned DOS 203 because archive fallback
  immediately reappeared at the destination.
- Active rollback suffered the same collision.
- APPLY could not create a session-only override.
- A verified commit followed by held-original cleanup failure returned DOS
  222 as an ordinary replacement failure.
- Temporary-directory retry could retain an obsolete collision error.
- Empty TOOL validation reported an identity-less SETICON request.

## 3. Initial baseline

- Revision: `c724101585fb2aa1ff2427da76b11a308d6297b2`.
- Worktree: clean.
- Version: 0.8.0.
- `make test`: passed before implementation.
- 68000 executable baseline built successfully.
- WinUAE identity was rechecked before native writes.

## 4. Phase 2A

### Transaction result design

Each destination now has an `IconMutationTransaction` containing:

- state;
- phase and operation;
- source and destination;
- primary, cleanup and rollback errors;
- destination verification;
- recovery and held-original paths.

States distinguish success, committed-with-cleanup-error, failed-without-
change, failed/rolled-back, failed rollback and destination-unverified.

### Error, recovery and retry behavior

- DOS errors are captured immediately at the responsible API operation.
- The first causative error is retained separately from rollback and cleanup
  errors.
- A successful temporary-name retry clears the prior collision error.
- Failed active direct writes verify whether the old destination is unchanged
  before claiming rollback.
- Recovery files and held originals are retained when needed.
- A cleanup-only failure after verified commit maps to warning return code 5.

### Semantic verification

Staged and final DiskObjects compare type, applicable stack, gadget flags,
activation, gadget type, position, dimensions, Default Tool, ToolTypes and
the loaded classic normal/selected image data. Unknown/unexposed extended
fields are not claimed. Byte equality is not required after icon.library
serialization.

### Regression results

Focused host tests cover committed cleanup warnings, rollback success,
rollback failure, destination unverified, primary/secondary errors and
post-save semantic recheck. The complete host suite produced 335 PASS markers.

## 5. Phase 2B

### Native experiments

The direct icon.library experiment wrote `C:List` to an unmaterialised and
materialised active external-link destination while the disk archive remained
unset. The archived icon was independently read after each write.

### Selected implementation

- **Persistent SAVE:** existing staged backup/rename/verify strategy retained.
- **Active APPLY/SAVE:** stage and verify first, retain a verified backup,
  then write a DiskObject at the active path and verify semantics. On failure,
  restore and verify the backup or determine that the original is unchanged.
- **Post-persistent SAVE:** recheck the active path and compare complete
  intended semantics. A matching active state avoids the redundant rename;
  a stale state uses the verified active shadow path.

Unsafe alternatives rejected:

- blind active destination rename;
- Default Tool-only success detection;
- unconditional `DeleteFile` recovery;
- direct overwrite without backup and semantic verification.

### Acceptance evidence

- APPLY: active `C:List`; persistent remained unset.
- SAVE: active and persistent `C:List`; both verified; no 203.
- Repeated APPLY/SAVE: passed.
- P222: persistent `C:List` committed and verified; cleanup DOS 222 retained;
  active protected destination remained unchanged; command outcome partial.

## 6. Phase 2C

### SETTOOL CLEAR

Supported syntax:

```text
DefIconsCLI SETTOOL TYPE=archive CLEAR
DefIconsCLI SETTOOL TYPE=archive CLEAR APPLY
DefIconsCLI SETTOOL TYPE=archive CLEAR SAVE REPLACE
```

CLEAR is an explicit null override. It is mutually exclusive with TOOL;
`TOOL=""` remains invalid. Inherited types create/update only their dedicated
child icon. DRYRUN, REPLACE, APPLY, SAVE, backup, verification and recovery
use the common mutation transaction.

### Command validation

Mutation report identity is initialized before semantic validation. Native
tests confirm invalid CLEAR+TOOL is accurately refused and empty TOOL is
reported as CHANGE DEFAULT TOOL, not CLEAR.

### CHECK

CHECK now distinguishes unset tools in its summary and reports a neutral
`Default Tool: <unset>` information finding. Configured missing paths remain
warnings; inaccessible and relative/bare paths remain unverified where the
existing probe cannot prove availability.

## 7. Phase 2D integrated regression

- Complete `make test`: exit 0; 336 PASS markers after the completion fixes.
- 68000 production build: exit 0.
- 68000 native transaction probe: exit 0.
- VS Code diagnostics: no errors.
- Native APPLY/SAVE external-link checks: passed.
- Native CLEAR parser/DRYRUN checks: passed.
- Native P222 classification: passed as committed cleanup warning plus
  genuine partial active failure.

## 8. S01-S20 comparison

The completion probe reran S01-S20 in the disposable disk-backed
external-link topology. S01-S13 passed the intended current contracts; S14-S16
and S20 established protected/partial-failure behavior; S17 failed safely;
S18 and S19 remain partially verified because their deterministic failure
preconditions were not established. The separate S20 independent-directory
reproduction verified persistent commit followed by genuine active DOS 212.
The full equivalent independent-directory S01-S20 matrix remains outstanding.
Independent-directory host coverage remains passing.

## 9. DOS error 203 disposition

**Resolved in the rerun disposable scenarios.** The active destination is no
longer vacated then populated by rename, and no corrected S01-S13 execution
produced DOS 203. Traditional-root and physical A600 confirmation remain
outstanding, so broader closure is not claimed.

## 10. DOS error 222 disposition

**Correctly classified.** The persistent icon is committed and verified while
cleanup DOS 222 and recovery state remain visible. CLI return code 5 applies
when cleanup is the only problem; a concurrent active failure remains code 10.

## 11. Source files changed

- `src/icon_mutation.h/.c`
- `src/icon_clone_amiga.h/.c`
- `src/commands.c`
- `src/main.c`
- `src/deficons_workbench.h`
- `src/deficons_check.h/.c`
- `tests/test_icon_mutation.c`
- `tests/test_check.c`
- `tests/native/test_external_link_icon_write.c`
- `tests/native/test_external_link_transaction.c`
- `Makefile`
- `README.md`
- `docs/PROJECT_STATUS.md`

## 12. Automated tests added/updated

- CLEAR DRYRUN/APPLY/SAVE.
- CLEAR+TOOL rejection and empty TOOL classification.
- Accurate invalid-request report identity.
- Transaction cleanup warning, rollback and unverified states.
- Primary/rollback error preservation.
- Full-semantic post-persistent active verification and redundant-write skip.
- Unset CHECK category/count.

## 13. Native WinUAE environment

Disposable archive:
`Workbench:DefIconsCLI-Phase2-ExternalLink-20261127`

Disposable active roots used uniquely named `RAM:` external links. Individual
test files/directories were retained. The unsafe recursive
`Delete ALL FORCE` pattern was not used.

## 14. CPU and AmigaOS compatibility

- 68000 VBCC production build passed.
- Native execution passed on AmigaOS 3.2 / 68030.
- No 68020-specific instruction or OS 3.2-only API was added to the core
  production command.
- Stock 68000 execution was not performed.

## 15. Outstanding limitations

- Complete traditional-directory S01-S20 native rerun not completed;
  external-link S01-S20 completed with S18/S19 precondition limits.
- Workbench launch/cache refresh and reboot persistence untested.
- Physical A600 not tested or contacted.
- Other filesystem handlers/link implementations are unverified.
- Representative extended image files passed raw payload comparison; formats
  outside the tested fixtures are not claimed.

## 16. Real A600 acceptance tests

After this build is separately reviewed, run the same isolated external-link
APPLY/SAVE cases on the physical A600, verify archive checksums, repeat 222,
then test CLEAR, Workbench launch and reboot persistence. Do not use installed
icons or recursive link-root cleanup.

## 17. Release blockers

No release blocker was found in the reproduced disposable 203 scenario.
Phase 2 is not yet complete because deterministic S18/S19 and post-write
recovery injection remain outstanding. Those gaps, plus native Workbench and
real-A600 acceptance, block a release claim under the requested policy.

## 18. Final build

- Executable: `build/DefIconsCLI`
- Size: 146,104 bytes.
- SHA-256:
  `10E2CB5452B52C994EA46C2311BBFF604CACABD127775A9006DE3B169CB20B10`.

## 19. Final Git status

Production sources, regression tests and documentation remain uncommitted and
available for review. The completion exercise added `test_save_matrix.c`,
native-test link dependencies and an isolated CLI test target. Generated
evidence logs are present in the working tree; tracked host test executables
were restored after validation. No commit or push was performed.

## 20. Configuration and cleanup

- No installed ENV:/ENVARC: icon was intentionally modified.
- No DefIcons recognition database or startup file was modified.
- The physical A600 was not contacted.
- WinUAE remained running at final status.
- Disposable RAM link roots and protected held originals were retained to
  avoid repeating the unsafe recursive cleanup.

## Evidence index

- `DefIconsCLI-Phase2-20261127/host-tests.log`
- `DefIconsCLI-Phase2-20261127/68000-build.log`
- `DefIconsCLI-Phase2-20261127/native-probe-build.log`
- `DefIconsCLI-Phase2-20261127/native-results.log`
- `DefIconsCLI-Phase2-Completion/native-results/`
- `DefIconsCLI-Phase2-Completion/matrix-setup.script`
- `DefIconsCLI-Phase2-Completion/matrix-run.script`

## Finding dispositions

| Finding | Disposition | Reason |
|---|---|---|
| F-001 | FIXED | External-link SAVE no longer relies on active destination vacating; reproduced native case passed. |
| F-002 | FIXED | Commit plus cleanup error has a distinct state and warning result. |
| F-003 | FIXED | Successful temp retry clears obsolete error state and host/native behavior is deterministic in production source. |
| F-004 | FIXED | SETTOOL CLEAR is explicit and mutually exclusive with TOOL. |
| F-005 | FIXED | Mutation identity is initialized before validation; native empty TOOL report is correctly labelled SETTOOL. |
| F-006 | OUTSIDE PROJECT SCOPE | Targa/TIFF behavior belongs to installed recognition rules. |
| F-007 | OUTSIDE PROJECT SCOPE | SMUS behavior belongs to installed recognition provider/database. |
| F-008 | VERIFIED EXISTING BEHAVIOUR | CHECK preserves exact native assignment resolution. |
| F-009 | DOCUMENTED | Active inspection may materialize OS-managed archive data. |
| F-010 | MITIGATED | Staged/final semantic comparison is broader; unexposed extended fields remain unclaimed. |


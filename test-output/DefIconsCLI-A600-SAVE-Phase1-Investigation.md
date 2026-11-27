# DefIconsCLI A600 SAVE Phase 1 investigation

Date: 27 November 2026

## 1. Executive summary

This was an investigation only. No production fix was implemented, committed,
or pushed.

**CONFIRMED:** DOS error 203 from the physical A600 was reproduced on WinUAE
in a new, isolated, disk-backed external-hardlink environment. The first
causative operation was `Rename()` at `icon_clone_amiga_install_icon()`
[`src/icon_clone_amiga.c:1175`](../src/icon_clone_amiga.c): after the
persistent install, the active transaction renamed the active destination to
its held-original path. The RAM external-hardlink handler immediately exposed
the archive-backed destination again at the original active name. The staged
replacement could therefore not be renamed onto that name and returned DOS
203, object already exists.

**CONFIRMED:** the destination visible through the active path already
contained the requested icon when this 203 was returned. Rollback also failed
with 203 because the archive-backed destination still occupied the name.
Consequently, the requested final state and the reported `PARTIAL` failure can
coexist.

**CONFIRMED:** this is broader than SAVE reporting. Session-only APPLY also
returned 203 and did **not** install the intended session override when the
active path was supplied by the archive. SAVE to the persistent archive made
the desired active state visible, but APPLY alone remained on the archived
content.

**CONFIRMED:** the earlier DOS 222 finding repeated in the new cross-volume
environment. Persistent replacement committed and verified, then
`DeleteFile()` of the protected held original at
[`src/icon_clone_amiga.c:1188`](../src/icon_clone_amiga.c) failed with DOS
222. The replacement existed, a separate backup existed, and the held original
remained.

The proposed post-persistent reclassification is appropriate for SAVE, but it
is not sufficient by itself. It must compare complete intended icon semantics,
must not treat Default Tool equality alone as success, and must be accompanied
by a transaction result that distinguishes committed-with-cleanup-error and
failed rollback. APPLY needs a separate correction because there is no
persistent phase to make the desired icon visible.

## 1.1 Evidence review and lock-up boundary

All 20 numbered matrix commands S01-S20 were executed. The batch produced all
expected result files and the explicit
`Phase 1 matrix script completed` marker. The later WinUAE lock-up therefore
did **not** interrupt S01-S20, the external-link experiments, P14, P15 or the
DOS 222 rerun.

For this assessment, “completed” means the command executed and produced
preserved evidence. “Passed” means the case behaved as its safety or fault
contract required. A reproduced 203 or 222 can be a passing investigation
result even though it is a failed production transaction.

| Assessment | Cases |
|---|---|
| Completed and matched the intended state/expected refusal or fault | S11, S17, S20; supplemental P14, P15 and P222 |
| Completed and reproduced a current DefIconsCLI failure | S01-S10, S12, S13, S15, S16 |
| Completed, but the requested protection/unwritable precondition was not established by the original setup | S14, S18; parts of S15/S16 |
| Completed with a partial collision harness limitation | S19 |
| Not run because the emulator locked up | None of S01-S20 |

The apparent protection cases in the original setup script used AmigaDOS
protection syntax incorrectly or protected a directory rather than the
operation's actual target. In particular:

- S14 used `Protect .../Sys -W`, but the resulting file remained replaceable.
- S15 and S16 used `+D`, which permits rather than denies deletion.
- S18 used `Protect .../Sys -W`, but FFS accepted the transaction.

Those original case executions remain valid evidence for the 203 sequence,
but they are not valid evidence for their named protection preconditions.
The separate P14, P15 and P222 runs used verified readable/delete protection
states and supply the missing evidence.

The lock-up occurred after all DefIconsCLI and external-link tests, while
restoring the workspace. The command immediately before loss of the guest was
the AmigaDOS cleanup job:

```text
Delete RAM:DefIconsCLI-A600-SAVE-Phase1-20261127-Active ALL FORCE
```

The first recursive cleanup pass returned code 20 after encountering a
read-protected fallback file in the external-link tree. The second bounded
retry produced the Software Failure:

```text
Software Failure. Press left mouse button to continue.
Error: 8100 0005
Task: 40000028
```

The exact internal DOS/library primitive used by `C:Delete` is **not known**:
there was no operation-level wrapper around that system command, and the
requester did not identify a lower-level `DeleteFile()`, `ExNext()` or other
call. It is therefore inaccurate to name a specific API as the lock-up
source.

Attribution:

- **DefIconsCLI:** not implicated in the lock-up. Its final test command and
  result files had completed; the crashing process was cleanup `C:Delete`.
- **AmigaOS external hardlinks / RAM handler:** temporally and structurally
  implicated because the crash occurred during recursive traversal of the
  disposable RAM-to-disk external link.
- **WinUAE versus AmigaOS:** not separable from the existing evidence. The
  visible Software Failure is a guest-side failure, but only an operation
  that exercises this topology on physical hardware could establish whether
  the fault is limited to WinUAE's environment.
- **Amigent:** it launched and monitored the cleanup, then lost `amigentd`.
  No evidence shows Amigent generated the guest's illegal/failing state.
- Confidence: high that recursive cleanup triggered the incident; moderate
  that external-link traversal was the decisive guest condition; low that a
  particular DOS primitive or emulator component is solely responsible.

## 2. Environment and filesystem configuration

The target was verified with `amiga_status` before writes:

| Item | Value |
|---|---|
| Name/address | `WinUAE` / `127.0.0.1` |
| OS / Workbench | AmigaOS 3.2 / 47.5 |
| Kickstart | 47.111 |
| CPU / FPU | 68030 / 68882 |
| Chip / Fast RAM | 2,080,768 / 268,435,456 bytes |
| `icon.library` | 47.5 |
| RAM handler | 47.57 |
| Disk test volume | `Workbench:` on `DH0`, 440 MB, read/write |
| Additional host-backed volume | `Work:` on `DH1`, 14 GB |
| CPU state at verification | Running |

`Info` identified `Workbench:` as `DH0`; `L:FastFileSystem` reported
`fs 47.4`. This supports an Amiga-native FastFileSystem test volume, unlike
the host-directory `Work:` volume. The exact mount entry was not independently
dumped, so the handler classification is **PARTIALLY CONFIRMED** rather than a
claim about an unseen mountlist.

The physical A600 and every fleet-wide operation remained unused.

## 3. Git revision and build information

- Revision: `ebdf8f98f1d66a50c80ce8b654de886d95185901`
- Revision summary: `update to output text`
- Production version: 0.8.0
- Diagnostic probe CPU target: 68000
- Diagnostic probe build: `vc +aos68k -c99 -cpu=68000 -O2 -size`
- Initial worktree state: only the supplied, untracked A600 investigation files
  and their report directory were present.

The trace build wrapped the existing DOS and icon calls in
[`save_trace.h`](DefIconsCLI-A600-SAVE-Phase1/save_trace.h) and linked the
unchanged production `icon_mutation.c`, `icon_clone.c`, resolver objects and
an instrumented build of `icon_clone_amiga.c`. It did not replace the
transaction algorithm. Temporary production instrumentation was removed
immediately after creating the diagnostic object.

The trace captured immediate `IoErr()` values, restored them after logging,
and records operation sequence, phase, function, instrumented source line,
paths, return value and classification. Instrumented lines are four lines
later than current source because the diagnostic include was inserted at
compile time; the current production line numbers below use the unmodified
source.

## 4. Disposable test environment setup

The disk archive was created at:

```text
Workbench:DefIconsCLI-A600-SAVE-Phase1-20261127/Archive
```

The active root was created with the same external-hardlink mechanism used by
the installed startup configuration:

```text
MakeLink RAM:DefIconsCLI-A600-SAVE-Phase1-20261127-Active
         TO Workbench:DefIconsCLI-A600-SAVE-Phase1-20261127/Archive FORCE
```

`MakeLink` returned 0. Both roots listed the same archive-created `Sys`
directory, and the active root was physically on `RAM Disk:` while its
fallback was on `Workbench:`.

All fixtures, programs, cases and evidence used only the uniquely named
workspace. No temporary assign changed or replaced `ENV:`, `ENVARC:`, `SYS:`
or a system assignment.

Three distinguishable icon states were prepared from a classic OS 1.3
fixture:

| Version | Default Tool |
|---|---|
| A | `C:Dir` |
| B | `C:List` |
| C | unset |

A separate ColorIcons/GlowIcon-style fixture was used as an unrelated
metadata state for S07. Existing icon semantics checks from the native
format harness cover type, stack, flags, position, dimensions, Tool Types and
classic image data; source state B was copied through the production installer.

## 5. Comparison with the physical A600 environment

The physical report described `ENV:` as `RAM:ENV` linked with:

```text
MakeLink RAM:ENV to ENVARC: FORCE
```

and `ENVARC:` as `Workbench:Prefs/Env-Archive`.

This investigation reproduced that essential topology on the same AmigaOS
3.2 RAM external-link mechanism, using an isolated `Workbench:` archive.
It did not use the installed environment and did not depend on its contents.

The WinUAE RAM and disk handlers produced the same 203 sequence as the A600
report and the same externally visible result: persistent and active reads
showed the requested icon even though the active rename failed.

## 6. External-hardlink behavioural findings

Controlled, plain-file evidence is in
[`native-results/link-ops.log`](DefIconsCLI-A600-SAVE-Phase1/native-results/link-ops.log).

| Observation | Evidence | Classification |
|---|---|---|
| An archive file is available on demand through the active root | `A-ARCHIVED` read through RAM path | **CONFIRMED** |
| Replacing an unaccessed archive file before first access exposes the replacement | Active `C.txt` returned `C-NEW` | **CONFIRMED** |
| Replacing an accessed/materialised archive file does not overwrite its existing active copy | Active `D.txt` remained `D-OLD`; archive became `D-NEW` | **CONFIRMED** |
| A materialised active file can differ from the archive file with the same name | Active `E.txt` was `E-ACTIVE`; archive remained `E-ARCHIVE` | **CONFIRMED** |
| Renaming a materialised active file can cause the archive fallback to reappear at the old active name | Renamed local copy and original active path both contained `F-ARCHIVE`; archived file remained | **CONFIRMED** |
| Deleting a materialised active file can leave an active-side absence while the archive survives | Active `G.txt` became not found; archive still returned `G-ARCHIVE` | **CONFIRMED** |
| Renaming a staged active file over an archive-supplied destination fails with object-exists | `H-stage.txt` -> `H.txt` printed error 203 | **CONFIRMED** |
| A temporary directory created in the active tree need not exist in the archive | RAM `I-temp` listed; archive `I-temp` did not exist | **CONFIRMED** |

Lock evidence adds three important facts:

1. The active and disk file locks were not `LOCK_SAME`; trace calls returned
   `-1` (`LOCK_DIFFERENT`).
2. Calling `Lock()` on the active external-link path made the archive-backed
   object visible. That probe can therefore be state-changing at the
   filesystem level even though it is not an explicit DefIconsCLI write.
3. `SameLock()` is useful for true aliases, but it did not identify a
   materialised/demand-supplied active path as the persistent file. The
   production planner cannot infer “this active view is already supplied by
   the archive” from SameLock alone.

## 7. Complete SAVE test matrix

Detailed operation traces are under
[`native-results/`](DefIconsCLI-A600-SAVE-Phase1/native-results).

| Case | Initial condition / action | Result | Final state | Classification |
|---|---|---|---|---|
| S01 | Neither destination existed; SAVE B | Persistent B committed; active rename 203/rollback 203 | Both B; active backup and held original retained | **CONFIRMED** |
| S02 | Archive A existed and active was not probed before transaction; SAVE B | Persistent B committed; first active staged rename 203 | Both B | **CONFIRMED** |
| S03 | Archive A was materialised by a prior DRYRUN read; SAVE B | Same 203 after persistent commit | Both B | **CONFIRMED** |
| S04 | Only active A existed initially; SAVE B | Persistent B created, then active staged rename 203 | Both B | **CONFIRMED** |
| S05 | Both A, identical metadata; SAVE A | Persistent replacement succeeded; active 203 | Both A | **CONFIRMED** |
| S06 | Archive A, active B; SAVE B | Persistent replacement succeeded; active 203 | Both B | **CONFIRMED** |
| S07 | Archive A, active unrelated ColorIcon state; SAVE B | Persistent B committed; active 203 | Both B, including source B metadata | **CONFIRMED** |
| S08 | Existing A replaced by B | Same 203 | Both B | **CONFIRMED** |
| S09 | Five identical B saves | All five persistent commits followed by active 203 | Both B after every case | **CONFIRMED** |
| S10 | Four B/A/B/A saves | Every persistent commit followed by active 203 | Alternating desired state visible in both scopes | **CONFIRMED** |
| S11 | Existing destination, SAVE B without REPLACE | Planner refused before writes, DOS 0 in report | Original A unchanged | **CONFIRMED** |
| S12 | APPLY B while archive A supplied active | Active staged rename 203/rollback 203; no persistent write | Active remained A, intended B not installed | **CONFIRMED** |
| S13 | APPLY B, then SAVE B | APPLY failed and left A; SAVE created B persistently, then active 203 | Final active B archive-supplied | **CONFIRMED** |
| S14 | Intended: protected archive destination; actual: archive directory made write-protected with `-W` | Transaction still wrote; active rename returned 203 | Both B | **INCOMPLETE PRECONDITION**; protected-read case covered separately by P14 |
| S15 | Intended: protected active destination; actual: original `+D` setup permitted deletion | Persistent B committed; active staged rename and rollback returned 203 | Active B visible from archive | **203 CONFIRMED**, protection objective covered separately by P15 |
| S16 | Intended: protected persistent held original; actual: original `+D` setup permitted deletion | Persistent and active 203 sequence; no 222 from this case | Both B | **INCOMPLETE PRECONDITION**; DOS 222 covered separately by P222 |
| S17 | Missing destination directory | Inspection failed DOS 205 before writes | No change | **CONFIRMED** |
| S18 | Intended unwritable archive; actual `-W` did not block the operation | Persistent B was created; active 203 reproduced | Both B; genuine unwritable-path failure absent | **INCOMPLETE PRECONDITION** |
| S19 | Nearby temporary-name collision helper plus normal install | Persistent install succeeded; active operation returned destination rename 203 | Requested B visible; retained backup/temp state | **COMPLETED**, but helper summary did not retain operation-level collision proof; natural collisions are proved in S02/S09 traces |
| S20 | Persistent succeeds, active target is an independent directory | Persistent B committed; active backup open failed DOS 212 | Persistent B committed; active path remained an invalid directory | **CONFIRMED** genuine partial SAVE |

Supplemental protection evidence:

| Probe | Result | Classification |
|---|---|---|
| P14 — read-protected archive file | Active linked inspection failed immediately with DOS 224; no persistent or active write occurred | **PASS** for safe refusal |
| P15 — delete-protected materialised active icon | Persistent B committed, then active stage rename and rollback returned 203 as the archive reappeared | **PASS** for reproducing 203 under genuine delete protection |
| P222 — delete-protected persistent held original | Persistent replacement and verification succeeded; held-original `DeleteFile()` returned DOS 222 | **PASS** for committed-with-cleanup-error reproduction |

The matrix was run through the existing production transaction functions in
the diagnostic harness, not through the full CLI parser/output path. Host
tests cover CLI/report mapping, and the earlier physical A600 run supplied
real CLI return code 10 evidence. Full native CLI S01-S20 return-code mapping
remains outside this saved matrix evidence and may be deferred.

## 8. Operation-level diagnostic evidence

The smallest traced SAVE sequence, from S02, was:

```text
[044] CreateDir(...) persistent stage
[046] PutIconTagList(...) succeeded
[049] CreateDir(...) backup-name collision 203
[051] CreateDir(...) retry succeeded
[102] Rename(persistent destination -> held original) succeeded
[103] Rename(persistent staged icon -> destination) succeeded
[104] GetDiskObject(persistent destination) verified
[105] DeleteFile(persistent held original) succeeded
[108] Lock(active destination) succeeded
[112] PutIconTagList(active staged icon) succeeded
[170] Rename(active destination -> held original) succeeded
[171] Rename(active staged icon -> destination) failed, DOS 203
[172] Rename(active held original -> destination) failed, DOS 203
```

The corresponding current production locations are:

- staged write: `icon_clone_amiga_install_icon()`
  [`src/icon_clone_amiga.c:1128`](../src/icon_clone_amiga.c)
- destination-to-held rename:
  [`src/icon_clone_amiga.c:1167`](../src/icon_clone_amiga.c)
- **failing staged destination rename:**
  [`src/icon_clone_amiga.c:1175`](../src/icon_clone_amiga.c)
- final verification:
  [`src/icon_clone_amiga.c:1178`](../src/icon_clone_amiga.c), not reached
- **failing rollback rename:**
  [`src/icon_clone_amiga.c:1214`](../src/icon_clone_amiga.c)
- held-original deletion:
  [`src/icon_clone_amiga.c:1188`](../src/icon_clone_amiga.c)

Temporary-name collision 203 values were distinct expected conditions:
`create_temp_directory()` retried to the next name. They were not the
reported active result. This separates the stale/collision hypothesis from
the reproduced error.

## 9. DOS error 203 reproduction status

**REPRODUCED — CONFIRMED.**

First failing operation:

```text
API:       Rename()
Function:  icon_clone_amiga_install_icon()
Current:   src/icon_clone_amiga.c:1175
Source:    RAM external-link .../new.info
Target:    RAM external-link .../def_probe.info
Return:    FALSE
IoErr:     203 (object already exists)
```

The error is genuine. It is not a stale value after a successful operation.
The collision is caused by the archive-backed external-link object appearing
at the destination immediately after the active destination is renamed away.

The smallest reproducible sequence is:

1. Link a RAM directory to a disk archive with `MakeLink ... FORCE`.
2. Put an icon in the archive and save a different persistent icon.
3. Start the active replacement.
4. Rename the active archive-supplied destination to held original.
5. Attempt to rename the staged active icon to the vacated name.
6. The RAM handler exposes the updated archive icon at that name.
7. `Rename(stage, destination)` fails with 203.
8. Rollback to that name fails with 203 for the same reason.

The result was reproduced across S01-S10, session-only S12/S13, and the
protected-active case P15. Final read-back repeatedly showed the requested
Default Tool in both scopes.

## 10. Exact failing API and source-code location

The primary defect is the assumption that successfully renaming the active
destination to held original leaves the destination name vacant. That
assumption is invalid for an external link with an archive fallback.

Relevant code excerpt:

```c
if (!Rename(destination_path, held_original))
    goto cleanup;

if (!Rename(stage_file, destination_path))
    goto rollback;
```

The second `Rename()` is the confirmed 203 origin. The rollback `Rename()`
then repeats the collision.

`icon_mutation_run()` writes persistent first at
[`src/icon_mutation.c:651`](../src/icon_mutation.c), reuses the previously
classified paths, and starts the active installer at
[`src/icon_mutation.c:677`](../src/icon_mutation.c). It maps the active error
to `PARTIAL` at
[`src/icon_mutation.c:689`](../src/icon_mutation.c).

## 11. DOS error 222 findings

**CONFIRMED** in a cross-volume P222 rerun:

```text
API=DeleteFile RC=0 IOERR=222
src/icon_clone_amiga.c:1188
```

Trace:
`native-results/P222-trace.log`

The sequence was:

1. Backup copy succeeded.
2. Existing persistent destination was renamed to held original.
3. New persistent icon was renamed to the destination.
4. Final Default Tool verification succeeded.
5. Deletion of the delete-protected held original failed with 222.
6. `icon_mutation_run()` returned `ERROR`; its active phase did not run.
7. The replacement destination contained the intended Default Tool.
8. A separate backup remained.
9. The held protected original remained in the staging directory.
10. In the same P222 fixture, an independently materialised active icon still
    contained the pre-save Default Tool.

The implementation therefore cannot represent the truthful outcomes:

- committed and verified with no cleanup error;
- committed and verified with cleanup error;
- failed before commit;
- rolled back successfully;
- rollback failed;
- persistent committed while active still stale.

## 12. Confirmed implementation defects

### F-001 — Active destination disappearance assumption is invalid

- Severity: Critical
- Confidence: High
- Evidence: `S01`-`S10`, `S12`, `S13`, `P15`
- Source: `icon_clone_amiga_install_icon()`,
  [`src/icon_clone_amiga.c:1167`](../src/icon_clone_amiga.c) and
  [`src/icon_clone_amiga.c:1175`](../src/icon_clone_amiga.c)
- Expected: Replace one coherent active destination, or recognise that the
  desired active result is already archive-supplied.
- Actual: A fallback destination reappeared and both stage rename and rollback
  returned 203.
- Recommended correction: Reclassify the active view after persistent commit,
  compare complete intended icon semantics, and use an active-link-aware
  replacement mechanism when an independent session override is actually
  required. Do not assume a renamed-away name remains vacant.

### F-002 — Committed cleanup failure is reported as transaction failure

- Severity: High
- Confidence: High
- Evidence: `P222.log`, `P222-trace.log`
- Source: [`src/icon_clone_amiga.c:1188`](../src/icon_clone_amiga.c)
- Expected: Distinguish committed/verified cleanup failure from failed commit.
- Actual: Low-level install and mutation return failure although the requested
  replacement is readable and verified.
- Recommended correction: Add committed-with-cleanup-error and rollback
  outcome states; retain primary and cleanup errors and recovery paths.

### F-003 — Active APPLY cannot override an archive-supplied icon

- Severity: High
- Confidence: High
- Evidence: `S12.log`
- Source: same active rename sequence as F-001
- Expected: Session-only override must remain in RAM without changing archive.
- Actual: Active A reappeared from archive and the requested B override did
  not install; APPLY reported error 203.
- Recommended correction: Phase 2 must test RAM external-link materialisation
  and shadow-file operations before choosing an implementation. Persistent
  read-back cannot solve an active-only request.

### F-004 — Failed rollback leaves recovery state without a truthful result

- Severity: High
- Confidence: High
- Evidence: S02 trace sequence 171-172, active backup and held-original stage
- Source: [`src/icon_clone_amiga.c:1214`](../src/icon_clone_amiga.c)
- Expected: Preserve and explicitly report the held original, failed rollback
  and currently visible destination.
- Actual: Report contains a failed active status and backup path, but the
  visible active B came from archive while the moved original remained held.
- Recommended correction: Record final visible state plus held-original and
  backup status; do not call a fallback-visible result a successful rollback.

### F-005 — Temporary-name retry retains a collision as local error until
another operation clears it

- Severity: Medium
- Confidence: Medium; **not the 203 cause in this run**
- Evidence: trace around `create_temp_directory()`
  [`src/icon_clone_amiga.c:628`](../src/icon_clone_amiga.c)
- Expected: A successful retry establishes a successful create result.
- Actual: `error_code_out` is assigned on a collision and not cleared on the
  later success; subsequent copy/verify operations usually clear it, but a
  path with no intervening clear can expose stale 203.
- Recommended correction: Clear the value on a successful retry and assign
  the final attempt result explicitly.

## 13. Unconfirmed hypotheses and resolved questions

- Demand-loaded destination appearance: **PARTIALLY/HYPOTHESIS RESOLVED
  TO CONFIRMED**. It caused 203 and is now reproduced.
- Rename destination collision: **CONFIRMED** as the 203 origin.
- Temporary-directory collision: **CONFIRMED as occurring**, **NOT REPRODUCED
  as the reported primary error**.
- Stale `error_code_out`: **HYPOTHESIS** remains valid as a separate latent
  issue, not the A600 203.
- Incorrect pre-write destination classification: pre-write classification
  was complete for the moment it ran, but became stale after the persistent
  write. **CONFIRMED**.
- SameLock changed after persistent write: SameLock alone did not provide a
  complete identity model. The relevant destination reappearance was visible
  by lock/read, not a stable same-object relation. **PARTIALLY CONFIRMED**.
- Filesystem-handler difference: the required behavior was reproduced on the
  WinUAE RAM handler plus `Workbench:` FFS. `Work:` host-directory handler
  behaviour was not required to reproduce it and was not tested.
- A600-only defect: **REJECTED** for the practical 203 sequence. The
  sequence was reproduced on WinUAE.

## 14. Evaluation of proposed transaction-model corrections

The earlier proposal to re-evaluate active and persistent identity after the
persistent write remains appropriate:

- It prevents a redundant active replacement when the active view already
  resolves to the newly saved archive state.
- It does not require assuming that pre-write `SameLock()` classification
  remains valid.

It requires these qualifications:

1. SameLock is not sufficient. Materialised active and archive files returned
   different object locks even when the active path could have been supplied
   by the external link.
2. Locking/probing an active path may itself materialise or hide state.
3. Reclassification and verification must happen after the persistent commit.
4. Default Tool equality alone is insufficient. Icon type, stack, position,
   Tool Types, images and extended data must match the intended icon semantics.
5. A matching active path may still be independently materialised. It should
   be classified by complete content comparison, not by a name or lock alone.
6. A session-only intentional change must not be mistaken for failure merely
   because it is independently materialised; semantic comparison must compare
   it with the operation's intended state.
7. Unconditional success from read-back is unsafe. P222 proved a
   committed destination can coexist with cleanup failure, while S20 proved a
   persistent commit can coexist with a genuinely unusable active target.
8. APPLY requires an independent active-link strategy; post-persistent
   reclassification cannot help because APPLY does not write persistent.

## 15. Recommended production changes

Phase 2 should be separate and not inferred from this investigation.

### Changes safe to proceed with now

1. Clear `create_temp_directory()`'s stale error value on successful retry.
   This is operation-local, preserves transaction behavior and addresses
   F-005.
2. Add primary-error, cleanup-error, commit, verification and rollback fields
   to the internal result/report path. This is diagnostic correctness; a
   successful commit must no longer be represented as indistinguishable from
   a failed commit.
3. Add a complete icon-semantic comparator for post-write verification.
   It must include tool-independent metadata, Tool Types, position, stack,
   image representations and, where supported, extended image payloads.
4. For SAVE only, add a conservative post-persistent active recheck. Skip the
   second rename transaction only when the active view matches **all**
   intended semantics and no genuine active-side cleanup or rollback state is
   outstanding. Otherwise retain explicit failure/partial reporting.
5. Add fault-injection tests for stage/backup rename, final rename,
   verification, protected held-original cleanup, rollback and temp-name
   collisions before changing production transaction control flow.

### Changes requiring further investigation

1. Active-only APPLY under an external link. A safe way to materialise a RAM
   shadow while preserving the archive requires native experimentation after
   patching; the post-persistent recheck cannot solve APPLY.
2. Replacement of an independently materialised but stale active icon. The
   evidence does not yet prove a remove/create sequence or another shadowing
   mechanism is safe when the external archive can reappear.
3. Rollback policy after the active name has reappeared from archive. The
   desired final data may be visible while the old materialised copy is held;
   blindly restoring that old copy would undo a successful SAVE.
4. Return-code policy for committed-with-cleanup-error. The report must be
   truthful, but whether the CLI returns 0, warning 5 or error 10 needs a
   documented compatibility decision.

### Proposed implementation sequence

The concrete Phase 2 sequence is:

1. Add a transaction outcome structure with:
   - staged/verification result;
   - committed state;
   - cleanup result;
   - rollback result;
   - first causative and subsequent cleanup errors;
   - final visible active/persistent semantic verification;
   - backup and held-original paths.
2. After a successful persistent SAVE, re-inspect the active view and compare
   complete intended semantics before starting a redundant rename transaction.
3. Add an active external-link-aware install path that safely materialises a
   requested session-only override even when the external archive reappears.
4. Never use Default Tool equality alone to skip replacement.
5. Clear stale temporary-create error state on successful retries.
6. Preserve both primary 203/rollback failure and cleanup result instead of
   overwriting one with the other.
7. Map `main.c` return codes from the richer transaction result:
   committed/verified with cleanup warning must not be indistinguishable from
   no commit or a stale active destination.
8. Ensure rollback failure is visible and its retained path is actionable.

### Risks associated with the proposed corrections

- A probe using `Lock()`, `GetDiskObject()` or NameFromLock can itself
  materialise an external-link object. Reclassification must have bounded
  side effects and must not silently replace an intentional session copy.
- Comparing only Default Tool strings can hide changed icon graphics,
  Tool Types, position, stack or extended data.
- Treating “desired data is readable” as unconditional success can conceal a
  protected held original, failed rollback or pending cleanup.
- A SAVE recheck that skips active work too early can mask an independently
  stale active copy. The skip condition must require a complete semantic
  match and an understood archive-supplied relationship.
- An APPLY fix based on direct deletion may make the archive reappear and
  recreate the 203 collision; an unconditional write-to-active path can
  instead overwrite or materialise the wrong state.
- Recursive cleanup of the disposable external-link root was itself unsafe in
  this WinUAE run. Future native regression scripts must delete known
  children and never recursively traverse the linked RAM root.

## 16. Recommended automated regression tests

1. Dynamic external-link model: persistent write creates or replaces the
   archive-backed object before the active operation starts.
2. Assert the S02 203 sequence at `Rename(stage, destination)` before the fix
   and a single coherent transaction outcome after it.
3. APPLY B against archive A; assert B becomes independently materialised
   while archive remains A.
4. SAVE B after APPLY B; assert both semantic copies agree.
5. Save where persistent and active semantic content already match; compare all
   icon metadata, not just Default Tool.
6. Held-original delete 222: assert committed-new, protected-original retained,
   separate backup retained, and cleanup-failure status.
7. Inject stage rename 203 independently of an archive fallback and assert
   rollback/commit state remains distinguishable.
8. Force stage-name collision and assert successful retry reports DOS 0.
9. Repeat same-value and alternating-value saves five times.
10. Assert no extra stage/held directories remain for genuine success while
    failed rollback preserves only actionable evidence.
11. Add a cleanup guard: after reboot or disconnect, never run recursive
    `Delete ALL FORCE` on a RAM external-link root.

## 16.1 Outstanding or deferrable tests

The following items do not invalidate the reproduced 203/222 findings:

- Re-run no operation from Phase 1 until a patch and a safer cleanup harness
  exist. The crash-triggering recursive delete must not be repeated.
- Defer full native CLI S01-S20 return-code capture until after the
  post-persistent result model is patched.
- Rework S18 with a verified protected or genuinely invalid destination,
  rather than relying on a `Protect -W` directory bit that FFS did not
  enforce for this setup.
- Keep the S19 full 32-name-exhaustion case as a host/fault-injection test;
  operation-level evidence should be deterministic rather than timing-based.
- Defer host-directory (`Work:`) handler comparison and physical-A600
  validation until the patched cleanup and shadow strategy are ready.
- Defer Workbench refresh/reboot persistence and real Default Tool launch
  until the core APPLY/SAVE result is verified in a disposable fixture.

## 17. Remaining real-hardware verification requirements

1. Run the Phase 2 implementation on the physical A600 with an isolated
   disposable RAM-to-disk pair.
2. Capture `SameLock()`, resolved path, full icon semantics and Workbench state
   before and after persistent commit.
3. Verify reboot persistence and Workbench cache/refresh behaviour.
4. Verify active-only APPLY survives only until reboot as intended.
5. Repeat protected-original 222 and confirm cleanup guidance against the
   A600's filesystem.
6. Verify the actual installed A600 use case, including default-tool launch,
   only after the disposable phase passes.

## 18. Configuration restoration and final Git status

Before cleanup, installed environment verification showed:

- `ENV:Sys` again had its original six entries.
- `ENVARC:Sys/def_archive.info` remained 822 bytes.
- Active and persistent `DefIcons.prefs` were both 2,752 bytes.
- Both database SHA-256 values were
  `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.

The complete host `make test` run exited 0. The captured output is
[`host-tests.log`](DefIconsCLI-A600-SAVE-Phase1/host-tests.log).

The investigation data and final restoration are complete, with one recorded
cleanup incident.
The first cleanup attempt used exact-path `Delete ... ALL FORCE` against the
RAM external-hardlink root. That command caused a Software Failure requester:

```text
Software Failure. Press left mouse button to continue.
Error: 8100 0005 Task: 40000028
```

Amigent then stopped answering, and a direct WinUAE emulator status showed
`execution=running`, `debugger_stopped=false`. The user subsequently confirmed
that the emulator had actually locked up and restarted it. After identity
revalidation, the reboot had cleared the RAM link automatically. The remaining
disk children were removed one at a time, and both exact test-root paths then
returned object not found. This was a cleanup tooling incident, not a
DefIconsCLI test result.

No production source modification remains; the preserved diagnostic evidence
is under this report's test-output directory. No temporary logical assignment
was created. Final WinUAE status identified the same target and showed it
running. Final `Assign` output and the original ENV/ENVARC contents were
unchanged.

## Evidence index

- [Trace wrapper](DefIconsCLI-A600-SAVE-Phase1/save_trace.h)
- [Native matrix driver](DefIconsCLI-A600-SAVE-Phase1/save_matrix_probe.c)
- [Fixture setup script](DefIconsCLI-A600-SAVE-Phase1/phase1-setup.script)
- [Matrix script](DefIconsCLI-A600-SAVE-Phase1/phase1-matrix.script)
- [Link-behaviour script](DefIconsCLI-A600-SAVE-Phase1/link-ops.script)
- [Native results](DefIconsCLI-A600-SAVE-Phase1/native-results/)
- [Host tests](DefIconsCLI-A600-SAVE-Phase1/host-tests.log)

**Phase 2 implementation was not started.**

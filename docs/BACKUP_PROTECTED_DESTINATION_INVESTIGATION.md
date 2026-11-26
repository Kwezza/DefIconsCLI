# BACKUP protected-destination investigation

Investigation date: 26 November 2026

## 1. Executive summary

BACKUP can currently create an absent installed DefIcons preferences file.
This is confirmed both by production source inspection and by a disposable
host reproduction using the production `deficons_backup_run` implementation
and the existing host DOS abstraction.

Given a valid, physically distinct source, an accessible and writable
`ENV:` assignment, and no existing `ENV:deficons.prefs`, the conceptual
command:

```text
DefIconsCLI BACKUP FILE=ENV:deficons.prefs DATABASE=RAM:source.prefs
```

or the equivalent with `ENVARC:` as the destination can pass BACKUP
destination validation. BACKUP then stages the database, verifies the staged
bytes, renames the staged file to the protected logical destination, and
verifies the new file. The successful host probe created and verified a
2,752-byte `ENV:deficons.prefs`.

The exact weakness is in `check_backup_destination` in
`src/deficons_backup_amiga.c`. BACKUP locks the complete destination and each
complete protected path, then compares those file locks with `SameLock`. It
does not compare the destination parent with the protected parent, and it
does not compare filenames. If the destination file is absent, the complete
destination lock fails, leaving no object for `SameLock` to compare.

IMPORT and DELETE use a shared `check_output_path` in
`src/deficons_import_amiga.c`. That implementation already:

- refuses logical `ENV:` and `ENVARC:` destinations case-insensitively;
- distinguishes a missing output from an inaccessible output;
- requires an accessible output parent;
- compares parent-directory locks for absent destinations;
- rejects any direct output in an ENV or ENVARC physical parent;
- rejects the protected filename in the physical SYS archive parent; and
- therefore protects an absent installed preferences destination.

This investigation did not find the same absent-file weakness in IMPORT or
DELETE. It did identify handler- and filesystem-dependent limitations common
to lock-based physical identity checks, and it found that the IMPORT/DELETE
helper is static and cannot currently be reused by BACKUP.

The recommended approach is a combined policy: retain create-only and source
alias checks, add case-insensitive logical protection for `ENV:` and
`ENVARC:`, compare destination and protected parent locks, compare filenames
for fixed installed files, and extract the common result into a small shared
Amiga output-protection module if that can be done without changing RESTORE.
RESTORE must remain outside the protection policy because it deliberately
creates or replaces installed preferences.

No production source or existing test implementation was changed by this
investigation. No installed preferences or native Amiga target was accessed.

## 2. Existing BACKUP safety contract

The established contract is:

1. Read and validate the selected recognition database.
2. Create a new recovery copy; never overwrite an existing destination.
3. Refuse a destination alias of the selected source.
4. Leave the selected source unchanged.
5. Do not install or modify installed DefIcons recognition preferences.
6. Stage and verify the output before committing it.
7. Verify the final path and remove an unverified final output or staging
   artifact when cleanup succeeds.

BACKUP and RESTORE differ intentionally. BACKUP produces an absent recovery
file. RESTORE is the authorized operation that can create or replace an
explicit installed path and, without `DATABASE`, the ENV/ENVARC installed
destinations.

## 3. Production code execution trace

### 3.1 Argument dispatch

`deficons_backup_validate_args` in `src/deficons_backup_args.c` checks that
FILE is present and nonempty, DATABASE is nonempty when supplied, and keywords
are not duplicated. It does not classify the destination path.

`main` validates the command and dispatches BACKUP directly to
`deficons_backup_run(file_path_text, database_path_text)` in `src/main.c`.
BACKUP failure maps to CLI return code 10; out-of-memory maps to the project's
failure status.

### 3.2 Source selection

`deficons_backup_run` starts at
`src/deficons_backup_amiga.c:645`. It calls `deficons_database_search` in
`src/deficons_database.c` with:

1. the explicit database, if supplied; otherwise
2. `ENV:deficons.prefs`;
3. `ENVARC:deficons.prefs`; and
4. `SYS:Prefs/Env-Archive/deficons.prefs`.

The selected source is opened and read into a bounded 64 KiB buffer by
`read_input`. The search accepts only the project DOS missing-object errors as
reasons to continue to the next fallback. Other read errors stop the search.

### 3.3 Destination validation

`check_backup_destination` starts at
`src/deficons_backup_amiga.c:577` and executes in this order:

1. `Lock(backup, ACCESS_READ)`.
   - Success: reject as an existing destination.
   - Failure: inspect `IoErr()`.
2. Accept only `ERROR_OBJECT_NOT_FOUND` or `ERROR_DIR_NOT_FOUND` as an absent
   destination. Other errors produce `cannot inspect backup destination`.
3. Split the destination into a parent and filename.
4. Lock the parent. A failed lock produces `cannot access backup directory`
   and aborts.
5. Compare the destination to the selected source:
   - `same_lock_paths` compares complete-file locks;
   - `same_physical_path` at line 257 compares parent locks and final names,
     with ASCII case-insensitive filename matching.
6. For each protected path, call only `same_lock_paths`:
   - `ENV:deficons.prefs`;
   - `ENVARC:deficons.prefs`;
   - `SYS:Prefs/Env-Archive/deficons.prefs`.

No validation is performed by comparing logical strings, and no parent lock
or filename is considered for these three protected paths.

### 3.4 Staging and installation

After destination validation, `deficons_backup_run` parses the selected
source. It:

1. creates a private `DBK...` directory beside the destination;
2. writes `backup.prefs` in that directory;
3. flushes and closes it;
4. reads and compares it with the source bytes;
5. renames it to the requested final path; and
6. reads and compares the committed file.

The final `Rename` is the operation that creates the absent destination.
The temporary and final verification logic does not reclassify the path and
does not protect an installed location.

## 4. Exact cause of the protection weakness

`SameLock` compares two successfully locked DOS objects. The current BACKUP
protected-file loop has no representation for an absent file:

```text
Lock(proposed destination)       -> fails because destination is absent
Lock(protected installed file)   -> succeeds only if that file exists
SameLock                         -> cannot be called on the absent object
```

The helper returns false when either lock fails. This is valid for existing
object alias detection, but insufficient for create-only destination policy.
Destination absence is required and already established before the protected
loop. Consequently, in the decisive scenario the loop has the same state for
every protected name: no destination lock to compare.

The source-alias branch does not have this weakness for a missing destination
whose parent is accessible because it additionally calls
`same_physical_path`. BACKUP's protected-location branch uses only
`same_lock_paths`.

## 5. Confirmation and evidence class

### Confirmed by source inspection

An absent `ENV:deficons.prefs` destination:

1. produces a missing-file error from the initial `Lock`;
2. passes the accessible-parent check;
3. does not alias the distinct source; and
4. cannot match a protected file through `same_lock_paths`.

The same reasoning applies to absent ENVARC and absent SYS archive files when
their destination parents are accessible.

### Confirmed by host reproduction

A disposable one-shot harness linked:

- `src/deficons_backup_amiga.c`;
- `src/deficons_database.c`;
- `src/deficons_parser.c`; and
- `tests/host_dos/host_dos_backend.c`.

The host backend configured an existing writable ENV root with no
`deficons.prefs` file. The harness passed the repository's valid database as
an explicit, distinct source and called:

```text
deficons_backup_run("ENV:deficons.prefs", source)
```

Observed result:

- return status: `DEFICONS_BACKUP_OK`;
- final file created;
- 124 parsed types;
- 2,752 bytes copied;
- staged and final verification: passed.

The probe used an isolated session directory, did not touch repository test
fixtures, and did not use a native Amiga target. It verifies the production
control flow and the host abstraction's missing-object behavior. It does not
claim native coverage of handler-specific aliases or all Amiga filesystems.

## 6. Comparison with IMPORT and DELETE

### 6.1 Shared output protection

IMPORT and DELETE both call the static `check_output_path` at
`src/deficons_import_amiga.c:238`.

Before that call, each command reads and validates its source and prepares an
offline result. DELETE passes no INI definition path; IMPORT passes its INI
definition so input/output aliases can be rejected.

For output validation:

1. logical paths beginning with `ENV:` or `ENVARC:` are rejected with an
   ASCII case-insensitive prefix test, including differently cased forms;
2. the output is split into a parent and filename;
3. an existing output is rejected, with a distinct message for source or INI
   aliases;
4. non-missing lock errors are rejected rather than treated as absence;
5. the output parent must lock successfully; and
6. for each installed path, its parent is compared with `SameLock`:
   - ENV parent: every direct output filename is protected;
   - ENVARC parent: every direct output filename is protected;
   - SYS archive parent: only `deficons.prefs`, case-insensitively, is
     protected.

Because the parent check does not require the installed file itself to exist,
the helper correctly rejects absent installed preferences at the direct
parent locations.

### 6.2 Policy differences

IMPORT and DELETE currently reject *all* direct logical or physically resolved
outputs in ENV and ENVARC, not only `deficons.prefs`. That policy also applies
to a separately named backup-like file. A separately named file in
`SYS:Prefs/Env-Archive` is not rejected unless it has the protected database
filename.

BACKUP currently does not implement that broad ENV/ENVARC policy. Whether to
make BACKUP exactly match IMPORT/DELETE requires approval, but it is the
consistent recommended behavior unless separately named environment backups
are an intentional supported use case.

### 6.3 Shared limitations

The IMPORT/DELETE mechanism still depends on DOS identity:

- It locks only the immediate output parent and protected parent. A filename
  reached through another assignment is caught when that assignment maps to
  the same directory.
- A nested assignment or filesystem link is caught only to the extent that
  its immediate parent locks compare equal to a protected parent.
- `SameLock` behavior is supplied by the handler/filesystem. A custom
  environment handler or unusual link implementation may not expose aliases
  in the same way as ordinary directories.
- The helper does not call `NameFromLock`, so it does not canonicalize or
  compare a resolved pathname string. This is appropriate for not trusting
  path strings as identity, but leaves filesystem-supported relationship
  discovery to `SameLock`.
- The host backend compares resolved path strings rather than native Amiga
  lock identities. It is adequate for deterministic control-flow testing,
  not proof of native link behavior.

No other production database-writing command was found with the BACKUP
absent-file flaw. RESTORE is intentionally authorized to create these files.
The historical JSON merge utility is not linked into the current production
executable and has its own historical protection path.

## 7. Protected locations and aliases

### 7.1 Established logical policy

The current offline-editing policy protects:

```text
ENV:DefIcons.prefs
ENVARC:DefIcons.prefs
SYS:Prefs/Env-Archive/DefIcons.prefs
```

For IMPORT and DELETE, it is broader for the first two assignments: all
logical and directly physically resolved outputs in their roots are refused.
The `deficons.prefs` spelling is ASCII case-insensitive.

### 7.2 String spelling and physical identity

- Different filename capitalization is handled for parent/name comparison
  by `name_equal`; direct ENV/ENVARC prefix matching is also
  case-insensitive.
- A physical volume path or alternative assignment resolving to the same
  immediate parent can be detected by `SameLock`.
- Multiple textual paths to the same locked parent do not need identical path
  strings.
- A resolved path string should not be used as proof of physical identity.
  `Lock` plus `SameLock` is the existing stronger primitive.
- A relative path is safe only if splitting and parent locking resolve the
  intended directory. BACKUP currently requires an explicit parent and
  rejects a bare relative filename.
- Existing hard links to an existing output are already rejected by the
  create-only existing-object check. A dangling link or handler-specific
  alias remains filesystem-dependent.
- An alternative assignment to an absent file cannot be compared by locking
  the file, so its parent and final name must be used.

### 7.3 ENV lazy materialisation

AmigaOS 3.2 lazy environment retrieval can make ENV access produce a working
copy on demand. Locking the destination parent does not intentionally enumerate
or copy an archive. A design should avoid locking or reading every protected
file merely to protect a destination. Parent locking and filename comparison
better match the existing archive-first, no-bulk-copy policy.

Locking an ENV or ENVARC *directory* can still invoke a custom handler's
normal resolution behavior. Whether a directory lock materializes anything is
handler-specific and remains a native uncertainty.

### 7.4 Missing or unavailable assignments

Direct logical `ENV:`/`ENVARC:` output can be refused before an assignment
lock is attempted. That is a safe policy even when the assignment is missing.

For aliases through another path, protection is possible only when the
protected parent and proposed parent can both be locked. A failing proposed
parent already aborts. A failing protected parent cannot establish physical
equivalence. The protection helper must preserve a conservative, explicit
diagnostic rather than silently treating an unresolvable protected parent as
an ordinary unrelated directory.

If only ENVARC is unavailable and the proposed destination is an unrelated
ordinary directory, refusing every BACKUP would be unnecessarily broad.
The safest practical classification is:

- reject matching logical paths unconditionally;
- evaluate physical identity where protected parent locks succeed;
- continue with an ordinary parent when no matching/required alias can be
  established; and
- report or separately test unavailable assignments because the physical
  alias cannot be proven or disproven.

This fallback policy is a design decision requiring approval because a
security-conservative alternative would refuse when any protected parent is
unresolvable.

## 8. Evaluation of solution options

### Option A: logical path protection

Reject known installed logical filenames and all `ENV:`/`ENVARC:` outputs by
case-insensitive textual prefixes.

Advantages:

- very small and memory efficient;
- works when the destination or protected file is absent;
- works when an assignment itself is unavailable;
- matches IMPORT/DELETE's existing logical policy.

Limitations:

- does not catch physical volume paths or alternative assignments;
- a string normalization rule alone can be bypassed by another alias;
- cannot prove physical identity.

Option A fixes the direct example but is not complete on its own.

### Option B: parent-directory identity and filename protection

Lock the proposed parent and the protected parents. When `SameLock` matches,
compare the destination filename:

- any direct filename under ENV/ENVARC if the broad policy is retained; or
- `deficons.prefs` for the exact installed-file policy;
- `deficons.prefs` under the SYS archive parent.

Advantages:

- handles absent destinations;
- handles physical paths and alternative assignments exposing equal locks;
- avoids locking or materializing the protected file;
- reuses identity semantics already present in `same_physical_path`.

Limitations:

- depends on all relevant assignments and handlers returning comparable
  directory locks;
- does not prove every kind of filesystem link or custom handler behavior;
- needs a deliberate policy for a protected parent that cannot lock.

Option B is necessary for physical aliases but should not be the only layer.

### Option C: combined protection

Combine:

- create-only existing-file and missing-error checks;
- direct logical `ENV:`/`ENVARC:` refusal;
- protected parent lock plus filename/location policy;
- existing complete-file source alias checks; and
- parent/name source alias checks for absent destinations.

This is the strongest practical AmigaDOS-compatible design. It does not add
meaningful database buffering or CPU work, and its additional DOS operations
are bounded by a few parent locks. It avoids unnecessary protected-file
reads.

This is the recommended mechanism.

### Option D: reuse IMPORT/DELETE protection

`check_output_path` contains most of the desired behavior, but it is static in
`src/deficons_import_amiga.c`, and its source-alias parameters and diagnostics
are specific to IMPORT/DELETE.

Extracting the reusable path classification would:

- remove duplicated split, case, and lock code;
- make BACKUP and offline editing enforce one protected-location policy;
- reduce the risk of a later alias fix reaching only one command.

The extraction is justified if it remains limited to output validation.
A broad rewrite of BACKUP/RESTORE transactions would add risk without
improving this safety issue. RESTORE must not call a shared helper that rejects
installed destinations.

## 9. Recommended implementation approach

Use a combined validator with two layers:

1. **Logical policy**
   - reject case-insensitive `ENV:`/`ENVARC:` destinations according to the
     approved breadth;
   - recognize case-insensitive installed filenames for the fixed file
     locations.
2. **Physical policy**
   - split the destination into parent and filename;
   - lock the destination parent;
   - lock protected parents;
   - use `SameLock` before filename comparison;
   - never require a lock on the absent protected file.

Then preserve:

- the existing refusal of any existing output;
- the distinction between object-missing and inaccessible errors;
- complete-file and parent/name source alias checks;
- BACKUP staging, verification and cleanup; and
- RESTORE's explicit installation behavior.

A small shared source module could accept:

- output path;
- source path or paths;
- command-specific diagnostic labels; and
- a fixed project protected-location policy.

Do not make RESTORE consume the protected-location rejection. It may reuse
lower-level path splitting or alias helpers, but it must retain its
authorization to create installed preferences.

## 10. Proposed affected source modules

Subject to approval, likely affected files are:

- `src/deficons_backup_amiga.c`: call the common protected-output validator
  and remove or adapt duplicated helpers.
- `src/deficons_import_amiga.c`: delegate its static output checks to the
  shared helper without changing established policy.
- a new small Amiga output-protection source/header, or an existing DOS/path
  helper module if the repository acquires one.
- `Makefile`: link the common module for production and focused host tests.
- `tests/host_dos/host_dos_backend.c/.h`: only if tests need canonical
  directory identities or additional configurable assignments.
- `tests/test_backup_restore.c`: missing protected-file and alias cases.
- a focused host test for production `deficons_import_amiga.c` if direct
  output-protection regression coverage is added.

RESTORE transaction code should change only if a lower-level helper extraction
requires it, and should retain all existing behavior.

## 11. Proposed regression test matrix

| Scenario | Expected BACKUP result |
|---|---|
| Valid source and new ordinary destination | Success; exact verified copy |
| Existing ordinary destination | Refuse; preserve existing file |
| Destination identical to source | Refuse |
| Destination aliases source through physical parent/name | Refuse |
| Existing ENV preferences destination | Refuse |
| Absent ENV preferences destination | Refuse before staging |
| Existing ENVARC preferences destination | Refuse |
| Absent ENVARC preferences destination | Refuse before staging |
| Existing or absent SYS archive `deficons.prefs` | Refuse |
| Different capitalization of protected destination | Refuse |
| Alternative assignment resolving to protected parent | Refuse |
| Protected destination addressed by physical volume path | Refuse |
| Logical nested assignment to a protected parent | Refuse |
| Inaccessible destination parent | Refuse with access diagnostic |
| Ordinary `DefIcons.prefs` in an unrelated directory | Success |
| Direct `ENV:backup-other.prefs` or equivalent ENVARC path | Approval-dependent; recommended refusal |
| Missing ENV/ENVARC assignment | Direct protected spelling refused; ordinary unrelated path tested separately |

Every refusal case should assert:

- the command status is the expected failure code;
- the diagnostic identifies the protected or inaccessible destination;
- the source bytes are unchanged;
- installed preferences bytes are unchanged;
- the prohibited destination remains absent;
- no `DBK...` or related transaction directory remains; and
- no protected assignment or archive was bulk-copied.

Host tests should:

- extend the isolated `tests/test_backup_restore.c` fixture roots;
- leave all protected files absent for the decisive cases;
- configure ENV and ENVARC to distinct and shared roots;
- resolve a physical root through the host backend and test an alternative
  textual spelling;
- inject parent-lock and missing-object errors;
- verify that rejection occurs before staging.

IMPORT and DELETE need host regression coverage for the shared helper if no
existing runtime test links `deficons_import_amiga.c`. At minimum, test absent
logical ENV/ENVARC files, absent SYS archive preferences, physical aliases,
different capitalization, and ordinary unrelated names.

Native tests, if separately authorized, should use only disposable fixture
assignments or a RAM-only isolated hierarchy. They must not remove, rename or
overwrite real ENV/ENVARC preferences and must not create a real installed
`deficons.prefs`.

## 12. Native filesystem uncertainties

The following remain unverified on native Amiga filesystems:

- exact `SameLock` behavior for external ENV hardlinks;
- hardlink and softlink resolution for absent destinations;
- custom environment handler behavior for directory and file locks;
- whether a handler reports a missing lazy ENV file before or after any
  materialisation side effect;
- whether a final rename across handler-backed paths is same-volume and
  create-only in every relevant filesystem;
- canonical `NameFromLock` output for alternative assignments and links;
- concurrent creation between validation and final rename; and
- unavailable protected assignments when an alternative physical path is
  supplied.

The existing host backend compares path strings stored in synthetic locks and
does not simulate all native object or link identities. Its evidence is
sufficient to reproduce the control-flow weakness, not to certify DOS handler
behavior.

## 13. Risks of proposed changes

Primary risks are:

- accidentally rejecting legitimate separately named backups under ENV or
  ENVARC if that behavior is intended;
- accidentally applying the restriction to RESTORE;
- treating an unresolvable protected assignment as either safe or fatal
  without an approved policy;
- depending on `SameLock` behavior unsupported by a custom handler;
- changing diagnostics expected by existing users or tests;
- adding temporary helper complexity disproportionate to the safety fix; and
- introducing `Lock` calls that have unexpected lazy materialisation side
  effects, although parent locks should not require reading protected files.

The fix should be delivered as a narrow validation change with focused
regression tests. The existing staging and RESTORE transaction algorithms do
not need redesign.

## 14. Decisions requiring user approval

1. **ENV/ENVARC breadth:** should BACKUP reject every direct output beneath
   ENV and ENVARC, matching IMPORT/DELETE, or only the installed
   `deficons.prefs` files?

   Recommendation: match IMPORT/DELETE and reject all direct ENV/ENVARC
   database outputs. This prevents recovery-copy commands from writing into
   environment assignments and is consistent with existing offline editing
   policy.

2. **Unavailable protected parents:** when a protected parent cannot be
   locked, should an otherwise ordinary proposed destination continue only
   with logical protection, or should BACKUP fail conservatively?

   Recommendation: continue for an ordinary destination because a missing
   unrelated protected directory should not disable backups, while direct
   protected logical paths remain rejected. Require explicit testing of
   alternative physical aliases when assignments are unavailable.

3. **Shared helper refactor:** approve a narrowly scoped extraction of output
   classification after the safety behavior is reviewed, or prefer a
   minimal duplication-limited BACKUP patch first.

   Recommendation: extract only after host tests lock down equivalent
   IMPORT/DELETE behavior; otherwise make the minimal BACKUP change and leave
   extraction for a follow-up.

## 15. Phased implementation plan

### Phase 1: policy and test baseline

- approve the ENV/ENVARC breadth and unavailable-parent policy;
- add host tests that demonstrate absent ENV, ENVARC and SYS archive
  destinations are currently unsafe;
- add or retain ordinary unrelated `DefIcons.prefs` success coverage.

### Phase 2: minimal safety fix

- add direct logical protection to BACKUP;
- compare output and protected parent locks;
- compare final names with the selected policy;
- preserve current source alias, staging and RESTORE behavior;
- verify targeted tests and the focused BACKUP/RESTORE suite.

### Phase 3: consistency hardening

- extract the shared protected-output helper if parity tests show no behavior
  drift;
- migrate IMPORT and DELETE without changing their output policy;
- add host alias/canonicalization coverage and unavailable-assignment cases.

### Phase 4: authorized native validation

- validate direct and physical alias refusal only in disposable RAM/native
  fixture roots;
- verify no materialisation or transaction artifacts;
- do not create, delete, rename or modify installed preferences.

The current investigation stops before implementation as requested.

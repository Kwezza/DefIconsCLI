# BACKUP protected-destination implementation report

Implementation date: 26 November 2026

## 1. Defect and scope

BACKUP previously locked the complete proposed destination and compared it
with complete installed preference paths. A create-only destination must be
absent, so `SameLock` had no destination file object to compare. Production
source inspection and a disposable host reproduction confirmed that an
absent `ENV:deficons.prefs` could be created and verified.

The fix is limited to create-only output classification for BACKUP, IMPORT
and DELETE. The database parser, serializer, source search, staging,
verification, commit and rollback systems were not redesigned. RESTORE does
not use the protected-output policy because it intentionally creates or
replaces installed databases.

## 2. Protected-location policy

- Every logical output beginning with `ENV:` or `ENVARC:` is refused
  case-insensitively, regardless of filename or target existence.
- Any proposed parent that is exactly the same DOS object as an ENV or ENVARC
  root is refused, regardless of filename. This covers direct physical paths
  and alternative assignments whose parent locks resolve to those roots.
- `SYS:Prefs/Env-Archive/deficons.prefs` is protected logically. A destination
  in a parent identical to that SYS archive parent is protected when its
  final filename is `deficons.prefs`, case-insensitively.
- `DefIcons.prefs` in an unrelated directory remains valid.
- A separately named file in the SYS archive parent remains valid when that
  parent is not also ENV or ENVARC.

This is not a global filename prohibition. It also does not claim that every
possible descendant, custom handler or unavailable alias is discoverable.

## 3. Shared implementation

`src/deficons_output_protection.c` owns a bounded create-only validator.
BACKUP uses explicit-parent mode, matching its existing requirement. IMPORT
and DELETE retain current-directory output support.

The validator:

1. performs logical ENV/ENVARC and fixed SYS-path classification;
2. checks that the destination is absent and distinguishes DOS missing errors;
3. locks the destination parent;
4. locks each available protected parent;
5. compares parent identities with `SameLock`, accepting only `LOCK_SAME`;
6. applies the filename comparison only to the SYS archive case;
7. compares source and secondary-input aliases; and
8. returns a status and captured DOS error for command-specific diagnostics.

All successful locks are released on each exit. The implementation uses
fixed 1 KiB path buffers and no heap allocation or directory enumeration.
DOS errors are captured before later operations can overwrite `IoErr()`.

## 4. Missing and inaccessible protected parents

A direct protected logical path is refused before its assignment is locked.
For physical classification, a protected parent that returns
`ERROR_OBJECT_NOT_FOUND` or `ERROR_DIR_NOT_FOUND` is treated as genuinely
absent and an otherwise valid ordinary destination may proceed.

Permission, device, handler, I/O and other unexpected errors are not treated
as proof that a destination is unrelated. They produce a protected-parent
inspection failure and refuse the command before a staging directory is
created.

Custom handlers and alternative physical aliases remain dependent on what
`Lock` and `SameLock` expose. The host abstraction does not establish native
handler semantics or exhaustive alias discovery.

## 5. Regression evidence

Before the production fix, the new focused test produced:

- **41 passed and 7 failed** of 48 scenarios;
- absent ENV, ENVARC and SYS preferences were created;
- separately named ENV files were created;
- physical ENV and SYS aliases were created;
- alternative assignment aliases were created; and
- an unexpected protected-parent inspection failure was ignored.

After the fix:

- `make test-backup-restore`: **49/49**;
- `make test-import-output-protection`: **9/9**;
- `make test-ini`: passed;
- `make test-merge`: passed;
- `make test`: complete host suite passed.

The added coverage checks case-insensitive names, existing and absent
protected preferences, physical parents, alternative/nested simulated
assignments, shared ENV/ENVARC roots, unrelated `DefIcons.prefs` outputs,
separately named SYS archive outputs, source and INI aliases, missing
protected roots, unexpected inspection errors, unchanged protected files,
unchanged source bytes, zero staging for refusals and zero retained locks.

The RESTORE matrix remains in the same 49-case suite. Its existing and absent
destination, default persistent-first order, dual-destination, cleanup and
fault/rollback cases all passed.

## 6. Build

The previous inspected executable was 131,328 bytes with SHA-256
`758A23C33EFC68717C6CA6AAFF186D1A54BED15390DC2133939B1B5E4523894E`.

The updated production executable cross-compiled with the normal VBCC
Motorola 68000 settings without compiler warnings:

- Size: 132,808 bytes
- SHA-256: `0BD5503529816E3D8DB5CE558687A6C8E2F68E5ED755A5C72E625BC963A039B6`

The native BACKUP/RESTORE harness and diagnostic programs also cross-linked
with the shared module. This is build evidence, not native runtime validation.

## 7. Remaining native verification

Native runtime verification was not performed and no real Amiga or WinUAE
target was contacted.

A separately authorized phase should use disposable RAM-backed fixture roots
and a configurable test copy of the production validator. It should confirm:

1. logical ENV/ENVARC refusal with absent files;
2. physical path and alternative assignment aliases;
3. shared and independently assigned ENV/ENVARC roots;
4. genuinely missing versus inaccessible roots;
5. SYS archive filename-only protection;
6. custom-handler and lazy-link behavior; and
7. unchanged installed preferences and no transaction artifacts.

The harness must not modify installed `ENV:`, `ENVARC:`, SYS preferences,
startup files or system assignments.

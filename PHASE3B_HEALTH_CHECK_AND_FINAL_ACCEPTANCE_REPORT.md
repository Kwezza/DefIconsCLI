# Phase 3B health-check and final acceptance report

**Status date:** 3 December 2026  
**Assessment:** Partial completion — not yet release-ready

## Executive summary

The current development tree implements `CHECK ALL`, with `VERBOSE` and
`QUIET`, and reports active/persistent default-icon resolution differences as
informational findings. Database `RESTORE` now exposes explicit `DRYRUN`,
`APPLY`, and `SAVE` modes while preserving the legacy no-mode restore.

The complete host suite passed, the stock 68000 production build succeeded,
and targeted CHECK ALL and RESTORE DRYRUN acceptance passed on both verified
WinUAE and physical A600 installations. The command remained unattended and
reported no configuration modifications.

This evidence does not satisfy every Phase 3B requirement. Database-scope
comparison, orphan-icon enumeration, recovery-artifact scanning, full
RESTOREICON/APPLY/SAVE retesting, recognition-rule reachability classification,
and all required reboot acceptance remain incomplete. Therefore Phase 3B must
not be declared `PHASE 3 COMPLETE - READY FOR FINAL RELEASE PREPARATION`.

## Executable identity

Starting Phase 3A executable:

- Version: 0.9.0
- Target: stock 68000
- Size: 199,408 bytes
- SHA-256: `1B3405AC738C2AEB5B03A4AD07BE3768055A7E5FF24D80D4C43AC89D460892F7`

Current candidate:

- Version: 0.9.0
- Target: stock 68000
- Size: 201,884 bytes
- SHA-256: `82ED143DECB0E084CD48C3B8390BDE18789070333146E3AE020CE9BBE84D2146`

## Implemented command syntax

```text
DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]
DefIconsCLI CHECK ALL [VERBOSE|QUIET]
DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>] [DRYRUN|APPLY|SAVE]
```

Contradictory CHECK output modes and multiple RESTORE modes are rejected.
The omitted RESTORE mode preserves the pre-existing installed-database
behaviour for script compatibility. An explicit `DATABASE` selects one
independent destination.

## Diagnostic coverage

Implemented and exercised:

- Parsed recognition database structure and hierarchy.
- Recognition type count and duplicate-name ambiguity.
- Dedicated, inherited, fallback, missing, and corrupt icon resolution.
- Unique icon and Default Tool probe deduplication.
- DiskObject type and ToolType metadata checks.
- Duplicate/malformed application ToolTypes.
- NewIcons graphical payload exclusion from duplicate detection and output.
- Existing, missing, inaccessible, unset, and unverified Default Tools.
- Active/persistent icon-resolution differences.
- Severity summary and existing RC 0, RC 5, RC 10 conventions.
- VERBOSE successful checks and QUIET actionable report output.

CHECK ALL is read-only in the implementation. Native execution on WinUAE and
the A600 reported `No configuration files modified.` No automatic repair,
replacement, deletion, or recovery cleanup is implemented.

## Recognition rule limitations

The parser and compatibility checks diagnose malformed structure and reliably
detectable hierarchy/type-name errors. CHECK ALL does not implement a static
recognition-rule theorem prover and does not yet provide a separate
contradiction/unreachable-rule category. Static analysis remains intentionally
conservative; a child below a restrictive parent is not reported as unreachable
without conclusive evidence.

## Unassociated icons, environment, and recovery

NOT TESTED / NOT IMPLEMENTED in this candidate:

- Enumeration of all `def_*.info` files for unassociated ownership.
- Distinction between known system defaults and uncertain orphan candidates.
- Independent active/persistent database divergence comparison.
- Dedicated `ENV:` cache population inventory.
- Recovery artifact ownership/state scanning.
- Rule/static source-path reporting for an unavailable database scope.

## RESTORE semantics

- `DRYRUN`: validates the backup and intended destination set without mutation.
- `APPLY`: targets active `ENV:` when no independent destination is supplied.
- `SAVE`: transactionally targets persistent and active installed storage.
- Legacy omitted mode: retains the previous installed restore behaviour.
- `DATABASE`: selects one explicit independent destination.

Source validation, alias protection, transaction preparation, replacement,
verification, rollback, and recovery-file retention continue to use the
existing RESTORE implementation.

`BACKUPICON` continues to default to `EFFECTIVE`; this existing contract is
documented in the command reference.

## Host regression

PASS — `make test` completed successfully, including all existing tests and the
updated CHECK tests.

Focused CHECK evidence:

- All recognition types traversed.
- Inherited icon/tool probes deduplicated.
- Missing and corrupt icon severity retained.
- No false active/persistent finding on equivalent resolutions.
- Existing duplicate/malformed ToolType checks retained.

## WinUAE native acceptance

**WINUAE NATIVE TESTED**

Identity:

- Machine: WinUAE
- Address: 127.0.0.1
- AmigaOS 3.2, Workbench 47.5
- CPU 68030, Kickstart 47.111

Results:

- CHECK ALL: RC 10 (expected configuration errors/warnings).
- CHECK ALL QUIET: RC 10.
- CHECK ALL VERBOSE: RC 10.
- 124 recognition types, 27 dedicated icons, 97 inherited types.
- Two malformed application ToolTypes reported for `officedocs` and `pdf`.
- Unavailable `System:Prefs/Pointer` reported as unverified without requester.
- BACKUP to disposable `Work:` destination: PASS.
- RESTORE DRYRUN for installed destinations: PASS.
- RESTORE DRYRUN for explicit independent destination: PASS.
- No installed database or icon mutation during CHECK/DRYRUN acceptance.

## Physical A600 acceptance

**PHYSICAL A600 NATIVE TESTED**

Identity:

- Machine: A600
- Address: 192.168.11.195
- AmigaOS 3.2, Workbench 47.5
- CPU 68040, Kickstart 47.111

Results:

- CHECK ALL QUIET: RC 10.
- CHECK ALL VERBOSE: RC 10.
- 124 recognition types, 53 dedicated icons, 71 inherited types.
- Two malformed application ToolTypes reported for `officedocs` and `pdf`.
- Five unset project Default Tool warnings.
- One unverified `System:Prefs/Pointer` path (DOS 218).
- Zero missing effective or corrupt icons.
- BACKUP to disposable `Work:` destination: PASS.
- RESTORE DRYRUN for installed destinations: PASS, with no modifications.
- Commands completed unattended without a blocking requester.

## Incomplete Phase 3B acceptance

The following remain `NOT TESTED` or `NOT IMPLEMENTED`:

- Malformed/missing/corrupt active and persistent database scope matrix.
- Semantic database comparison including harmless padding.
- Orphan/unassociated icon inventory.
- Recovery artifact health scanning.
- Session-only and lazy-cache enumeration.
- Database RESTORE APPLY and SAVE retests.
- RESTOREICON APPLY/SAVE retests.
- Reboot persistence.
- Full representative Phase 3A persistence matrix.
- Corrected physical recognition rule and Workbench visual acceptance.
- Physical icon restoration and INI reconstruction on the final candidate.

## Readiness

Product defects discovered by this candidate: none in the tested paths.

Release-blocking incompleteness remains: comprehensive database-scope,
unassociated-icon, recovery-artifact, mutation/reboot, and visual acceptance
requirements have not been completed. The correct status is:

**PHASE 3B PARTIALLY IMPLEMENTED — NOT READY FOR FINAL RELEASE PREPARATION**

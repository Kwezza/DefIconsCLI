# Phase 3B completion and acceptance report

**Status date:** 3 December 2026  
**Assessment:** PHASE 3 COMPLETE - READY FOR FINAL RELEASE PREPARATION

## 1. Executive summary

PASS. CHECK ALL is complete within the revised version 1.0 scope. It
independently validates active and persistent databases, compares meaningful
recognition records, checks associated active and persistent icons, reports
documented recovery artifacts, and remains read-only. WinUAE and physical A600
acceptance passed, including RESTORE APPLY/SAVE persistence and restoration.

Orphaned default-icon detection, broad system-icon inventory, automatic repair
and automatic cleanup are deliberately excluded.

## 2. Starting worktree and executable identity

The starting worktree contained the previously reported Phase 3B implementation
and extensive uncommitted Phase 1-3A/3B work. It was preserved.

Previous candidate:

- Version: 0.9.0
- Stock 68000
- Size: 201,884 bytes
- SHA-256: `82ED143DECB0E084CD48C3B8390BDE18789070333146E3AE020CE9BBE84D2146`

## 3. Revised Phase 3B scope

PASS. CHECK ALL concerns installed DefIcons recognition configuration and
associated recognized-type icons. Unrelated Workbench, AmigaOS and third-party
default icons are outside scope. No hardcoded system-icon ownership model or
orphan inventory was added.

## 4. Remaining CHECK ALL functionality completed

PASS:

- Independent active/persistent database reads and parse results.
- Database type counts and unavailable/invalid differentiation.
- Associated active override validation.
- Semantic database comparison.
- Recovery-artifact reporting.
- Continued valid-scope icon checks when the other scope is unavailable.
- Accurate aggregate severity and return codes.

## 5. Independent database-scope validation

PASS - HOST TESTED, WINUAE TESTED, PHYSICAL A600 TESTED.

The final A600 report independently showed:

```text
Active:     ENV:DefIcons.prefs (Valid, 124 types)
Persistent: ENVARC:deficons.prefs (Valid, 124 types)
```

Missing and invalid scopes are independent errors, not silent substitution.

## 6. Semantic database comparison

PASS. Classifications are:

- Byte-identical.
- Semantically equivalent.
- Semantically divergent.
- Not comparable.

Comparison includes ordered type records, hierarchy transitions and raw
recognition operands. Historical terminal padding is excluded. WinUAE and A600
125/124-type APPLY scenarios reported valid divergence informationally.

## 7. Associated icon scope diagnostics

PASS. Persistent effective icons remain fully checked. A physically active
dedicated icon is additionally decoded when its observable metadata differs
from persistent resolution. Lazy persistent reads are not duplicated as
active overrides.

Final A600 result:

- 124 types checked.
- 53 dedicated persistent icons.
- 71 inherited types.
- Zero missing effective icons.
- Zero corrupt effective icons.

## 8. Lazy ENV considerations

PASS. CHECK does not inventory physical ENV cache residency or deliberately
materialize every archive entry. A lazy result is treated as its logical
resolution and documented physical source. Session-only findings require an
actual active-scope dedicated result.

## 9. Recovery artifact reporting

PASS. The read-only scanner is limited to ENV/ENVARC roots and `Sys` roots,
recognizes validly shaped `DBK`/`DIC` transaction names, and reports:

- Retained recovery files as warnings.
- Stage/held files as possible incomplete transactions.
- Transaction directories as informational uncertain-state evidence.

The final A600 installation contained 15 pre-existing DIC directories. They
were not modified or classified as safe to delete.

## 10. Recognition rule-analysis limitations

PASS. Structural and compatibility checks remain. CHECK does not claim to prove
general rule reachability and does not label children below restrictive
parents as invalid. This sophisticated semantic analysis remains outside 1.0.

## 11. Health-check output and return codes

PASS:

- Standard, QUIET and VERBOSE forms completed unattended.
- New informational divergence does not alone cause an error.
- Existing RC 0/5/10 semantics remain.
- Final WinUAE and A600 checks returned RC 10 because of existing real
  malformed ToolType errors, not command failure.
- QUIET retained findings and the compact summary.
- Graphical payloads were not printed.

## 12. Read-only verification

PASS. Before/after WinUAE and A600 database hashes were identical after each
CHECK-only run. CHECK did not delete any recovery artifact or change installed
icons/preferences.

## 13. RESTORE command acceptance

PASS.

Native coverage completed:

- DRYRUN.
- Explicit APPLY.
- Explicit SAVE.
- Legacy installed-mode compatibility through existing host coverage.
- Explicit independent database destination through existing focused host
  coverage.
- Corrupt-source rejection.
- Active APPLY leaving persistent bytes unchanged.
- SAVE updating both scopes.

A lazy-ENV APPLY defect was found and corrected: RESTORE APPLY incorrectly
selected rename transaction behavior for `ENV:DefIcons.prefs`. It now uses
the established direct active-shadow write path.

## 14. Outstanding Phase 3A persistence results

PASS. Database APPLY and SAVE persistence were repeated on final code on
WinUAE and the physical A600. A 125-type APPLY disappeared after reboot;
the same 125-type SAVE survived reboot. Both environments were restored to
their original 124-type database.

Representative RESTOREICON APPLY and SAVE passed physically for an initially
absent `8svx` icon. Both created dedicated scopes were verified and removed.
The complete Classic/NewIcons/Colour byte-preservation matrix remained
unchanged and accepted in Phase 3A.

## 15. Host regression results

PASS. The complete `make test` suite passed. Targeted additions cover:

- Identical databases.
- Padding-equivalent databases.
- Semantic divergence.
- Unavailable/invalid scopes.
- Continued independent reporting.
- Recovery artifact classification.
- Exclusion of unrelated names.

The focused 49-case BACKUP/RESTORE filesystem suite also passed after the
RESTORE APPLY correction.

## 16. WinUAE acceptance results

PASS - WINUAE NATIVE TESTED.

Identity: WinUAE, 127.0.0.1, 68030, AmigaOS 3.2, Kickstart 47.111.

- CHECK ALL/QUIET/VERBOSE completed.
- 124 active/persistent databases reported byte-identical.
- Controlled 125/124 divergence reported informationally.
- Three retained fault-evidence DBK files were reported and preserved.
- APPLY and SAVE succeeded and were reboot-verified.
- Original active and persistent hashes were restored.

## 17. Genuine physical A600 CHECK ALL results

PASS - PHYSICAL A600 NATIVE TESTED.

Identity: A600, 192.168.11.195, 68040, AmigaOS 3.2.

Final findings:

- 124 recognition types.
- 53 dedicated icons and 71 inherited types.
- Two malformed ToolTypes (`officedocs`, `pdf`).
- Five unset project Default Tools.
- One unverified `System:Prefs/Pointer` path, DOS 218.
- 15 historical DIC transaction directories.
- No missing effective or corrupt icons.

The complete physical output is retained at
`test-output/phase3b-a600-final-restored-check.txt`.

## 18. Physical backup and restoration results

PASS. Independent host backups were captured and verified. Database APPLY and
SAVE were exercised and restored. The final active and persistent database
hashes match the physical baseline:

`F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`

## 19. Physical full-database INI portability

PASS. On the A600, full INI export was reconstructed into an isolated
`Work:` output. The source and installed databases remained unchanged. Host
export validation confirmed 124 reconstructed types.

## 20. Corrected physical recognition-rule acceptance

PASS.

The exact corrected rule was:

```ini
Name=phase2dprobe
Parent=project
Rule1=NAMEPATTERN,"phase2d-probe.bin"
Rule2=END
```

The sample changed from `project` before import to `phase2dprobe` immediately
after SAVE and after reboot. DELETE and database restoration returned the
sample to `project`.

## 21. Reboot persistence

PASS.

- Physical APPLY 125-type database disappeared after reboot.
- Physical SAVE 125-type database survived in active and persistent scopes.
- Corrected `phase2dprobe` survived reboot.
- Final SAVE restoration survived the final reboot.

## 22. Physical visual verification or remaining limitations

NOT REPEATED. New physical Workbench screenshots were not required for this
checkpoint because no icon-rendering code changed. Previously accepted
Classic/NewIcons/Colour and WinUAE Information-dialog evidence remains scoped
to those identified builds. No successful physical visual claim is inferred.

## 23. Performance and memory observations

PASS. All physical health checks completed unattended in bounded native calls.
No request, memory fault, stack fault or guru occurred. No exact timing or
allocation benchmark was required by this checkpoint.

## 24. Amigent incidents and recovery

PASS. WinUAE and A600 remained reachable. The only failed transaction was the
newly discovered RESTORE APPLY lazy-ENV DOS 203 case; the database itself
remained byte-original and held/recovery copies matched. The defect was fixed
and retested without requiring environment recovery.

## 25. Defects discovered and corrected

PASS:

- RESTORE APPLY did not select direct-write mode for lazy `ENV:`.
- CHECK initially duplicated materialized lazy-ENV findings; validation was
  restricted to observably different or corrupt active copies.

## 26. Documentation changes

PASS. README, command reference, changelog and project status now describe:

- Independent database-scope checking.
- Semantic comparison and padding handling.
- Associated icon scope.
- Recovery artifacts.
- Lazy ENV limitations.
- Read-only/no-repair guarantees.
- RESTORE mode semantics.
- Excluded orphan and automatic cleanup behavior.

## 27. Environment restoration evidence

PASS.

- Final WinUAE active/persistent hash:
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`
- Final A600 active/persistent hash:
  `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`
- A600 baseline `8svx` inheritance restored; no dedicated test icon remains.
- The 15 pre-existing A600 recovery directories remain.
- The corrected recognition type is absent.
- Both final targets are connected and in normal operating state.

## 28. Final executable identity

PASS:

- Version: 0.9.0
- CPU: stock 68000
- Size: 207,200 bytes
- SHA-256: `B22DEF4F036B6AB3297323BF0CDD262713C3644A3E0E14E465BE9AB1F9384210`
- No test-only fault injection linked.
- No new runtime dependencies.

## 29. Deliberately excluded version 1.0 features

The following are intentionally excluded, not incomplete:

- Orphaned or unassociated icon detection.
- Inventory of unrelated Workbench/system defaults.
- Automatic repair or rule correction.
- Automatic recovery cleanup.
- Comprehensive static recognition reachability analysis.

## 30. Remaining release blockers or limitations

No Phase 3 implementation blocker remains.

Known release limitations are the documented conservative rule analysis,
logical rather than physical lazy-cache residency, bare Default Tool command
resolution, inaccessible volume status and optional physical visual
inspection.

## 31. Final readiness assessment

PASS - PHASE 3 COMPLETE - READY FOR FINAL RELEASE PREPARATION.

Release packaging is intentionally not started.

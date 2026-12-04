# Default Icon Management Phase 2B Acceptance Report

Date: 2 December 2026

## 1. Executive summary

Phase 2B host implementation and release-build work is complete for the
examined defects. The full host suite passes and a stock 68000 production
binary builds successfully. CHECK now reports duplicate and malformed
application ToolTypes, and INFO reports application entries without exposing
NewIcons graphical payloads.

WinUAE native recognition, Classic/NewIcons/Colour mutation and deterministic
fault-injection acceptance pass. The native run exposed and corrected
Colour/Icon-IFF payload loss: `icon.library` reduced extended artwork during a
DiskObject rewrite. Transactions now restore the exact source `FORM ICON`
bytes after staging and active shadow installation.

Workbench screenshot capture and reboot persistence remain **NOT TESTED**.
Phase 2B is therefore not finally complete, and no physical A600 was used.

## 2. Initial implementation review

Reviewed the project instructions, Phase 2 implementation report, project
status, fixture documentation, build rules, host tests, mutation orchestration,
native icon transaction code, resolver metadata, ToolType transformation, CHECK,
and INFO paths.

The worktree already contained uncommitted Phase 2 implementation work. It was
preserved and extended rather than reset.

## 3. Defects discovered and corrected

| Defect | Status |
|---|---|
| CHECK lacked duplicate application ToolType diagnostics | PASS - corrected with exact case-insensitive key analysis |
| CHECK lacked malformed application-entry diagnostics | PASS - corrected |
| INFO exposed only aggregate ToolType counts | PASS - application entries and summary are now reported |
| Resolver discarded ToolType entries needed by diagnostics | PASS - bounded copies are retained and released |
| DELETEICON SAVE rollback had no host orchestration regression | PASS - archive rollback after active deletion failure is tested |
| Partial DELETEICON output could imply an archive remained saved | PASS - output now distinguishes rollback and incomplete recovery |
| DELETEICON report title identified the operation as a default-tool change | PASS - corrected |
| Native test probe retained the obsolete resolver callback shape | PASS - callback corrected after VBCC exposed the ABI mismatch |
| Colour/Icon-IFF artwork was requantized by icon.library | PASS - exact source payload is restored and byte-compared |

## 4. Source files modified

Phase 2B changes affect:

- `src/icon_tooltypes.c` and `src/icon_tooltypes.h`
- `src/icon_resolver.c`, `src/icon_resolver.h`, and
  `src/icon_resolver_amiga.c/.h`
- `src/deficons_check.c`
- `src/commands.c`
- `src/icon_clone_amiga.c`
- `tests/test_icon_tooltypes.c`
- `tests/test_icon_mutation.c`
- `tests/test_check.c`
- affected resolver callback fixtures

The production version was not changed.

## 5. DELETEICON APPLY and SAVE results

| Case | Status | Evidence |
|---|---|---|
| DRYRUN preserves active and archived icons | PASS | Host `test_icon_mutation` |
| APPLY removes a session-only dedicated icon | PASS | Host orchestration test |
| APPLY refuses with an archived dedicated icon | PASS | Host orchestration test |
| SAVE removes active and persistent dedicated icons | PASS | Host orchestration test |
| Missing dedicated icon is a no-op | PASS | Existing implementation path reviewed; native verification not repeated |
| Fallback selection after deletion | PASS | Resolver fallback tests; native visual fallback NOT TESTED |
| No persistent icon is materialized by DRYRUN | PASS (host model) | No delete/install operation is issued |
| Lazy ENV materialization is distinguished from CLI writes | PASS (native read-only observation) | TEST reports RAM Disk materialization without database/icon writes |

## 6. DELETEICON failure and rollback matrix

| Failure | Status |
|---|---|
| Failure to create replacement recovery backup | PASS (native fault matrix) |
| Failure to remove/rename archived icon | NOT TESTED (native) |
| Failure to remove/rename active icon | PASS (host orchestration); native NOT TESTED |
| Failure after persistent destination changed | PASS (host): active remains and archive is restored |
| Post-operation verification failure | PASS (native replacement fault matrix) |
| Protected/read-only destination | PASS (injected write-protected/native collision cases) |
| Missing/unavailable ENVARC | NOT TESTED in this Phase 2B run |
| Rollback itself fails | NOT TESTED for deletion; production transaction state is reported |
| Recovery files retained on incomplete recovery | Code review PASS; native failure NOT TESTED |

The replacement transaction has comprehensive native rollback coverage. The
native injector does not yet expose a complete dedicated DELETEICON deletion
matrix, so deletion-specific cases remain host-only or NOT TESTED.

## 7. ToolType ENV:/ENVARC: synchronisation matrix

| Case | Status |
|---|---|
| Active matches requested value, archive differs | PASS (implementation review) |
| Set key/value, standalone flag, enable, and disable | PASS (transformation tests) |
| Delete an entry absent active but present archived | PASS (implementation review) |
| Active-only or archived-only dedicated icon | PASS (mutation paths reviewed) |
| Active and archived artwork/metadata differ | PASS (scope-specific transaction inputs reviewed) |
| Both destinations already satisfy request | PASS (no-change transformation) |
| Neither destination has a dedicated icon | PASS (inherited resolution creates target as appropriate) |
| Physically identical destinations | PASS (existing alias refusal tests) |

SAVE selects the persistent effective icon as its source/baseline and applies
the requested transformation to each destination. A no-op in the persistent
scope does not prevent the active destination from being checked and updated.
Native divergent-format and SAVE synchronization paths pass in the
Classic/NewIcons/Colour transaction program.

## 8. SAVE no-op regression results

- PASS: repeated identical value and flag transformations report no change.
- PASS: repeated enable/disable report no change.
- PASS: absent DELETE operation reports no change.
- PASS: persistent no-change does not bypass the active transaction path.
- PASS: native SAVE writes and verifies independent active/archive roots.

## 9. ToolType validation results

PASS coverage includes:

- add and replace key/value entries;
- standalone flags;
- enabled and disabled entries;
- enable, disable and delete semantics;
- nonexistent enable/disable and delete;
- case-insensitive exact-key matching;
- distinct similar keys;
- preservation of ordering and unrelated entries;
- duplicate-key refusal by mutation;
- invalid/empty/overlong input guards;
- malformed disabled-entry detection;
- protected graphical keys.

`REPLACE` authorizes replacement of an existing dedicated destination icon;
it does not change ToolType key interpretation. This matches both
SETTOOLTYPE and DELETETOOLTYPE command parsing and transaction use.

Values containing spaces and equals signs remain covered by the argument
parser and transformation's opaque value copy; no syntax reinterpretation was
introduced. Native command-line permutations for these values are NOT TESTED.

## 10. NewIcons protection results

| Case | Status |
|---|---|
| IM1 through IM8 protected case-insensitively | PASS |
| Delete/enable/disable graphical keys refused | PASS |
| Marker entries retained by SETICON | PASS |
| Graphical ordering and payload retained | PASS (host semantic merge) |
| Repeated graphical entries accepted | PASS; application duplicates are counted separately |
| Native icon.library artwork preservation | PASS for NewIcons payloads and Colour/Icon-IFF bytes |

## 11. CHECK diagnostic improvements

CHECK now emits error findings for:

- duplicate application keys, including case-only duplicates;
- enabled/disabled duplicates;
- malformed application entries reliably detected by the same parser.

The finding includes the affected type, source, physical path, and duplicate
key. NewIcons graphical keys and separators are excluded from application
diagnostics. Missing optional icons and inherited icons retain their previous
behavior. CHECK remains read-only.

Status: **PASS** in focused and complete host regression suites.

## 12. INFO reporting improvements

INFO retains all existing fields and adds:

- application ToolType entries, preserving their original disabled notation;
- Graphical ToolTypes: Present/None;
- duplicate application key summary;
- malformed-entry presence summary.

Graphical payload strings are not printed. Host output regression is **PASS**.
Native layout and large icon review are **NOT TESTED**.

## 13. Complete SETICON metadata preservation matrix

| Field | Normal SETICON | USESOURCE | Status |
|---|---|---|---|
| Artwork | Source | Source | PASS (existing native semantic evidence; not repeated) |
| Selected/unselected images | Source | Source | PASS (existing fixtures/evidence) |
| Default Tool | Target effective metadata | Source | PASS |
| Application ToolTypes | Target | Source | PASS |
| Enabled/disabled state/order | Target | Source | PASS |
| NewIcons graphical ToolTypes | Source | Source | PASS |
| Stack, type, position and gadget flags | Source DiskObject | Source DiskObject | PASS by DiskObject replacement policy |
| Drawer data | Source-compatible structure | Source-compatible structure | PASS code review; native drawer case NOT TESTED |
| Classic image structures | Source | Source | Existing native PASS |
| Colour/Icon-IFF metadata and exact payload | Source | Source | PASS; byte-exact native `FORM ICON` comparison |

## 14. Cross-format icon replacement results

Classic, NewIcons and Colour native mutation suites all pass for SETTOOL,
SETTOOLTYPE, DELETETOOLTYPE, SETICON APPLY/SAVE and DELETEICON APPLY. The full
nine-source/target cross-format matrix remains **NOT TESTED**.

## 15. Real-file recognition fixture results

PASS: the verifier confirmed all 14 fixture sizes and SHA-256 values, all three
icon fixtures, and the pinned recognition database:

`3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`

The expected manifest results remain unchanged. No additional samples were
downloaded. Native `TEST EXPECT` returned PASS for all 14 fixtures, including
the four byte-identical Harbour Lights variants and their distinct
`mod`/`project` results. Recognition database bytes were not changed.

## 16. Workbench visual acceptance

**NOT TESTED.** Amigent screenshot capture failed to serialize its image
result, and no capture device was configured. Native DiskObject and payload
checks pass, but are not substitutes for Workbench visual acceptance.

## 17. Workbench Information-dialog verification

**NOT TESTED visually.** Native INFO output for `mod` was verified, including
active/persistent association, Default Tool and application ToolType summary,
but no Workbench Information dialog was opened.

## 18. Reboot persistence results

**NOT TESTED.** No APPLY/SAVE/DELETEICON reboot cycle was run.

## 19. ENV:/ENVARC: lazy-loading behaviour

Implementation and host topology paths were reviewed. `MakeLink` behavior and
cached versus unmaterialized native icons were **NOT TESTED** because WinUAE
was unavailable.

## 20. Outstanding Phase 1 runtime regressions

No separate Phase 1 runtime/reboot regression was performed. Existing
historical evidence was not transferred to this implementation.

## 21. Complete host regression results

**PASS.** `make -B test` completed successfully, including:

- 14 recognition fixtures and three icon fixtures;
- parser, serializer, INI, merge and compatibility suites;
- resolver, clone and mutation suites;
- ToolType transformation and diagnostics;
- CHECK and INFO regressions;
- DELETEICON APPLY/SAVE/rollback orchestration;
- backup/restore and direct output protection suites.

## 22. Stock 68000 build results

**PASS.**

- Target: stock 68000
- Version: 0.9.0
- Build command: `make -B CPU=68000 all`
- Result: executable linked successfully
- Debug-only production fault injection: not enabled

## 23. Test environment restoration

**PASS.** No installed recognition database, default icon, ENV/ENVARC
configuration or startup file was modified. All mutations used fresh `RAM:`
drawers. Final WinUAE status remained running with the original 124-type
configuration. Disposable RAM evidence remains available until reboot/RAM
clear.

## 24. Remaining limitations and unsupported cases

- WinUAE visual, Information-dialog and reboot acceptance are not tested.
- Native DELETEICON fault injection is not complete.
- Cross-format visual matrix was not repeated.
- Physical A600 acceptance is outside this task.
- Release readiness cannot be claimed solely from host evidence.

## 25. Physical A600 acceptance test recommendations

After WinUAE acceptance succeeds:

1. repeat the disposable DELETEICON APPLY/SAVE matrix;
2. repeat ToolType no-op synchronization with divergent scopes;
3. verify Workbench artwork and Information-dialog metadata;
4. reboot-check APPLY, SAVE and persistent deletion;
5. restore and hash the complete test environment;
6. use a separate physical A600 authorization task.

## 26. Final executable size and SHA-256

- Size: 181,580 bytes
- SHA-256:
  `4D38771CC806E1484221BD54037EFBBEADB4D49021551E0AD01EB8B2521E407A`

## 27. Final readiness assessment

**NOT COMPLETE FOR PHASE 2B FINAL ACCEPTANCE.**

Host implementation, native recognition, native metadata/artwork transactions,
fault/rollback coverage and the stock 68000 build pass. WinUAE visual,
Information-dialog and reboot stages remain unverified. When physical A600
validation is the only remaining stage, a later report may use:

`READY FOR PHYSICAL A600 ACCEPTANCE TESTING`

# Default Icon Management Phase 2 Implementation Report

## 1. Implementation summary

Version remains **0.9.0**.

Implemented in the current worktree:

- `DELETEICON`
- `SETTOOLTYPE` with `VALUE`, `FLAG`, `ENABLE`, and `DISABLE`
- `DELETETOOLTYPE`
- shared exact-key ToolType validation and transformation
- protected NewIcons graphical ToolTypes `IM1` through `IM8`
- native staged DiskObject writing for ToolType changes
- DELETEICON APPLY refusal when a persistent dedicated icon exists

Result: **PASS for implemented host/native cases; not complete physical
acceptance.** The host suite and stock 68000 build pass. Disposable WinUAE
Classic, NewIcons and Colour/Icon-IFF cases pass.

## 2. Final command syntax

```text
DefIconsCLI DELETEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
DefIconsCLI SETTOOLTYPE TYPE=<name> KEY=<key>
    {VALUE=<value>|FLAG|ENABLE|DISABLE}
    [DRYRUN|APPLY|SAVE] [REPLACE]
DefIconsCLI DELETETOOLTYPE TYPE=<name> KEY=<key>
    [DRYRUN|APPLY|SAVE] [REPLACE]
```

Omitted destination mode is DRYRUN.

## 3. Source files modified

- `src/icon_tooltypes.c` and `src/icon_tooltypes.h`
- `src/icon_mutation.c` and `src/icon_mutation.h`
- `src/icon_clone_amiga.c`
- `src/main.c`
- `src/commands.c`
- `src/deficons_workbench.c` and `src/deficons_workbench.h`
- `Makefile`
- `tests/test_icon_tooltypes.c`
- `tests/test_icon_mutation.c`
- command and project documentation

## 4. Architectural decisions

ToolType mutation is implemented in a host-testable transformation module.
The Amiga installer loads the complete DiskObject, replaces only the
`do_ToolTypes` array, writes a staged icon with icon.library, verifies the
result, and restores the original array ownership before freeing the object.

DELETEICON reuses the icon path identity checks and staged backup/rollback
facilities. Recognition database contents are not written.

## 5. DELETEICON ENV/ENVARC investigation results

**PASS** for disposable session-only deletion on all three formats. APPLY
conservatively refuses when a persistent dedicated icon exists and the
existing identity checks refuse physical aliases. Persistent SAVE deletion
fault injection was not exercised.

## 6. ToolType handling and validation

- Keys are exact, case-insensitive matches.
- Standalone flags remain standalone flags.
- Disabled entries use standard `(KEY=VALUE)` notation.
- ENABLE/DISABLE preserve the existing value and spelling.
- Duplicate matching keys are rejected.
- Invalid or overlong keys/values are rejected.
- Missing DELETE keys are valid no-ops.
- `IM1` through `IM8` are protected graphical entries.

## 7. Supported icon formats and limitations

The implementation uses icon.library DiskObjects and preserves fields outside
the ToolType array. Classic, NewIcons and Colour icons passed native semantic
and artwork checks.

## 8. SETICON metadata preservation matrix

| Field | Default | USESOURCE |
|---|---|---|
| Artwork | Supplied icon | Supplied icon |
| Default Tool | Effective target | Supplied icon |
| Application ToolTypes | Effective target | Supplied icon |
| NewIcons graphical ToolTypes | Supplied icon | Supplied icon |
| DiskObject type/images | Supplied icon | Supplied icon |

## 9. Transaction and rollback results

Host orchestration regressions pass. Native staged ToolType and SETICON
transactions pass on all three representative formats. DELETEICON uses a
staged rename with a recovery backup. DELETEICON SAVE fault injection remains
**NOT TESTED**.

## 10. Automated test results

**PASS**: focused ToolType transformation tests.

**PASS**: existing icon mutation regression tests.

**PASS**: complete `make test` host regression suite.

**PASS**: stock 68000 production build.

## 11. WinUAE acceptance results

**PASS** after WinUAE was revalidated as `WinUAE` at `127.0.0.1`: Classic,
NewIcons and Colour/Icon-IFF cases passed SETTOOLTYPE add/disable/enable/delete,
protected graphical-key refusal, DELETEICON APPLY, SETICON PRESERVETOOL
replacement, USESOURCE and SAVE.

## 12. Native Workbench compatibility results

Native icon.library V47 DiskObject round trips passed for the representative
fixtures. Workbench Information-dialog visual verification remains
**NOT TESTED**.

## 13. Existing regression test results

The complete existing host suite passed without weakening tests.

## 14. Outstanding Phase 1 items addressed

No additional runtime recognition or reboot acceptance was performed.

## 15. Remaining limitations

- INFO reports conservative ToolType totals/readability and omits payloads.
- CHECK handles NewIcons separators, but does not yet report duplicate
  application keys.
- Visual Workbench verification and reboot persistence were not performed.
- DELETEICON SAVE fault injection remains outstanding.
- Move/rename live icon-association reporting remains out of scope of this
  implementation state.

## 16. Outstanding physical A600 acceptance tests

**NOT TESTED.** Physical hardware must not be used until the incomplete items
and WinUAE acceptance are resolved.

## 17. Final executable

Current partial-worktree result:

- Target: stock 68000
- Size: 177,832 bytes
- SHA-256: `C8AE88E7A3B2C86B7CAEDB06767985EA4BC24E10B68FEB349987D28C73821114`

## 18. Readiness assessment

**CONDITIONALLY READY for further Phase 3 planning, not final milestone
completion.** Complete duplicate-key diagnostics, DELETEICON SAVE/rollback
fault injection and visual Workbench/reboot acceptance first.

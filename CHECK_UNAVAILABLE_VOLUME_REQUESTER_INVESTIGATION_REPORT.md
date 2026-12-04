# CHECK Unavailable-Volume Requester Investigation Report

Date: 3 December 2026

## 1. Executive summary

**Result: PASS.**

DefIconsCLI now suppresses AmigaDOS requesters for only its own CLI process,
preserves and restores `pr_WindowPtr`, and returns meaningful DOS errors for
inaccessible paths. Full `CHECK` completed unattended on WinUAE and the
physical A600 with the existing `System:Prefs/Pointer` Default Tool.

Final stock 68000 executable:

- Size: 182,532 bytes
- SHA-256:
  `27D1F4C336D0159C1B6DC036D7112D20A14EEB92765DE80CC1BFE50547FDECE5`

## 2. Original failure reconstruction

The physical A600 Phase 2D full `CHECK` exceeded the Amigent request timeout.
It subsequently displayed an AmigaDOS requester for the unavailable
`System:` volume and required manual cancellation.

The existing accepted 68000 binary was 182,360 bytes with SHA-256
`0B78406A636DA7E214D31E500A012BC21FA5F88C6F4701A9EC29838890E89A05`.

## 3. Source of `System:Prefs/Pointer`

The path did not originate in the database parser or CHECK command. It was
loaded as the Default Tool from:

- Recognition type: `prefs`
- Icon: `Workbench:Prefs/Env-Archive/Sys/def_prefs.info`
- Scope: persistent own icon
- Stored value: `System:Prefs/Pointer`

The resolver placed the value in `IconResolution.default_tool`; CHECK passed
that value unchanged to its native tool probe.

## 4. Exact native operation that triggered the requester

`deficons_check_probe_tool_amiga()` in `src/deficons_check_amiga.c` called:

```c
Open(tool_path, MODE_OLDFILE)
```

When `System:` was unavailable, DOS 2.x/V36 returned error 218 only after its
normal interactive volume request path was handled. The code already preserved
the resulting `IoErr()` and classified it as unverified; the defect was the
possible blocking requester, not the diagnostic classification.

## 5. Native requester suppression mechanisms investigated

The supported process-local mechanism is `struct Process.pr_WindowPtr`.
Setting it to `(APTR)-1` instructs AmigaDOS to return errors instead of opening
volume requesters for that process. It affects operations initiated by the
process, does not alter global Workbench preferences, assignments, or another
application's requester state.

This matches the AmigaOS Documentation Wiki's `AmigaDOS Data Structures`
description of `pr_WindowPtr`: `-1` returns an error from the initiating DOS
call, zero permits a requester, and the previous value must be restored. No
`SetProcWindow()` facility was required or exposed by the project's supported
NDK path, so direct process-local state management was selected.

An invocation-wide scope was selected rather than only wrapping CHECK's
`Open()`. This is proportionate because DefIconsCLI is a non-interactive CLI
and the same requestor risk exists in database, import, backup, resolver and
icon paths supplied by callers.

## 6. Selected implementation and rationale

`src/deficons_requester.c` provides:

- `deficons_requester_suppress()`
- `deficons_requester_restore()`

The outer production `main()` activates suppression before `ReadArgs` and all
filesystem/library operations, calls the implementation entry point, then
restores the process state. This covers every normal return path without
duplicating guards.

No database, icon, startup file, global preference or assignment is modified.

## 7. Process-state preservation and restoration

The helper records:

- the current process;
- its previous `pr_WindowPtr`;
- whether suppression was activated.

Restoration reassigns the exact previous value. A native regression test
verified nested suppression:

1. outer suppression changed the value to `(APTR)-1`;
2. nested suppression recorded `(APTR)-1`;
3. nested restoration retained outer suppression;
4. outer restoration recovered the original value.

Result: **PASS**.

## 8. Source files modified

- `src/deficons_requester.c`
- `src/deficons_requester.h`
- `src/main.c`
- `tests/native/test_requester_suppression.c`
- `Makefile`

The production logic is linked into the stock 68000 executable.

## 9. Before-and-after requester behaviour

Before:

- The A600 full CHECK required manual cancellation of the `System:` volume
  requester.
- The command could exceed its remote caller's timeout while the requester
  remained active.

After:

- `System:Prefs/Pointer` is reported as UNVERIFIED with DOS 218.
- CHECK continues through later recognition types.
- The caller receives the established CHECK result code.
- No manual requester interaction is required.

The correction was not accepted merely because an error was returned: WinUAE
and A600 screen text, job state and task state were inspected after completion.

## 10. Amigent screen inspection evidence

After WinUAE and physical A600 runs:

- `amiga_screen_text(find="volume")`: no matching front-screen text;
- `amiga_tasks(name="DefIconsCLI")`: no such task;
- each managed job completed with its final return code.

WinUAE full CHECK completed with all 124 types. The physical A600 full CHECK
completed in one bounded 30-second job request.

Result: **PASS**.

## 11. Shared command-path investigation

Invocation-wide suppression covers all command families that use DOS from the
DefIconsCLI process, including:

- INFO and CHECK icon resolution;
- TEST;
- LIST ICONS and related resolver access;
- SETICON, SETTOOL and ToolType commands;
- DELETEICON and transactional icon operations;
- IMPORT, EXPORT, database edit, BACKUP and RESTORE paths;
- explicit `DATABASE`, `FILE` and `OUTPUT` paths.

Native negative tests exercised unavailable input paths for `CHECK DATABASE=`
and `IMPORT INI FILE=`. Both returned DOS 218 and RC 10 without a requester.

No transaction algorithm or rollback behavior changed.

## 12. Host regression results

The complete `make test` suite passed before and after the final helper
extraction.

Targeted CHECK host regressions continue to classify:

- accessible tool as found;
- missing object as missing;
- inaccessible volume as unverified with its DOS error;
- relative tool as existing-policy unverified.

Result: **PASS**.

## 13. WinUAE requester regression matrix

| Scenario | Result |
|---|---|
| Existing accessible executable | PASS; found |
| Missing executable | PASS; existing DOS 205 diagnostic |
| Unavailable `System:` Default Tool | PASS; DOS 218, unverified, no requester |
| Unavailable command-line database volume | PASS; DOS 218, RC 10, no requester |
| Unavailable IMPORT input volume | PASS; DOS 218, RC 10, no requester |
| Full CHECK continuation | PASS; 124 types completed |
| Nested process-state restoration | PASS |

Missing-directory and unavailable-destination native fixtures were
**NOT TESTED** in this focused run; existing host and transaction tests cover
their established diagnostics and operations.

## 14. Physical A600 full CHECK results

Machine identity was verified as:

- A600
- `192.168.11.195`
- 68040/FPU, AmigaOS 3.2, Kickstart 47.111

The guest readback matched the host executable byte-for-byte.

Full CHECK results:

- 124 recognition types processed;
- 53 direct icons and 71 inherited types;
- `System:Prefs/Pointer` reported as UNVERIFIED, DOS 218;
- two existing malformed ToolType errors preserved;
- five existing unset-tool warnings preserved;
- RC 10 returned for those existing errors;
- no requester remained;
- no DefIconsCLI task remained.

Result: **PASS**.

## 15. Before-and-after execution timing

The original A600 run exceeded the prior Amigent request timeout and later
required manual requester cancellation; exact elapsed time was not retained.

The corrected A600 run completed during one bounded 30-second managed job.
An exact stopwatch value was not captured, so a numeric before/after comparison
is **NOT TESTED**.

## 16. Configuration integrity verification

The full CHECK reported `No files modified.`

Physical A600 active and persistent databases after the run were both
2,752 bytes with SHA-256:

`F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569`

This matches the documented Phase 2D baseline.

Result: **PASS**.

## 17. Final executable identity

- Version: DefIconsCLI 0.9.0
- CPU target: stock Motorola 68000
- Size: 182,532 bytes
- SHA-256:
  `27D1F4C336D0159C1B6DC036D7112D20A14EEB92765DE80CC1BFE50547FDECE5`
- A600 guest readback: byte-identical

## 18. Remaining limitations

- No exact elapsed-time measurement was captured.
- Missing-directory and unavailable-destination native requester cases were
  not exercised separately in this focused acceptance.
- The native process-state test validates AmigaOS 3.2 behavior on the tested
  WinUAE and A600-class environment; older unsupported AmigaOS versions were
  not retested.
- Physical Workbench visual and corrected recognition-rule acceptance remain
  unrelated Phase 2D gaps.

## 19. Final acceptance decision

**UNATTENDED CHECK REQUESTER HANDLING VERIFIED**

The original trigger was identified, process-local suppression was implemented
and state-restored, unavailable paths retain DOS 218 diagnostics, full CHECK
continued through every recognition type, host regressions passed, and focused
WinUAE and physical A600 acceptance completed without manual intervention.

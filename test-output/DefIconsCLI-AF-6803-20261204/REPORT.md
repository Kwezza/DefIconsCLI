# DefIconsCLI Amiga Forever SAFE release smoke report

**Date:** 2026-12-04  
**Overall result:** **PASS** for graceful refusal on AmigaOS 3.1  
**UNSAFE:** Not requested; no UNSAFE command was run

## Target and release

- Guest: `Copy of Amiga 4000`
- Explicit Amigent endpoint: `127.0.0.1:6803`
- Amigent daemon: protocol 6
- Kickstart: `40.68`
- Workbench library: `workbench.library 40.5`
- DOS library: `dos.library 40.3`
- CPU: `68030`
- Preflight `Echo DEFICONSCLI_PRECHECK_OK`: RC 0,
  stdout `DEFICONSCLI_PRECHECK_OK`
- Host binary:
  `C:\Amiga\Programming\DefIconsCLI\build\DefIconsCLI`
- Version provenance: DefIconsCLI 0.9.0, `$VER: DefIconsCLI 0.9
  (2.12.2026)`, source commit `912b765f0312a97175cda201e0412060930c50ab`
- Binary size: 207,200 bytes
- Binary SHA-256:
  `b22def4f036b6ab3297323bf0cdd262713c3644a3e0e14e465be9ab1f9384210`
- Fresh Amiga drawer:
  `RAM:DefIconsCLI-Smoke-20261204-121500`
- Uploaded binary readback matched the host hash byte-for-byte.

## Verified result

All four commands returned AmigaDOS RC 10 with the Workbench V47 requirement
and the message that no database or application operation was attempted.
A follow-up Shell `Echo` returned RC 0 after each case. The fixtures remained
byte-identical and the import output stayed absent.

The original harness required separate stderr capture and appended `*>` to
its AmigaDOS commands. With that form, the guest created no stderr file.
`LIST` and `CHECK` still reached the Workbench guard, while `TEST` and
`IMPORT INI` returned argument errors before the guard. The verification
rerun used the same release binary and byte-verified fixtures in
`RAM:DefIconsCLI-Review-73f4c76f`, with fully qualified fixture paths.
All four commands reached the guard through Amigent's combined `EXEC` capture.
For `TEST` and `IMPORT INI`, ordinary `>` redirection also captured the guard
diagnostic. Adding `*>` back to those same invocations reproduced the argument
errors, with no stderr file created.

For this guest's release smoke test, use combined output and assert the
Workbench diagnostic, RC 10, Shell responsiveness, and unchanged file state.
The original capture files and `evidence.json` document the first harness run.

## Case results and original captures

### LIST - PASS

```text
RAM:DefIconsCLI-Smoke-20261204-121500/DefIconsCLI LIST DATABASE=RAM:DefIconsCLI-Smoke-20261204-121500/deficons-124.prefs >RAM:DefIconsCLI-Smoke-20261204-121500/safe-01-list.stdout *>RAM:DefIconsCLI-Smoke-20261204-121500/safe-01-list.stderr
```

- RC: 10
- Stdout:

```text
DefIconsCLI: Error: Unsupported installed Workbench; V47 or later is required.
workbench.library V40.5; Exec V40.10; DOS V40.3
DefIconsCLI: Info: No database or application operation was attempted.
```

- Stderr: no separate file was created.
- Follow-up Echo RC: 0, output `DEFICONSCLI_LIST_FOLLOWUP_OK`
- Classification: PASS. The original capture contains the Workbench guard
  diagnostic and the Shell returned control. The rerun confirmed the same result.
- Exact stdout: [safe-01-list.stdout](safe-01-list.stdout), 198 bytes, SHA-256
  `a26dac6a30fe44a918a4ec90347b6a52bd89b87dcac01f9b9b76c1581e27ab6d`

### CHECK - PASS

```text
RAM:DefIconsCLI-Smoke-20261204-121500/DefIconsCLI CHECK DATABASE=RAM:DefIconsCLI-Smoke-20261204-121500/deficons-124.prefs >RAM:DefIconsCLI-Smoke-20261204-121500/safe-02-check.stdout *>RAM:DefIconsCLI-Smoke-20261204-121500/safe-02-check.stderr
```

- RC: 10
- Stdout: exactly the same 3-line Workbench diagnostic shown for LIST.
- Stderr: no separate file was created.
- Follow-up Echo RC: 0, output `DEFICONSCLI_CHECK_FOLLOWUP_OK`
- Classification: PASS. The original capture contains the Workbench guard
  diagnostic and the Shell returned control. The rerun confirmed the same result.
- Exact stdout: [safe-02-check.stdout](safe-02-check.stdout), 198 bytes, SHA-256
  `a26dac6a30fe44a918a4ec90347b6a52bd89b87dcac01f9b9b76c1581e27ab6d`

### TEST - PASS

```text
RAM:DefIconsCLI-Smoke-20261204-121500/DefIconsCLI TEST notes.txt EXPECT text >RAM:DefIconsCLI-Smoke-20261204-121500/safe-11-test.stdout *>RAM:DefIconsCLI-Smoke-20261204-121500/safe-11-test.stderr
```

- RC: 10
- Stdout: `DefIconsCLI: Error: Invalid command-line arguments.` followed by
  the exact 3,626-byte usage text.
- Stderr: no separate file was created.
- Follow-up Echo RC: 0, output `DEFICONSCLI_TEST_FOLLOWUP_OK`
- Classification: PASS on rerun. The original `*>` capture hit `ReadArgs`
  before the guard. Combined `EXEC` capture and ordinary `>` both returned
  RC 10 with the Workbench V47 diagnostic.
- Exact stdout: [safe-11-test.stdout](safe-11-test.stdout), 3,626 bytes,
  SHA-256
  `0cbdbf9f3164df863283a541f01b2fd32edaad9c14e6fd63cd8d196c3669174f`

### IMPORT INI - PASS

```text
RAM:DefIconsCLI-Smoke-20261204-121500/DefIconsCLI IMPORT INI FILE=flac.ini DATABASE=deficons-124.prefs LAST OUTPUT=import-output.prefs >RAM:DefIconsCLI-Smoke-20261204-121500/safe-12-import.stdout *>RAM:DefIconsCLI-Smoke-20261204-121500/safe-12-import.stderr
```

- RC: 10
- Stdout: `DefIconsCLI: Error: Invalid command-line arguments.` followed by
  the exact 3,626-byte usage text.
- Stderr: no separate file was created.
- Follow-up Echo RC: 0, output `DEFICONSCLI_IMPORT_FOLLOWUP_OK`
- Classification: PASS on rerun. The original `*>` capture hit `ReadArgs`
  before the guard. Combined `EXEC` capture and ordinary `>` both returned
  RC 10 with the Workbench V47 diagnostic.
- Exact stdout: [safe-12-import.stdout](safe-12-import.stdout), 3,626 bytes,
  SHA-256
  `0cbdbf9f3164df863283a541f01b2fd32edaad9c14e6fd63cd8d196c3669174f`
- `RAM:DefIconsCLI-Smoke-20261204-121500/import-output.prefs` was absent
  after the case.

## Before/after integrity

| File | Expected SHA-256 | Final SHA-256 | Result |
|---|---|---|---|
| Binary | `b22def4f036b6ab3297323bf0cdd262713c3644a3e0e14e465be9ab1f9384210` | same | unchanged |
| `deficons-124.prefs` | `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba` | same | unchanged |
| `flac.ini` | `4090566e31ef93d650bdbcd7be623fb662ca7cb355ed0f66e7b842d5975d9485` | same | unchanged |
| `notes.txt` | `4c07fcf7c29d08777aba498b0d7a0ddd5aee3be38d49aaaff25ec18d1ec5170e` | same | unchanged |

Installed paths `ENV:deficons.prefs`, `ENVARC:deficons.prefs`, and
`SYS:Prefs/Env-Archive/deficons.prefs` were absent both before and after.
No installed database could therefore have changed.

No timeout or connection loss occurred. Guest uptime advanced from 584 to 898
seconds, and final Kickstart/CPU remained 40.68/68030. No crash/reset evidence
was observed, and no reset was performed.

The structured evidence from the original capture run is in
[evidence.json](evidence.json).

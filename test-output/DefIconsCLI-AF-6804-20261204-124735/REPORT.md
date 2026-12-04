# DefIconsCLI graceful-refusal smoke report

**Date:** 2026-12-04  
**Overall result:** **PASS** for graceful refusal on Workbench 2.x (2.04) with
a Kickstart 3.1 ROM (40.63)  
**UNSAFE:** Not used  
**Reset:** Not used

## Target identity

The requested Amiga Forever guest was addressed explicitly at
`127.0.0.1:6804` with the installed Python Amigent 1.6.0 client. The saved
default Amiga at port 6801 was not used. The endpoint returned Amigent protocol
6 and matched the supplied guest baseline:

- CPU: 68000
- Workbench label: **Workbench 2.x (2.04)**
- `Version`: `Kickstart version 40.63. Workbench version 37.67`
- Kickstart ROM: Kickstart 3.1, version 40.63
- `Version workbench.library`: `workbench.library version 40.5`
- `Version dos.library`: `dos.library version 40.3`
- `Echo DEFICONSCLI_6804_PRECHECK_OK`: RC 0,
  `DEFICONSCLI_6804_PRECHECK_OK`

The endpoint and mixed Workbench/ROM baseline were therefore unambiguous
before staging. No writes were made during identity verification.

## Release and staging

- Host binary:
  `C:\Amiga\Programming\DefIconsCLI\build\DefIconsCLI`
- Expected and actual host SHA-256:
  `b22def4f036b6ab3297323bf0cdd262713c3644a3e0e14e465be9ab1f9384210`
- Fresh disposable guest drawer:
  `RAM:DefIconsCLI-AF-6804-20261204-124735`
- All writes were confined to that RAM drawer.

Each uploaded file was read back through Amigent and verified:

| Guest file | Length | SHA-256 | Readback |
|---|---:|---|---|
| `DefIconsCLI` | 207,200 | `b22def4f036b6ab3297323bf0cdd262713c3644a3e0e14e465be9ab1f9384210` | identical |
| `deficons-124.prefs` | 2,752 | `3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba` | identical |
| `flac.ini` | 157 | `4090566e31ef93d650bdbcd7be623fb662ca7cb355ed0f66e7b842d5975d9485` | identical |
| `notes.txt` | 70 | `4c07fcf7c29d08777aba498b0d7a0ddd5aee3be38d49aaaff25ec18d1ec5170e` | identical |

## Smoke-test method

All four cases used fully qualified guest paths and Amigent EXEC combined
capture directly. No `>` or `*>` redirection was needed. Each invocation was
followed by a separate Shell `Echo`.

The shared combined output for all four cases was:

```text
DefIconsCLI: Error: Unsupported installed Workbench; V47 or later is required.
workbench.library V40.5; Exec V40.10; DOS V40.3
DefIconsCLI: Info: No database or application operation was attempted.
RAM:DefIconsCLI-AF-6804-20261204-124735/DefIconsCLI failed returncode 10
```

### LIST — PASS

```text
RAM:DefIconsCLI-AF-6804-20261204-124735/DefIconsCLI LIST DATABASE=RAM:DefIconsCLI-AF-6804-20261204-124735/deficons-124.prefs
```

- RC: 10
- Workbench V47 requirement: present
- No-operation diagnostic: present
- Follow-up: `Echo DEFICONSCLI_LIST_FOLLOWUP_OK`
- Follow-up RC/output: 0 / `DEFICONSCLI_LIST_FOLLOWUP_OK`
- Classification: **PASS**

### CHECK — PASS

```text
RAM:DefIconsCLI-AF-6804-20261204-124735/DefIconsCLI CHECK DATABASE=RAM:DefIconsCLI-AF-6804-20261204-124735/deficons-124.prefs
```

- RC: 10
- Workbench V47 requirement: present
- No-operation diagnostic: present
- Follow-up: `Echo DEFICONSCLI_CHECK_FOLLOWUP_OK`
- Follow-up RC/output: 0 / `DEFICONSCLI_CHECK_FOLLOWUP_OK`
- Classification: **PASS**

### TEST — PASS

```text
RAM:DefIconsCLI-AF-6804-20261204-124735/DefIconsCLI TEST RAM:DefIconsCLI-AF-6804-20261204-124735/notes.txt EXPECT text
```

- RC: 10
- Workbench V47 requirement: present
- No-operation diagnostic: present
- Argument error: absent
- Follow-up: `Echo DEFICONSCLI_TEST_FOLLOWUP_OK`
- Follow-up RC/output: 0 / `DEFICONSCLI_TEST_FOLLOWUP_OK`
- Classification: **PASS**

### IMPORT INI — PASS

```text
RAM:DefIconsCLI-AF-6804-20261204-124735/DefIconsCLI IMPORT INI FILE=RAM:DefIconsCLI-AF-6804-20261204-124735/flac.ini DATABASE=RAM:DefIconsCLI-AF-6804-20261204-124735/deficons-124.prefs LAST OUTPUT=RAM:DefIconsCLI-AF-6804-20261204-124735/import-output.prefs
```

- RC: 10
- Workbench V47 requirement: present
- No-operation diagnostic: present
- Argument error: absent
- Follow-up: `Echo DEFICONSCLI_IMPORT_FOLLOWUP_OK`
- Follow-up RC/output: 0 / `DEFICONSCLI_IMPORT_FOLLOWUP_OK`
- Import output after the test: absent (`object not found`)
- Classification: **PASS**

## Final integrity and safety checks

The executable and all three staged input files retained their original
lengths and SHA-256 hashes after the four cases.

The following installed database paths were checked read-only both before and
after and were absent in both checks:

- `ENV:deficons.prefs`
- `ENVARC:deficons.prefs`
- `SYS:Prefs/Env-Archive/deficons.prefs`

No installed database could therefore have changed. The final Shell probe
`Echo DEFICONSCLI_FINAL_SHELL_OK` returned RC 0 and
`DEFICONSCLI_FINAL_SHELL_OK`. Guest uptime advanced from 663 to 739 seconds,
the daemon remained connected, Kickstart remained 40.63, and CPU remained
68000.

No connection loss, crash, or reset occurred. No UNSAFE command was run, and no
installed ENV, ENVARC, SYS, LIBS, or DEVS data was modified.

## Conclusion

**PASS for graceful refusal on this Workbench 2.x (2.04) and Kickstart 3.1
(40.63) setup.** All requested commands stopped with RC 10 at the explicit
Workbench V47 guard, returned control to the Shell, left the staged inputs
byte-identical, and created no import output.

The complete machine-readable evidence is in [evidence.json](evidence.json).

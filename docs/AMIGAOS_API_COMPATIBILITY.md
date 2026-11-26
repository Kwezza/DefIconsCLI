# AmigaOS API compatibility audit

**Historical audit:** This is the 24 November 2026 API inventory; later
commands, including native TEST, add dependencies not covered here. Consult
[project status](PROJECT_STATUS.md) and production source for current policy
and API requirements.

Date: 24 November 2026

## Scope and conclusion

This audit covers the production Amiga executable built from `src/`. The
host-only JSON utilities are outside the Amiga runtime surface.

The production executable uses `dos.library`, `exec.library` and
`icon.library`. It opens `workbench.library` only to inspect public
`struct Library` version fields; it calls no Workbench function-table entry.

The accidental unconditional `dos.library/ErrorOutput()` dependency has been
removed. The central adapter in `deficons_diagnostics.c` now calls
`ErrorOutput()` only when the loaded DOS library is V47 or newer, falls back to
flushed C `stderr` otherwise, and never closes a borrowed Shell handle.
`Output()` remains limited to command data and human-readable stdout reports.

The other DOS vectors require V30 or V36. The icon calls are present in the
Kick 1.3-era `icon.library` prototypes (V34-era API); the application opens
`icon.library` without a minimum and handles failure explicitly. The SETICON
and SETTOOL policy still intentionally requires `icon.library` V44.

This audit does not change the official Workbench V47 minimum or claim full
AmigaOS 3.1 support. The production Workbench check and `UNSAFE` behaviour
remain intentional.

## Authoritative references

- AmigaOS 3.2 Autodocs:
  [dos.library](https://developer.amigaos3.net/autodocs/dos.library),
  [exec.library](https://developer.amigaos3.net/autodocs/exec.library),
  [icon.library](https://developer.amigaos3.net/autodocs/icon.library).
- [`ErrorOutput`](https://developer.amigaos3.net/autodocs/dos.library/ErrorOutput.html)
  is explicitly marked `(V47)`.
- [`ReadArgs`](https://developer.amigaos3.net/autodocs/dos.library/ReadArgs.html),
  [`GetArgStr`](https://developer.amigaos3.net/autodocs/dos.library/GetArgStr.html),
  [`FreeArgs`](https://developer.amigaos3.net/autodocs/dos.library/FreeArgs.html),
  [`AllocDosObject`](https://developer.amigaos3.net/autodocs/dos.library/AllocDosObject.html),
  [`NameFromLock`](https://developer.amigaos3.net/autodocs/dos.library/NameFromLock.html),
  [`SameLock`](https://developer.amigaos3.net/autodocs/dos.library/SameLock.html)
  and [`Flush`](https://developer.amigaos3.net/autodocs/dos.library/Flush.html)
  are marked `(V36)`.
- The VBCC Amiga NDK's `include/pragmas/dos_pragmas.h` maps `Output` to
  offset `-60`, `VFPrintf`/`FPrintf` to `-354`, `ReadArgs` to `-798`, and
  `ErrorOutput` to `-1134`. The offset split is consistent with the autodoc
  introduction versions.
- The VBCC Kick 1.3 prototype set (`dos_protos.h 34.106`,
  `icon_protos.h 34.106`) contains every production base DOS V34 call and
  `GetDiskObject`/`FreeDiskObject`, but does not contain the V36 DOS APIs or
  `ErrorOutput`.

## DOS library inventory

| Function | Minimum DOS version | Earliest OS release | Production call sites | Assessment and compatible handling |
|---|---:|---|---|---|
| `Open` | V30 | AmigaOS 1.0 | `main.c:109`, `deficons_check_amiga.c:24`, `deficons_import_amiga.c:84,482,557`, `icon_resolver_amiga.c:386`, `icon_clone_amiga.c:363,370,442,449` | Intentional file I/O. All failure paths are checked. |
| `Close` | V30 | AmigaOS 1.0 | `main.c:119,158`, `deficons_check_amiga.c:27`, `deficons_import_amiga.c:96,127,141,504,515,519,578,617`, `icon_clone_amiga.c:306`, `icon_resolver_amiga.c:400` | Intentional; results are checked where data integrity depends on them. |
| `Read` | V30 | AmigaOS 1.0 | `main.c:128`, `deficons_import_amiga.c:104,494,510`, `icon_clone_amiga.c:335,382` | Intentional bounded input. |
| `Write` | V30 | AmigaOS 1.0 | `main.c:77`, `deficons_import_amiga.c:461`, `icon_clone_amiga.c:393` | Intentional bounded output. |
| `Output` | V30 | AmigaOS 1.0 | `main.c:845`, `deficons_import_amiga.c:956,998,1005,1023,1032,1037,1195` | Intentional stdout only. No diagnostics use this handle directly after the fix. |
| `DeleteFile` | V30 | AmigaOS 1.0 | `deficons_import_amiga.c:621,625,637`; `icon_clone_amiga.c:641,655,667,681,1066,1080,1116,1129` | Intentional transactional cleanup. |
| `Rename` | V30 | AmigaOS 1.0 | `deficons_import_amiga.c:595`; `icon_clone_amiga.c:626,1043,1052,1092` | Intentional commit/rollback primitive. |
| `Lock` | V30 | AmigaOS 1.0 | `deficons_import_amiga.c:218,226,272,276,277,319,439`; `icon_resolver_amiga.c:103,402`; `icon_clone_amiga.c:69,171,277,536,601,789,1112` | Intentional object identity and directory checks. |
| `UnLock` | V30 | AmigaOS 1.0 | Same Lock sites | Intentional; locks are conditionally paired. |
| `Examine` | V30 | AmigaOS 1.0 | `icon_clone_amiga.c:186,802` | Intentional metadata lookup. |
| `ExNext` | V30 | AmigaOS 1.0 | `icon_clone_amiga.c:194` | Intentional type-icon directory scan. |
| `CreateDir` | V30 | AmigaOS 1.0 | `deficons_import_amiga.c:432`; `icon_clone_amiga.c:528` | Intentional private transaction directories. |
| `IoErr` | V30 | AmigaOS 1.0 | `main.c:83,112,131,875`; all Amiga DOS error handlers | Intentional diagnostic error capture. |
| `DateStamp` | V30 | AmigaOS 1.0 | `deficons_import_amiga.c:415`; `icon_clone_amiga.c:509` | Intentional transaction-name seed. No DOS V47 dependency. |
| `FPrintf` / `VFPrintf` vector | V36 | AmigaOS 2.0 | `deficons_import_amiga.c` stdout-report sites; `WB31Probe.c` diagnostics | Intentional stdout formatting. Diagnostics no longer call the vector. A previously obtained `Output()` handle works on DOS V40.3. |
| `AllocDosObject` | V36 | AmigaOS 2.0 | `icon_clone_amiga.c:178,795` | Intentional allocation of `FileInfoBlock`; V36 is below the supported and tested OS 3.x floor. |
| `FreeDosObject` | V36 | AmigaOS 2.0 | `icon_clone_amiga.c:190,206,221,227,811` | Paired with `AllocDosObject`. |
| `Flush` | V36 | AmigaOS 2.0 | `main.c:873`; `deficons_import_amiga.c:567`; `icon_clone_amiga.c:405` | Intentional commit/output durability. Return values are checked. |
| `NameFromLock` | V36 | AmigaOS 2.0 | `icon_clone_amiga.c:35`; `icon_resolver_amiga.c:110,410` | Intentional canonical path resolution; length-limited buffers. |
| `SameLock` | V36 | AmigaOS 2.0 | `deficons_import_amiga.c:232,283,289` | Intentional alias protection. |
| `GetArgStr` | V36 | AmigaOS 2.0 | `main.c:311` | Intentional parser input lifetime support. |
| `ReadArgs` | V36 | AmigaOS 2.0 | `main.c:312` | Intentional CLI parser; all allocated arguments are freed. |
| `FreeArgs` | V36 | AmigaOS 2.0 | `main.c` all parser exits and `:701` | Paired with successful `ReadArgs`. |
| `ErrorOutput` | V47 | AmigaOS 3.2 | `deficons_diagnostics.c` behind a DOS V47 guard | Native diagnostics. The unguarded historical dependency caused a Guru on DOS V40.3 before `FPrintf` was entered. Supported DOS uses the process error-output handle; older DOS falls back to C `stderr`. |

`SelectErrorOutput` does not occur in the production source, the VBCC NDK
prototype set, or the DOS pragma vector table. There is no compatibility
action for that name.

On the tested AmigaOS 3.2 Shell, ordinary `>` redirection is applied to both
`Output()` and `ErrorOutput()`. Separate data and diagnostics require Shell
syntax such as `>data *>errors`. The `*>` spelling was natively verified; Unix
`2>` is not equivalent. This is Shell behavior rather than an INI serialization
defect.

## Exec library inventory

| Function | Minimum Exec version | Earliest OS release | Call sites | Assessment |
|---|---:|---|---|---|
| `OpenLibrary` | V30 | AmigaOS 1.0 | `deficons_workbench_amiga.c:22`; `icon_resolver_amiga.c:50` | Intentional. Workbench is opened with version zero to inspect any installed version. Icon operations handle a failed open. |
| `CloseLibrary` | V30 | AmigaOS 1.0 | `deficons_workbench_amiga.c:30`; `icon_resolver_amiga.c:59` | Intentional and paired. No library base is used after close. |

The V36 note in the `OpenLibrary` Autodoc concerns safe disk-library opening
from Tasks. DefIconsCLI is an AmigaDOS Process, so the note does not impose a
new executable vector requirement.

## Icon library inventory

| Function | Minimum icon version | Earliest OS release | Call sites | Assessment |
|---|---:|---|---|---|
| `GetDiskObject` | V34 | AmigaOS 1.3 | `icon_resolver_amiga.c:456`; `icon_clone_amiga.c:756,831,989` | Intentional read path. All returned objects are checked and freed. The function is present in the Kick 1.3 NDK prototype set. |
| `FreeDiskObject` | V34 | AmigaOS 1.3 | `icon_resolver_amiga.c:468,480,492`; `icon_clone_amiga.c:771,776,841,1015,1023,1108` | Paired with successful `GetDiskObject`. NULL is not passed on pre-V44 libraries. |

No `icon.library` V44 write/tag API is called directly. The V44 minimum in
`icon_mutation_library_version_supported()` remains an intentional policy
guard for SETICON/SETTOOL icon-format behaviour.

## Workbench library inventory

DefIconsCLI calls only `exec.library/OpenLibrary("workbench.library", 0)`
and reads `lib_Version`/`lib_Revision` before `CloseLibrary`. It invokes no
Workbench API function. Requesting version zero is intentional because the
purpose is version detection, and the official DefIconsCLI V47 policy is
applied afterward by `deficons_workbench_decide()`.

## C runtime diagnostics

`deficons_diagnostic_printf()` in `deficons_diagnostics.c` is the single
production diagnostic adapter. It validates its format, calls
`vfprintf(stderr, ...)`, checks `ferror(stderr)`, and returns `-1` on
failure. It does not fall back to `Output()`, so an unavailable or invalid
DOS error stream cannot redirect diagnostics into LIST/JSON data.

The Workbench compatibility path still writes directly to C `stderr` through
the testable `deficons_workbench_print_diagnostic()` interface. The OS 3.1
Shell tested here merged C `stderr` and stdout under `>file`; that is
shell/runtime redirection behaviour, not a production `Output()` fallback.

## Call-chain findings

On a pre-V47 Workbench, a valid command proceeds through:

1. `ReadArgs`.
2. Workbench version detection.
3. The UNSAFE decision.
4. C `stderr` warning and `ferror(stderr)`.
5. The requested command.

The original valid IMPORT path then performed an unconditional “using
database” diagnostic, which entered `ErrorOutput()` and could crash DOS V40
before `FPrintf()`. The valid explicit-database LIST FLAT path did not enter
the diagnostic adapter on success. Therefore `ErrorOutput()` is confirmed as
the cause of the standalone probe and a reachable production dependency for
IMPORT/error cases, but it was not sufficient evidence for the earlier LIST
crash. The corrected executable's successful LIST retest establishes the
runtime result without attributing every prior illegal instruction solely to
the removed vector.

## Runtime version checks

- Workbench V47: checked before database, icon, JSON or mutation work.
- `UNSAFE`: bypasses only the Workbench policy for one invocation.
- icon.library V44: checked before SETICON/SETTOOL.
- DOS V47: no longer required at runtime.
- DOS V36 APIs: guaranteed by the official Workbench V47 configuration and
  by the AmigaOS 3.1 UNSAFE test environment (DOS V40).

There is no requirement to add runtime checks for vectors below V36 because
the advertised minimum is V47 and `UNSAFE` is explicitly not a compatibility
promise. Adding scattered version checks would obscure the existing policy.

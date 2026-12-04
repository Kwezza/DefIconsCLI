# DefIconsCLI v1.0 68000 Compatibility Corrections Report

Date: 4 December 2026

## Scope

This report records the corrective maintenance pass for the three identified
68000 release concerns. It does not claim a repeat of the complete 68000
compatibility matrix.

## Workstream A: Automatic stack safety

- **Observed defect:** The historical 16 KB `Execute` CHECK workload lost
  Amigent connectivity and the guest restarted.
- **Root cause:** The prior conditional build declaration was not compiled
  by the inspected VBCC build because `__AMIGA__` was not emitted for the
  declaration.
- **Correction:** `src/main.c` now declares the documented unconditional
  externally linked VBCC form `size_t __stack = 65536UL;`.
- **Compiler evidence:** A VBCC assembly probe emitted public `___stack`
  in the `DATA` section with `dc.l 65536`. A direct vlink trace linked
  `startup.o` against `___stack`, with the definition also provided by
  `main.o` and the VBCC startup/VC library stack support.
- **Host verification:** The Motorola 68000 clean build completed.
- **Native verification:** A temporary 68000 stack probe reported
  `TASK_STACK_SIZE=65536` after entering `main()` both from a 16 KB Shell
  and from a conventional 4 KB Shell. The 16 KB and 4 KB invoking Shell
  task records remained 4096 bytes allocated after the probe and workload.
- **Representative workload:** Direct normal-Shell invocation of
  `DefIconsCLI CHECK ALL QUIET` completed from the 4 KB Shell and returned
  the established RC 10 result set (2 errors, 2 warnings, 2 unverified
  findings) with no recovery artifacts.
- **Execute isolation:** The historical guest restarts occurred through
  `Execute`; that method was not repeated. Native direct-Shell invocation
  distinguished successful application execution from Execute/transport
  infrastructure behavior.
- **Classification:** PASS for automatic 64 KB VBCC application stack
  enlargement from 16 KB and 4 KB invoking Shells.

## Workstream B: CLONEICON SAVE lazy ENV

- **Observed defect:** The persistent icon stage could make the active icon
  appear through lazy `ENV:` while the following copy returned DOS 203.
- **Root cause:** CLONEICON always attempted a separate active copy after the
  persistent copy, without verifying whether lazy materialisation already
  supplied the complete intended icon.
- **Correction:** `src/icon_clone.c`, `src/icon_clone.h` and
  `src/icon_clone_amiga.c` now support a complete semantic verification callback.
  After the persistent stage, SAVE verifies the source against the active
  destination and skips the redundant active copy only when it matches exactly.
  A mismatched active icon is not accepted and falls back to an explicit
  verified active write.
- **Existing mechanism reused:** Semantic DiskObject verification and destination
  overwrite protection already used by icon mutations.
- **Host verification:** Focused lazy-materialisation and corrupt-icon cases
  pass; existing overwrite and failure regressions pass.
- **Native verification:** WinUAE 68000 exercised one disposable `flac`
  recognition type with no `ENV:Sys/def_flac.info` or
  `ENVARC:Sys/def_flac.info` before one direct-Shell
  `CLONEICON TYPE=flac SAVE` operation. The command reported the persistent
  and active results saved/updated and verified. Both downloaded 478-byte
  dedicated icons matched the source by complete file bytes and SHA-256
  `D66B2F0677C3CC3AD19836E5DBC6D675E733E892A7FA1A4BDCF635411E197980`.
- **Environment restoration:** Both temporary dedicated icons were deleted,
  the original recognition database was restored to ENV and ENVARC, and
  `flac` was unknown afterward. Independent final ENV and ENVARC database
  copies matched the original SHA-256
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`;
  CHECK ALL reported 124 types and zero recovery artifacts.
- **Classification:** PASS for native CLONEICON SAVE lazy-ENV behavior.

## Workstream C: Active-only RESTORE lazy ENV

- **Observed defect:** An explicit active database destination could bypass
  the existing lazy-ENV active shadow transaction.
- **Root cause:** Transaction selection depended on whether
  `explicit_database_path` was supplied rather than on the actual resolved
  destination.
- **Correction:** `src/deficons_backup_amiga.c` detects the installed active
  destination by `SameLock` or physical/filename identity and enables the
  direct active-shadow route for that destination, including explicit
  `DATABASE=ENV:DefIcons.prefs`. Ordinary explicit destinations remain on the
  staged file route.
- **Native verification:** The explicit active-only RESTORE returned RC 0,
  restored 2,752 bytes and did not return DOS 203 or leave recovery artifacts.
  A disposable explicit `RAM:` destination also returned RC 0.
- **Environment restoration:** Independent original ENV and ENVARC copies were
  restored byte-for-byte. Host SHA-256 for both original and final files is
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`.
  Post-restoration CHECK retained the original zero-recovery-artifact state.
- **Classification:** PASS for explicit active/ordinary-host transaction paths;
  genuine physical lazy-write fault cases remain covered by existing suites.

## Build and test results

- Production build: `build/DefIconsCLI`
- Final size: 214,280 bytes
- SHA-256:
  `A6B1A7341B46DCABF56FC4973B40CC49A4DF7FF50B4A48943EC1D582B905824F`
- Amiga `$VER`: `DefIconsCLI 1.0 (4.12.2026)`
- Host `make test`: PASS.
- Host backup/restore suite: 50/50 PASS.
- Host icon-clone suite: PASS, including lazy-materialisation success and
  corrupt-materialisation rejection.
- Native target: WinUAE at `127.0.0.1:6801`; 68000, no FPU, AmigaOS 3.2,
  Kickstart 47.102, Workbench 47.5.
- Native normal 65,536-byte CHECK: completed with RC 10 from the existing
  2-error/2-warning/2-unverified findings, with zero recovery artifacts.
- Native 16 KB and 4 KB direct-Shell stack probes: application stack enlarged
  to 65,536 bytes; invoking Shell task stack remained unchanged.
- Native 4 KB direct-Shell `CHECK ALL QUIET`: completed with RC 10 and the
  same established findings.
- Native `CLONEICON TYPE=flac SAVE`: PASS, with both icon scopes matching the
  source and original configuration restored afterward.
- Native 4,096-byte Execute probe: guest restart remains untested via Execute
  after the earlier transport/guest interruption; no repeated Execute probe
  was performed.
- Native explicit active-only and RAM RESTORE: RC 0.

## Documentation and limitations

Updated relevant sections of the manual, command reference, technical
reference, project status and changelog. The historical 68000 compatibility
report remains preserved.

Execute 4 KB invocation remains untested after the earlier guest
interruptions because that execution method was isolated and not repeated.
Direct 4 KB and 16 KB Amiga Shell invocation is independently verified.
Native CLONEICON lazy-ENV behaviour was successfully exercised and restored.
No physical A600 operation was performed.

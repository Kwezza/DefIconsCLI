# DefIconsCLI 1.0 pre-release corrections

Date: 4 December 2026

## Baseline and build

- Initial revision: `99d67215daa0f8f07b63c00c80383b9118f325ab`.
- Initial worktree: modified `CHANGELOG.md`, `README.md`,
  `docs/PROJECT_STATUS.md`, `src/deficons_version.h` and `src/main.c`;
  untracked `LICENSE`, manual and verification report.
- Final Git revision: unchanged; corrections remain in the working tree.
- Final worktree: the pre-existing 1.0/licence/manual edits remain alongside
  the intended correction, test and documentation changes. Generated host
  executables and the disposable A600 RAM directory were removed.
- Final production build: 214,000 bytes, SHA-256
  `A1B42E945267A0479043C0CE0887B19FA20348DB493F31BDFC6D8A0F8500E65E`.
- Embedded version: `$VER: DefIconsCLI 1.0 (4.12.2026)`;
  reports use `1.0.0`.
- A clean plain `make` built the production executable with `-cpu=68000`.
  `make all` succeeded and a following build reported no work.
- Full `make test` passed.

## Corrections

### VERBOSE parsing

- Problem: unquoted `LIST VERBOSE` selected the plain list and
  `CHECK VERBOSE` was rejected.
- Root cause: `VERBOSE/S` in the ReadArgs template supplied a switch while
  LIST ignored it and CHECK accepted that switch only after `ALL`.
- Correction: command-specific validation now maps the switch to LIST
  verbose mode and to detailed CHECK, while rejecting unsupported
  switch/mode combinations.
- Source/tests: `src/main.c`, `tests/run_recognition_winuae.py`,
  `tests/DefIconsCLI_68000_Test.script`.
- Tests: plain, quoted and unquoted A600 output checks; verbose field
  assertions; CHECK and CHECK ALL completion assertions. Quoted and
  unquoted output was byte-identical.
- Result: PASS.

### RESTORE cleanup

- Problem: successful explicit-destination RESTORE printed a DOS 205
  held-original warning although no held file remained.
- Root cause: the success path deleted the held original and then called
  shared cleanup, which attempted the same deletion again.
- Correction: retain the single cleanup pass and remove the duplicate
  deletion.
- Source/tests: `src/deficons_backup_amiga.c`,
  `tests/test_backup_restore.c`.
- Tests: host transaction matrix, including 49/49 BACKUP/RESTORE cases;
  A600 DRYRUN, existing RAM: destination and new RAM: destination.
  Restored files were byte-identical and no cleanup warning occurred.
- Result: PASS.

### Default Make goal

- Problem: plain `make` selected a direct-test object before `all`.
- Correction: `.DEFAULT_GOAL := all`.
- Source: `Makefile`.
- Tests: clean plain build, explicit `make all`, incremental no-op build.
- Result: PASS.

### Command reports

- Problems: BACKUPICON reported APPLY/SAVE labels and an active-target
  label; Tool Type commands used "Set Default Tool"; refused reports
  claimed values were not set; DELETEICON no-op claimed an update;
  TEST UNSAFE said "Unsupported command".
- Correction: report immediate backup scope/source/destination; provide
  SET/DELETE Tool Type headings; say unknown refused values were not
  established; identify DELETEICON no-ops; and explain that TEST does
  not support UNSAFE.
- Source: `src/commands.c`, `src/main.c`.
- Tests: A600 BACKUPICON, refused SETTOOL/SETTOOLTYPE, DELETEICON no-op,
  TEST UNSAFE, and host mutation/report dependencies.
- Result: PASS.

### REPLACE refusal diagnostics

- Problem: icon mutations refused without REPLACE reported only
  `<command> failed`.
- Correction: existing-destination refusals now identify the command and
  type, instruct the user to specify REPLACE and state that nothing
  changed. The same safety rule remains active during DRYRUN.
- Source: `src/icon_mutation.c`, `src/commands.c`,
  `tests/test_icon_mutation.c`.
- Tests: DRYRUN refusal and DRYRUN REPLACE success for SETTOOL and
  SETTOOLTYPE; type-without-icon no-op; CLONEICON overwrite refusal;
  DELETEICON REPLACE rejection.
- Result: PASS.

### Version and licence

- Verified: `$VER`, program reports, built-in HELP, README, manual and
  project status identify version 1.0 / 1.0.0 consistently.
- Verified: `LICENSE`, README and manual use the existing MIT License
  text and Kerry Thompson copyright.
- Result: PASS.

## Documentation

Updated the affected manual, command reference, project status and
changelog. README already contained the corrected version and licence
information. The historical verification report was preserved.

## Test scope

- Host: full `make test` passed, including 49 BACKUP/RESTORE filesystem
  tests and all icon mutation tests.
- A600: identity verified as `192.168.11.195`, AmigaOS 3.2, 68040, 64 MB
  Fast RAM. All writes were confined to
  `RAM:DefIconsCLI-V1-Corrections`. Read-only/DRYRUN parsing and reporting,
  plus explicit RAM: RESTORE, passed.
- WinUAE: NOT TESTED because no WinUAE machine was registered.
- Installed APPLY/SAVE, reboots, full 120-example manual replay, complete
  hardware acceptance and AmigaGuide/plain-text generation were not
  repeated; the changes were covered by focused source, host and
  disposable native tests, and this exercise relies on the cited
  historical evidence for unaffected behavior.
- A real injected cleanup failure remains a warning-only reported state;
  existing host rollback/failure tests still pass.

## Conclusion

The defects targeted by this exercise are corrected and verified. This
pass does not constitute new end-to-end acceptance of unaffected
functionality; existing historical acceptance evidence remains scoped to
its identified builds. The source is ready for final release packaging.

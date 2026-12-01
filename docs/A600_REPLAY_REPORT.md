# DefIconsCLI 0.8.0 release acceptance

## Phase 2 · Real A600 workload replay

**PASS · 1 December 2026.** The physical A600 completed all 29 SAVEs with AmigaDOS return code 0. Independent DiskObject readbacks confirmed all intended Default Tools and preserved artwork, Tool Types, stack, icon type and layout in both `ENVARC:Sys` and `ENV:Sys`. The replay created 26 dedicated icons and performed three replacements. No SAVE returned DOS error 203. The A600 was left in the verified replay configuration.

**Phase 3 readiness.** The A600 is ready for Phase 3 under its separate acceptance prompt. Phase 3 has not started.

## Production executable and host regression

- Repository branch `main` at commit `c724101585fb2aa1ff2427da76b11a308d6297b2`. The production build used the existing working tree on that commit. Pre-existing uncommitted source edits covered `src/commands.c`, `src/deficons_check.c`, `src/deficons_check.h`, `src/deficons_workbench.h`, `src/icon_clone_amiga.c`, `src/icon_clone_amiga.h`, `src/icon_mutation.c`, `src/icon_mutation.h` and `src/main.c`. The Makefile, tests and documentation also had pre-existing changes. [Starting Git status][git-status] · [Tracked working-tree diff][diff]
- `make -B CPU=68000 all` exited 0. VBCC compiled with `+aos68k -cpu=68000` and linked the production target `build/DefIconsCLI`. [Build log][build]
- `make -B test` exited 0 with **336 PASS markers**. It completed before transfer. [Full host test log][host-tests] · [Host build and test return codes][host-rc]
- Command banner `DefIconsCLI 0.8.0`. Embedded Amiga version tag `DefIconsCLI 0.8 (24.11.2026)`. Size **146,104 bytes**. SHA-256 `10e2cb5452b52c994ea46c2311bbff604cacabd127775a9006de3b169cb20b10`. The executable transferred to `RAM:DefIconsCLI` and its readback matched the host bytes before and after replay. [Binary identity][binary] · [Amiga Version output][version]

## Hardware and operating system

The saved AmiGent profile `A600` at `192.168.11.195` matched Phase 1. Live identification showed a Motorola 68040 with FPU, Kickstart 47.111, and `PiDisk:`, `Workbench:`, `Work:` and `Games:`. Workbench and DefIcons ports were present. AmigaOS 3.2 reported Workbench 47.5, `workbench.library` 47.42, `exec.library` 47.10, `dos.library` 47.30, `icon.library` 47.5, `C:DefIcons` 47.9 and `amigentd` 1.6.0 (protocol 6). [Live identity][identity] · [Phase 1 report][phase1]

`ENV:` resolved to `RAM Disk:ENV` and `ENVARC:` to `Workbench:Prefs/Env-Archive`. Startup-Sequence contained `MakeLink RAM:ENV to ENVARC: FORCE` and `Assign ENV: RAM:ENV`. Assignment output and Startup-Sequence bytes matched between preflight and final. [Assignments][assigns] · [Startup-Sequence][startup]

## Starting baseline

The current `LIST VERBOSE`, `LIST ICONS`, `LIST INHERITED`, `CHECK VERBOSE` and `EXPORT INI` matched the Phase 1 post-reboot output line for line. The A600 had 124 recognition types, 27 direct icons, 97 inherited types, zero CHECK errors, four unset-tool warnings and one unverified tool path. Both databases matched the prescribed SHA-256. Persistent root and Sys entries matched the Phase 1 inventory by name, type, size, protection and datestamp. [Baseline outputs][baseline] · [Phase 1 report][phase1]

Archive used `Workbench:Utilities/Voodoo-X/Voodoo-X`. ADF used `c:DAControl` and had the disabled Tool Type `(WRITEPROTECTED=No)`. The four live Archive and ADF files matched the Phase 1 readbacks byte for byte. Every targeted child lacked a direct icon in both scopes and inherited the original association. Archive supplied Voodoo-X, Diskarchive supplied an unset tool, and Music and Video supplied MultiView. All five requested launcher paths resolved to files. All 115 Phase 1 backup and recovery files matched their recorded hashes. [Launcher checks][tools] · [Backup integrity][start-backups]

## Per-operation results

Each operation inspected its effective source in both scopes, downloaded the relevant icons, verified DRYRUN and destination bytes, then issued one SAVE. Every SAVE reported `Saved and verified` for the persistent stage and `Updated and verified` for the active stage. After each SAVE, `INFO` and two separate file readbacks verified the intended direct association. All 29 commands returned through AmiGent with empty captured stderr. The per-operation links include scope-specific metadata and recovery paths. The neighboring `dryrun.json`, `save.json` and stream files retain the exact results.

| # | Type | Requested Default Tool | Operation | DRYRUN | SAVE RC | Persistent verification | Active verification and action | Metadata preservation | Duration | Result |
| ---: | --- | --- | --- | --- | ---: | --- | --- | --- | ---: | --- |
| [1][op1] | archive | Unset | Replace | Pass (0) | 0 | Pass | Pass · Shadow write | Pass | 0.898 s | PASS |
| [2][op2] | arj | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.485 s | PASS |
| [3][op3] | gzip | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.565 s | PASS |
| [4][op4] | arc | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.485 s | PASS |
| [5][op5] | lharc | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.484 s | PASS |
| [6][op6] | lzx | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.490 s | PASS |
| [7][op7] | rar | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.487 s | PASS |
| [8][op8] | tar | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.488 s | PASS |
| [9][op9] | zip | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.490 s | PASS |
| [10][op10] | zoo | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.578 s | PASS |
| [11][op11] | compress | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.574 s | PASS |
| [12][op12] | uuencode | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.574 s | PASS |
| [13][op13] | dms | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.595 s | PASS |
| [14][op14] | lhwarp | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.619 s | PASS |
| [15][op15] | warp | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.599 s | PASS |
| [16][op16] | zoom | Workbench:Utilities/Voodoo-X/Voodoo-X | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.600 s | PASS |
| [17][op17] | adf | Workbench:Utilities/Voodoo-X/Voodoo-X | Replace | Pass (0) | 0 | Pass | Pass · Shadow write | Pass | 0.871 s | PASS |
| [18][op18] | adf | c:DAControl | Replace | Pass (0) | 0 | Pass | Pass · Shadow write | Pass | 0.789 s | PASS |
| [19][op19] | cmod | SYS:Programs/EaglePlayer/Eagleplayer | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.507 s | PASS |
| [20][op20] | med | SYS:Programs/EaglePlayer/Eagleplayer | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.504 s | PASS |
| [21][op21] | mod | SYS:Programs/EaglePlayer/Eagleplayer | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.572 s | PASS |
| [22][op22] | s3m | SYS:Programs/EaglePlayer/Eagleplayer | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.583 s | PASS |
| [23][op23] | smus | SYS:Programs/EaglePlayer/Eagleplayer | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.592 s | PASS |
| [24][op24] | xm | SYS:Programs/EaglePlayer/Eagleplayer | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.589 s | PASS |
| [25][op25] | avi | SYS:Programs/MintVID040/PlayVideo | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.539 s | PASS |
| [26][op26] | mjpeg | SYS:Programs/MintVID040/PlayVideo | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.527 s | PASS |
| [27][op27] | mpeg | SYS:Programs/MintVID040/PlayVideo | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.530 s | PASS |
| [28][op28] | quicktime | SYS:Programs/MintVID040/PlayVideo | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.611 s | PASS |
| [29][op29] | ssa | SYS:Programs/ClariSSA/PlaySSAAnimation | Create | Pass (0) | 0 | Pass | Pass · Satisfied by persistent SAVE | Pass | 0.620 s | PASS |

The metadata comparison checked nullable Default Tool, all Tool Types in sequence (including disabled entries), icon type, stack, layout and Gadget fields, drawer and tool-window data where present, normal and selected classic image headers and pixel hashes, Colour Icon artwork hashes, and remaining serialized extension data. The comparison normalized serialized pointer values to presence flags where applicable. All 29 operations preserved the unrelated fields checked. CLEAR removed the Default Tool field in both Archive icons. ADF retained `(WRITEPROTECTED=No)` through both replacements and its restored semantics matched Phase 1. [Archive evidence][op1] · [Temporary ADF evidence][op17] · [Restored ADF evidence][op18]

## Phase checkpoints

| Checkpoint | Recognition types | Direct icons | CHECK errors | CHECK warnings | Unverified tool paths |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Phase 1 baseline][baseline] | 124 | 27 | 0 | 4 | 1 |
| [Archive CLEAR][checkpoint1] | 124 | 27 | 0 | 5 | 1 |
| [Archive and Diskarchive assignments][checkpoint17] | 124 | 42 | 0 | 5 | 1 |
| [ADF restoration][checkpoint18] | 124 | 42 | 0 | 5 | 1 |
| [Music assignments][checkpoint24] | 124 | 48 | 0 | 5 | 1 |
| [Video assignments][checkpoint29] | 124 | 53 | 0 | 5 | 1 |

Archive and Diskarchive remained unset after CLEAR. `imploder`, `powerpacker`, `rnc`, `xpacker`, `adz`, `hdf` and `iso` remained inherited. Music and Video retained MultiView. `cakewalk`, `cmus`, `dmcs`, `midi`, `cdxl` and `fli` retained their inherited associations. The direct `anim` icon retained its unset tool. [Final affected and neighboring types][affected]

## DOS error 203 and the 27 November workload

The original replay records describe repeated RC 10 and DOS error 203 (`object already exists`) after the persistent stage reported success. Readbacks nevertheless found the new metadata in both scopes. The original run used SETICON for the Archive clear. This replay used `SETTOOL CLEAR` and produced the intended final 53-icon inventory with consistent return codes and readbacks. No equivalent historical timing series is available. [27 November rollback and replay guide][historical]

For all 26 creations, the active target was absent at preflight and during DRYRUN, then reported `Present` on SAVE. The production code assigns that status on its successful post-persistent complete-semantics check. If it had installed a previously absent active target itself, it would have reported `Created`. The three replacements each reported an active backup path, which the active shadow replacement path creates. Both classifications were cross-checked against the source and actual file readbacks. Clean SAVE output does not print transaction internals, so this classification is inferred from the reported states and recovery paths. [Production SAVE implementation](../src/icon_mutation.c) · [Active shadow implementation](../src/icon_clone_amiga.c)

## Performance and reliability

- SAVEs attempted **29**. Clean successes **29**. Committed with cleanup warnings **0**. Failed **0**. DOS error 203 occurrences **0**.
- New dedicated icons **26**. Existing replacements **3** across two types. Active shadow replacements **3**. Active state satisfied by the persistent commit **26**.
- SAVE duration minimum **0.484 s**, median **0.574 s**, maximum **0.898 s**, total **16.843 s**. These are host monotonic measurements of each AmiGent EXEC call from dispatch through receipt of the DOS return code and stdout. They include shell and transport overhead. AmiGent did not provide independent Amiga execution timestamps. The separately measured post-command INFO, downloads and metadata comparison totaled **7.099 s**, excluding checkpoint and final work and stderr retrieval.
- AmiGent communication failures or timeouts during the targeted A600 commands **0**. A preliminary attempt through the default MCP endpoint at `127.0.0.1:7846` was refused. The saved A600 profile connected successfully via the local AmiGent client on its configured channel. No mutation was retried.
- One preflight host-side listing comparison initially addressed the returned `date` field as `datestamp`. The comparison resumed from the captured evidence with the correct field before any SAVE. The first read-only Archive DRYRUN was repeated immediately before its sole SAVE. [Command record][commands]
- Unexpected temporary files **0** in the inspected scopes and at the replay's temporary stderr paths. Each new transaction backup drawer contained just the expected `original.info`. [Final inventory comparison][comparison]

## Final verification and recovery

`LIST VERBOSE`, `LIST ICONS`, `LIST INHERITED`, `CHECK VERBOSE`, `EXPORT INI` and `INFO` for all 28 affected types were captured. All 124 persistent associations agreed with the expected hierarchy and Default Tools. Both final readbacks of each affected type matched its last verified SAVE. CHECK returned **5** with zero errors, five expected unset-tool warnings (`project`, `archive`, `diskarchive`, `install`, `anim`), and the existing unverified `System:Prefs/Pointer` path (DOS 218). [Final command output][final] · [Final CHECK][check] · [All 124 associations][all]

Both `ENV:DefIcons.prefs` and `ENVARC:DefIcons.prefs` retained SHA-256 `f9167de6ee7e54d4677a456feb7e22da1e6ac29474a6d17828d6d2edb1442569` at baseline, all phase checkpoints and final. Final hierarchy and INI export matched baseline. All **42** unaffected persistent Sys files matched the preflight hashes. The persistent root and the rest of the Sys inventory had no unexpected changes. [Database hashes][db] · [Unaffected file hashes][unaffected] · [Inventory comparison][comparison]

All **115** original, pre-rollback and moved-aside recovery files still matched their recorded SHA-256 values. All **six** new transaction backups were retained. Each was independently downloaded and matched the preceding bytes in its own scope. [Phase 1 backup checks][end-backups] · [New transaction backup checks][new-backups]

- Operation 1 (archive) · ENV · `ENV:Sys/DIC45ca00032f095200/original.info`
- Operation 1 (archive) · ENVARC · `ENVARC:Sys/DIC45ca00032f094500/original.info`
- Operation 17 (adf) · ENV · `ENV:Sys/DIC45ca00033100e100/original.info`
- Operation 17 (adf) · ENVARC · `ENVARC:Sys/DIC45ca00033100cf00/original.info`
- Operation 18 (adf) · ENV · `ENV:Sys/DIC45ca000331040a00/original.info`
- Operation 18 (adf) · ENVARC · `ENVARC:Sys/DIC45ca00033103fc00/original.info`

Command stderr was captured separately using AmigaDOS shell redirection. The capture files were read back and removed from RAM. The production binary remains in RAM for verification. No reboot, launch test, floppy mount or Phase 3 work was performed. [AmigaDOS I/O reference](https://wiki.amigaos.net/wiki/Basic_Input_and_Output_Programming)

[phase1]: A600_ROLLBACK_REPORT.md
[historical]: ../test-output/A600-Replay-20261201/historical-replay-guide.md
[git-status]: ../test-output/A600-Replay-20261201/git-status.txt
[diff]: ../test-output/A600-Replay-20261201/worktree.patch
[build]: ../test-output/A600-Replay-20261201/build.log
[host-tests]: ../test-output/A600-Replay-20261201/host-tests.log
[host-rc]: ../test-output/A600-Replay-20261201/host-return-codes.txt
[binary]: ../test-output/A600-Replay-20261201/baseline/binary.json
[version]: ../test-output/A600-Replay-20261201/baseline/version-executable.stdout.txt
[identity]: ../test-output/A600-Replay-20261201/baseline/identity.json
[assigns]: ../test-output/A600-Replay-20261201/baseline/assigns.stdout.txt
[startup]: ../test-output/A600-Replay-20261201/baseline/Startup-Sequence
[baseline]: ../test-output/A600-Replay-20261201/baseline/
[tools]: ../test-output/A600-Replay-20261201/baseline/tools.json
[start-backups]: ../test-output/A600-Replay-20261201/baseline/backup-integrity.json
[checkpoint1]: ../test-output/A600-Replay-20261201/01-archive/checkpoint.json
[checkpoint17]: ../test-output/A600-Replay-20261201/17-adf/checkpoint.json
[checkpoint18]: ../test-output/A600-Replay-20261201/18-adf/checkpoint.json
[checkpoint24]: ../test-output/A600-Replay-20261201/24-xm/checkpoint.json
[checkpoint29]: ../test-output/A600-Replay-20261201/29-ssa/checkpoint.json
[affected]: ../test-output/A600-Replay-20261201/final/affected-and-neighbor-verification.json
[commands]: ../test-output/A600-Replay-20261201/commands.jsonl
[final]: ../test-output/A600-Replay-20261201/final/
[check]: ../test-output/A600-Replay-20261201/final/check-verbose.stdout.txt
[all]: ../test-output/A600-Replay-20261201/final/all-124-associations.json
[db]: ../test-output/A600-Replay-20261201/final/database.json
[unaffected]: ../test-output/A600-Replay-20261201/final/unaffected-persistent-hashes.json
[comparison]: ../test-output/A600-Replay-20261201/final/inventory-comparison.json
[end-backups]: ../test-output/A600-Replay-20261201/final/backup-integrity.json
[new-backups]: ../test-output/A600-Replay-20261201/final/transaction-backups.json
[op1]: ../test-output/A600-Replay-20261201/01-archive/result.json
[op2]: ../test-output/A600-Replay-20261201/02-arj/result.json
[op3]: ../test-output/A600-Replay-20261201/03-gzip/result.json
[op4]: ../test-output/A600-Replay-20261201/04-arc/result.json
[op5]: ../test-output/A600-Replay-20261201/05-lharc/result.json
[op6]: ../test-output/A600-Replay-20261201/06-lzx/result.json
[op7]: ../test-output/A600-Replay-20261201/07-rar/result.json
[op8]: ../test-output/A600-Replay-20261201/08-tar/result.json
[op9]: ../test-output/A600-Replay-20261201/09-zip/result.json
[op10]: ../test-output/A600-Replay-20261201/10-zoo/result.json
[op11]: ../test-output/A600-Replay-20261201/11-compress/result.json
[op12]: ../test-output/A600-Replay-20261201/12-uuencode/result.json
[op13]: ../test-output/A600-Replay-20261201/13-dms/result.json
[op14]: ../test-output/A600-Replay-20261201/14-lhwarp/result.json
[op15]: ../test-output/A600-Replay-20261201/15-warp/result.json
[op16]: ../test-output/A600-Replay-20261201/16-zoom/result.json
[op17]: ../test-output/A600-Replay-20261201/17-adf/result.json
[op18]: ../test-output/A600-Replay-20261201/18-adf/result.json
[op19]: ../test-output/A600-Replay-20261201/19-cmod/result.json
[op20]: ../test-output/A600-Replay-20261201/20-med/result.json
[op21]: ../test-output/A600-Replay-20261201/21-mod/result.json
[op22]: ../test-output/A600-Replay-20261201/22-s3m/result.json
[op23]: ../test-output/A600-Replay-20261201/23-smus/result.json
[op24]: ../test-output/A600-Replay-20261201/24-xm/result.json
[op25]: ../test-output/A600-Replay-20261201/25-avi/result.json
[op26]: ../test-output/A600-Replay-20261201/26-mjpeg/result.json
[op27]: ../test-output/A600-Replay-20261201/27-mpeg/result.json
[op28]: ../test-output/A600-Replay-20261201/28-quicktime/result.json
[op29]: ../test-output/A600-Replay-20261201/29-ssa/result.json

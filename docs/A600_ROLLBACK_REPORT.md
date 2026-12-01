# DefIconsCLI 0.8.0 release acceptance
## Phase 1 — A600 backup and baseline restoration

### Executive summary

**Result — PASS.** On 1 December 2026,
the physical A600 was restored to the documented DefIcons baseline from before
the 27 November exercise. Before reboot, both scopes matched the original
recognition database, the verified Archive icon was restored, ADF retained its
original association, and all 26 dedicated child icons had reverted to
inheritance. The inventory matched the expected 124 recognition types and 27
direct icons. The same baseline passed after the approved reboot.

The user confirmed that the Phase 1 checklist superseded the repository's
WinUAE-only instructions for this A600 run. The user separately approved the
reboot after the pre-reboot checks passed.

### Machine and operating system identification

- Saved AmiGent profile `A600` at `192.168.11.195`, selected by stable profile
  ID. The returned 68040 with FPU, `PiDisk:`, physical disk volumes
  `Workbench:`, `Work:` and `Games:`, and resident `workbench.library` 47.42
  matched the recorded A600 configuration. The original backup drawer and its
  prescribed hashes supplied additional corroboration before the first write.
- AmigaOS 3.2, Kickstart 47.111, Workbench 47.5 as reported by AmiGent,
  `workbench.library` 47.42, `icon.library` 47.5, `C:DefIcons` 47.9 and
  `amigentd` 1.6.0.
- Initial free memory was 1,791,136 bytes Chip and 47,916,928 bytes Fast
  (49,708,064 bytes total). The largest blocks were 1,602,072 and 46,092,984
  bytes respectively.
- `ENV:` resolved to `RAM Disk:ENV` and `ENVARC:` to
  `Workbench:Prefs/Env-Archive`. The live Startup-Sequence contains
  `MakeLink RAM:ENV to ENVARC: FORCE`. The directory snapshots also showed
  on-demand materialisation. The assignments and Startup-Sequence were only
  read. [Machine status][machine] · [Assignment output][assign] · [Startup-Sequence][startup]

### Original backup integrity

All five files in `Workbench:Prefs/DefIconsCLI-A600-20261127-9B61/` were
listed and downloaded. The drawer was used as a read-only source.

- `DefIcons-active.prefs` and `DefIcons-persistent.prefs` were each 2,752 bytes
  and matched SHA-256
  `f9167de6ee7e54d4677a456feb7e22da1e6ac29474a6d17828d6d2edb1442569`.
- `def_archive-active.info` and `def_archive-persistent.info` were each
  1,512 bytes and matched SHA-256
  `739444ee370cc94e93b1fa783d70b91a5007555c0713fc8738de62f0d3c13e23`.
  Parsed DiskObjects contained `Workbench:Utilities/Voodoo-X/Voodoo-X`,
  zero Tool Types, a 4,096-byte stack and matching classic and Colour Icon
  artwork.
- `def_adf-persistent.info` was 1,666 bytes. Its measured SHA-256 was
  `c6f01ac348dba5705580659818ad597cc9924510344b49c390d774b16fe5a1c9`.
  Its DiskObject contained `c:DAControl`, the single disabled Tool Type
  `(WRITEPROTECTED=No)` and a 4,096-byte stack. [Transfer and checksum log][original] · [Parsed icon metadata][original-icons]

### Pre-rollback backup

The new backup is `Workbench:Prefs/DefIconsCLI-A600-PreRollback-20261201-131304-VWLK`.
It has separate `persistent` and `active` drawers. Each holds one preferences
file and 28 icon files. There were zero logical absences. Each of the 58 files
was copied with `Copy ... CLONE`, read back byte for byte, and checked for
matching datestamp and protection bits. The verified readbacks are also on
the PC.

Initially, only preferences and `def_mod.info` appeared in the active
directory listings among the 29 affected paths. The other 27 active icons
materialised during the logical backup reads and copies. The manifest records
source, presence, materialisation, size, SHA-256, destination, metadata and
verification for each logical file. [Backup manifest][manifest] · [PC copies][pc-backup] · [Initial listings][initial-listings] · [Listings after backup][final-listings]

### Before restoration

The 146,104-byte executable from `build/DefIconsCLI` was transferred to
`RAM:DefIconsCLI-A600-VWLK` and read back byte-for-byte. Command banners
reported 0.8.0 and the embedded version was `DefIconsCLI 0.8 (24.11.2026)`.
Its SHA-256 was
`10e2cb5452b52c994ea46c2311bbff604cacabd127775a9006de3b169cb20b10`.
It was used for read-only inspection.

The starting inventory was 124 recognition types, 53 direct icons and 71
inherited types. Archive's Default Tool was unset. The 15 Archive and
Diskarchive children had dedicated Voodoo-X icons. The six music children
used EaglePlayer. Four video children used MintVID040 and SSA used
ClariSSA. ADF already used DAControl. `CHECK VERBOSE` returned 5 with zero
errors, five warnings and one unverified tool. [Before-restoration outputs][before] · [Before-restoration return codes][before-rc]

### Restoration operations

1. Confirmed the backup files and original recognition databases again
   immediately before live writes.
2. Copied the verified Archive backups to their corresponding destinations
   with `Copy ... CLONE`, persistent first. The subsequent active read still
   returned the cached pre-rollback bytes, so the active icon also required
   an explicit copy. Both `Copy` commands returned 0 and both destinations
   matched the original 1,512-byte files byte for byte, including artwork,
   stack, all Tool Types and the other serialized metadata.
3. Inspected both ADF icons and left them in place. Both live files had
   SHA-256 `06fb88523e20f85d5d19a04a800e8633466cbdd0cf45ae140fbe0e1f01f7826b`.
   Compared with the original persistent backup, 15 byte differences were
   confined to the serialized GadgetRender, DefaultTool, ToolTypes and
   image-data pointer fields. The association, disabled Tool Type, 4,096-byte
   stack, classic pixels and Colour Icon payload matched. The original
   active ADF file was not part of the November backup.
4. Renamed all 26 allowlisted persistent icons into the new backup's
   `recovery/persistent` drawer, using exact source and destination paths.
   Verified recovery bytes and metadata, and checked absence at each original
   path.
5. After all persistent moves, all 26 corresponding active copies were
   still present. Because RAM and Workbench are different volumes, copied
   each exact file to `recovery/active` with `Copy ... CLONE`, verified bytes
   and metadata there, then issued an exact-path `Delete` on the single RAM
   source. Verified absence again in both scopes. All 26 files in each
   recovery drawer remained readable and matched the pre-rollback copies.

All live changes were limited to the two Archive replacements and the
allowlisted moves. The operation log records exact commands, return codes,
outputs and SHA-256 readbacks. [Operation log][operations] · [Recovery inventory][moves] · [ADF comparison][adf]

### Verification of all 28 affected icon types

Both scopes reported the following. Each named inherited type also passed
an exact-path absence check before and after CLI inspection.

- **Dedicated Archive:** `archive` — own icon, Voodoo-X, no Tool Types.
- **Dedicated ADF:** `adf` — own icon, `c:DAControl`,
  `(WRITEPROTECTED=No)`.
- **Inherit Voodoo-X from Archive:** `arj`, `gzip`, `arc`, `lharc`,
  `lzx`, `rar`, `tar`, `zip`, `zoo`, `compress` and `uuencode`.
  The recognition hierarchy lists `arc` under `gzip`. With both dedicated
  icons moved aside, its nearest usable icon is `archive`.
- **Inherit the original unset Default Tool from Diskarchive:** `dms`,
  `lhwarp`, `warp` and `zoom`.
- **Inherit MultiView from Music:** `cmod`, `med`, `mod`, `s3m`, `smus`
  and `xm`. The `music` parent itself retained its MultiView icon.
- **Inherit MultiView from Video:** `avi`, `mjpeg`, `mpeg`, `quicktime`
  and `ssa`. The `video` parent itself retained its MultiView icon.
  [Per-type verification][restored-types] · [All restored command outputs][restored]

### Recognition database comparison

The live active and persistent preferences both matched their corresponding
original backups byte for byte before and after live restoration. No database
write was required. The before and restored `LIST VERBOSE` outputs were
byte-identical. The 124-record exports were also byte-identical (SHA-256
`9284a9187d2a6031396e6194fa0b6d787981f92b956995a9ab55c2d211c2bde5`).
[Before hashes][before-db] · [Restored hashes][restored-db] · [Restored export][export]

### Expected and actual restored inventory

Expected and measured values were 124 recognition types, 27 direct icons,
97 inherited types, no generic fallbacks, no missing or invalid icons and
zero errors. The persistent `ENVARC:Sys` listing lost exactly the 26
allowlisted filenames. All other entries except the restored Archive icon
retained the same listed metadata.

`LIST VERBOSE`, `LIST ICONS`, `LIST INHERITED`, `EXPORT INI` and every
`INFO` returned 0. `CHECK VERBOSE` returned 5 with four existing unset-tool
warnings for `project`, `diskarchive`, `install` and `anim`, and one
existing unverified path, `System:Prefs/Pointer` (DOS 218). Restoring Archive
removed its prior unset-tool warning. [Restored CHECK output][restored-check] · [Restored return codes][restored-rc]

### Post-reboot verification

The approved reboot was requested once at 13:18:45 GMT after flushing the
Workbench volume with `Lock Workbench: ON` and `Lock Workbench: OFF`. Both
flush commands returned 0. The reboot command connection timed out before
returning a code. The later port polling did not sample the interruption.
AmiGent reported a fresh boot and uptime fell from 6,060 to 46 seconds.
The previous RAM executable was absent. Reconnection corroborated the
A600 profile, 68040, Kickstart and mounted volumes. The ENV and ENVARC
assignments, external-hardlink setup and component versions matched the
pre-reboot observations. A later task listing confirmed Workbench and
DefIcons were running.

The read-only executable was transferred again and verified against the
same host SHA-256. All 43 captured output and readback files were byte-for-byte
identical to the corresponding pre-reboot restoration evidence. Both database
hashes still matched the November backup. Archive matched both original icon
copies byte for byte. Both ADF files matched their pre-rollback live copies and
retained the intended Default Tool and disabled Tool Type. All 26 exact paths
remained absent in both scopes and each type resolved to the expected source
and association. All 58 backup files and 52 moved-aside recovery files still
matched their verified hashes. `CHECK VERBOSE` again reported 124 recognition
types, 27 direct icons, 97 inherited types, zero errors, four warnings and
one unverified tool. [Reboot evidence][reboot] · [Machine status after reboot][post-machine] · [Workbench and DefIcons tasks][post-tasks] · [Post-reboot inventory][post-types] · [Post-reboot command output][post-output] · [Post-reboot return codes][post-rc] · [Post-reboot database hashes][post-db]

### Reinstating the pre-rollback configuration

1. Positively identify the same A600. Use the exact source, destination and
   SHA-256 entries in the [backup manifest][manifest]. First preserve any live
   files that differ from the snapshot and check the backup hashes.
2. For icons, copy differing or absent persistent files from
   `Workbench:Prefs/DefIconsCLI-A600-PreRollback-20261201-131304-VWLK/persistent/`
   to their recorded `ENVARC:Sys` paths with `Copy ... CLONE`. Verify each
   readback. The icons that changed in Phase 1 were the 26 children and
   `archive`. Check `adf` against the snapshot.
3. Verify `ENV:` after the persistent copies are complete. On-demand
   materialisation may already supply the intended bytes. For active paths
   that still differ, copy the file from the corresponding `active` backup
   to its exact `ENV:Sys` destination with `Copy ... CLONE` and verify.
4. Both preferences matched the snapshot throughout Phase 1. If a later
   difference is found and restoring the older database is authorized,
   restore the persistent preferences first and then any differing active
   copy, verifying each SHA-256 against the manifest.
5. Rerun the read-only inventory and check it against the recorded starting
   state of 124 recognition types and 53 direct icons. Keep the backup and
   recovery drawers for subsequent diagnosis.

### Deviations, warnings and unresolved issues

- The initial `Version DefIcons` and a check for an executable at
  `SYS:WBStartup/DefIcons` returned 20. The latter drawer contains
  `DefIcons.info`. The executable was located at `C:DefIcons` and identified
  as 47.9 with return 0.
- The first host backup preflight used the wrong exception attribute when
  inspecting the expected absence of the planned drawer. The operation log
  showed it stopped before any `MakeDir`. The corrected preflight used a
  new timestamped drawer and all backup writes succeeded.
- An initial host export check assumed the output would exceed 50,000 bytes.
  The actual 13,613-byte export returned 0 with empty stderr. Completeness
  was verified from 124 type sections, 124 rule sections and consecutive
  indexes 1 through 124. The command output was retained and the remaining
  before-restoration inspection continued without repeating the export.
- The direct icon count and warning results describe filesystem-derived
  resolution and the CLI checks. No GUI launch or replay test was performed
  in this phase.

### Readiness for Phase 2

The Phase 1 baseline is ready for Phase 2. Replay requires a separate Phase 2
prompt. No replay or DefIconsCLI mutation command ran during Phase 1.

[machine]: ../test-output/A600-Rollback-20261201-vwlk7dfn/01-machine.txt
[assign]: ../test-output/A600-Rollback-20261201-vwlk7dfn/02-identity-and-listing.txt
[startup]: ../test-output/A600-Rollback-20261201-vwlk7dfn/10-identity-and-listing.txt
[original]: ../test-output/A600-Rollback-20261201-vwlk7dfn/11-original-integrity.txt
[original-icons]: ../test-output/A600-Rollback-20261201-vwlk7dfn/original-icon-metadata.json
[manifest]: ../test-output/A600-Rollback-20261201-vwlk7dfn/backup-manifest.json
[pc-backup]: ../test-output/A600-Rollback-20261201-vwlk7dfn/pre-rollback/
[initial-listings]: ../test-output/A600-Rollback-20261201-vwlk7dfn/backup-initial-listings.json
[final-listings]: ../test-output/A600-Rollback-20261201-vwlk7dfn/backup-final-listings.json
[before]: ../test-output/A600-Rollback-20261201-vwlk7dfn/before/
[before-rc]: ../test-output/A600-Rollback-20261201-vwlk7dfn/before-return-codes.json
[operations]: ../test-output/A600-Rollback-20261201-vwlk7dfn/operations.jsonl
[moves]: ../test-output/A600-Rollback-20261201-vwlk7dfn/recovery-moves.json
[adf]: ../test-output/A600-Rollback-20261201-vwlk7dfn/before-adf.json
[restored-types]: ../test-output/A600-Rollback-20261201-vwlk7dfn/restored-verification.json
[restored]: ../test-output/A600-Rollback-20261201-vwlk7dfn/restored/
[before-db]: ../test-output/A600-Rollback-20261201-vwlk7dfn/before-database.json
[restored-db]: ../test-output/A600-Rollback-20261201-vwlk7dfn/restored-database.json
[export]: ../test-output/A600-Rollback-20261201-vwlk7dfn/restored/export.ini
[restored-check]: ../test-output/A600-Rollback-20261201-vwlk7dfn/restored/check-verbose.txt
[restored-rc]: ../test-output/A600-Rollback-20261201-vwlk7dfn/restored-return-codes.json

[reboot]: ../test-output/A600-Rollback-20261201-vwlk7dfn/reboot-confirmation.json
[post-machine]: ../test-output/A600-Rollback-20261201-vwlk7dfn/post-reboot-machine.txt
[post-tasks]: ../test-output/A600-Rollback-20261201-vwlk7dfn/post-reboot-amiga_tasks.txt
[post-types]: ../test-output/A600-Rollback-20261201-vwlk7dfn/post-reboot-verification.json
[post-output]: ../test-output/A600-Rollback-20261201-vwlk7dfn/post-reboot/
[post-rc]: ../test-output/A600-Rollback-20261201-vwlk7dfn/post-reboot-return-codes.json
[post-db]: ../test-output/A600-Rollback-20261201-vwlk7dfn/post-reboot-database.json

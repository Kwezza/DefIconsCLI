# A600 DefIconsCLI rollback and replay

This guide records the DefIcons changes made on 27 November 2026 on the physical AmiGent profile `A600` at `192.168.11.195`. The old build was DefIconsCLI 0.8.0. Use the new build under test for the commands below. The original run used `RAM:DefIconsCLI`. Preparing this guide used local notes and the chat's execution records only.

## Original backup and rollback scope

The backup drawer on the A600 is `Workbench:Prefs/DefIconsCLI-A600-20261127-9B61/`. It was made before clearing the Archive root.

| Backup file in that drawer | Original live location |
| --- | --- |
| `DefIcons-active.prefs` | `ENV:DefIcons.prefs` |
| `DefIcons-persistent.prefs` | `ENVARC:DefIcons.prefs` |
| `def_archive-active.info` | `ENV:Sys/def_archive.info` |
| `def_archive-persistent.info` | `ENVARC:Sys/def_archive.info` |
| `def_adf-persistent.info` | Original `ENVARC:Sys/def_adf.info`. Use this as the reference for the original ADF tool and Tool Types. |

Both preferences backups were read back and verified at **2,752 bytes** each. Their SHA-256 was `f9167de6ee7e54d4677a456feb7e22da1e6ac29474a6d17828d6d2edb1442569`. The two Archive icon backups were also identical, with SHA-256 `739444ee370cc94e93b1fa783d70b91a5007555c0713fc8738de62f0d3c13e23`. Both original Archive icons pointed to `Workbench:Utilities/Voodoo-X/Voodoo-X` and had no Tool Types.

**Restoring just the preferences files will leave the new associations in place.** All recorded changes below were to `def_<type>.info` files in `ENV:Sys` and `ENVARC:Sys`. The recognition database was already identical to the original backup after the edits. The original backup drawer is a partial snapshot of the icon directories.

To reproduce the original starting state:

1. Save a fresh copy of the current database pair and affected icon files from both scopes, with an inventory of absent files. Use a separate drawer so the original backup stays intact.
2. Compare the live preferences with the above SHA-256. If both already match, they are already at the original recognition baseline. If either differs, its matching backup is in the table. Verify both scopes after any restore.
3. Restore the two original `def_archive.info` files. Confirm both ADF icons use `c:DAControl` with the disabled Tool Type `(WRITEPROTECTED=No)`. ADF ended the chat with its original tool, so check its current state before replacing anything. The saved ADF file is the persistent original.
4. After saving the current icons in step 1, remove or move aside the **26 newly dedicated icons** listed below from both scopes to reproduce inheritance. Back up and clear the persistent entries before checking the active view. AmigaOS 3.2 can populate an active `ENV:` entry from `ENVARC:` on access. Do not remove the parent icons, the original ADF icon, or unrelated icons.

   - Archive and Diskarchive (15) — `arj`, `gzip`, `arc`, `lharc`, `lzx`, `rar`, `tar`, `zip`, `zoo`, `compress`, `uuencode`, `dms`, `lhwarp`, `warp`, `zoom`.
   - Music (6) — `cmod`, `med`, `mod`, `s3m`, `smus`, `xm`.
   - Video (5) — `avi`, `mjpeg`, `mpeg`, `quicktime`, `ssa`.

5. Run `LIST VERBOSE`, `LIST ICONS` and `CHECK` to record the pre-test state. The original run had **124 recognition types and 27 direct icons**. As spot checks, `lharc` should inherit Voodoo-X from `archive`, `mod` should inherit MultiView from `music`, the video children above should inherit MultiView from `video`, and `adf` should have its own DAControl icon.

## Replay in the original order

Run a `DRYRUN` before each write by substituting `DRYRUN` for `SAVE` on the corresponding command. For each actual save, record the return code and the reported active and persistent results. Verify the result as described below before moving to the next change.

### 1. Clear the Archive root and assign Voodoo-X

On a build with explicit `CLEAR` support, use:

```text
RAM:DefIconsCLI SETTOOL TYPE=archive CLEAR SAVE REPLACE
```

The 0.8.0 build rejected `SETTOOL … TOOL=""` and had no explicit clear operation. With the fixed build, verify that `CLEAR DRYRUN` plans an unset Default Tool and that `CLEAR SAVE REPLACE` leaves the Archive icon's artwork, Tool Types and stack intact in both scopes. A subsequent `INFO TYPE=archive` should show an unset Default Tool. The empty `TOOL=""` form should still be rejected.

To reproduce the historical workaround, use a staged copy of the original Archive icon with only its Default Tool cleared and a drawer-qualified source name. The source used in the chat was `RAM:DefIcons-9B61/arc.info`.

```text
RAM:DefIconsCLI SETICON TYPE=archive ICON="RAM:DefIcons-9B61/arc.info" SAVE REPLACE USESOURCE
```

Use either method. Then apply the original Archive and Diskarchive assignments, including the temporary ADF assignment:

```text
RAM:DefIconsCLI SETTOOL TYPE=arj TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=gzip TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=arc TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=lharc TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=lzx TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=rar TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=tar TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=zip TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=zoo TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=compress TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=uuencode TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=dms TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=lhwarp TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=warp TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=zoom TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=adf TOOL="Workbench:Utilities/Voodoo-X/Voodoo-X" SAVE REPLACE
```

Check that both Archive roots have an unset Default Tool, every listed child has a dedicated Voodoo-X association, and the disabled ADF Tool Type has survived. The `diskarchive` parent stays unset. No tools were assigned to `imploder`, `powerpacker`, `rnc`, `xpacker`, `adz`, `hdf` or `iso`.

### 2. Restore ADF mounting

```text
RAM:DefIconsCLI SETTOOL TYPE=adf TOOL="c:DAControl" SAVE REPLACE
```

Verify that both ADF icons use `c:DAControl`, still contain `(WRITEPROTECTED=No)`, and all other Archive and Diskarchive associations retain the results from step 1. The original run verified the icon metadata without mounting a test floppy.

### 3. Assign EaglePlayer to six music types

```text
RAM:DefIconsCLI SETTOOL TYPE=cmod TOOL="SYS:Programs/EaglePlayer/Eagleplayer" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=med TOOL="SYS:Programs/EaglePlayer/Eagleplayer" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=mod TOOL="SYS:Programs/EaglePlayer/Eagleplayer" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=s3m TOOL="SYS:Programs/EaglePlayer/Eagleplayer" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=smus TOOL="SYS:Programs/EaglePlayer/Eagleplayer" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=xm TOOL="SYS:Programs/EaglePlayer/Eagleplayer" SAVE REPLACE
```

The `music` parent stays on MultiView. `cakewalk`, `cmus`, `dmcs` and `midi` continue to inherit it.

- **Existing MOD project icons.** All 35 MOD sidecars inspected in `Work:Music` on 1 December stored the missing `SYS:Programs/Eagleplayer2/Eagleplayer` path. Both `def_mod.info` templates stored the working `SYS:Programs/EaglePlayer/Eagleplayer` path. The sidecars had 30 November modification times, and the 27 November `SETTOOL` operation targeted only the templates. The records did not identify what wrote the sidecars. For the template test, use a recognized MOD without its own `.info`. To reproduce the override, use a disposable copy with one of the backed-up sidecars. `TEST` should distinguish the stale tool in `FILE-ASSOCIATED ICON` from the working tool in `NATIVE DEFAULT TEMPLATE`. This exact `TEST` comparison was not captured on 1 December because `RAM:DefIconsCLI` was absent.
- **SMUS recognition.** The installed rule tests for `SMUS` at byte offset 24, while a standard `FORM SMUS` file places the identifier at offset 8. A standard file can therefore miss the new EaglePlayer association. Check the saved tool with `INFO TYPE=smus` and record the sample's recognition result separately with `TEST`.

### 4. Assign the two video launchers

```text
RAM:DefIconsCLI SETTOOL TYPE=avi TOOL="SYS:Programs/MintVID040/PlayVideo" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=mjpeg TOOL="SYS:Programs/MintVID040/PlayVideo" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=mpeg TOOL="SYS:Programs/MintVID040/PlayVideo" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=quicktime TOOL="SYS:Programs/MintVID040/PlayVideo" SAVE REPLACE
RAM:DefIconsCLI SETTOOL TYPE=ssa TOOL="SYS:Programs/ClariSSA/PlaySSAAnimation" SAVE REPLACE
```

These Default Tools use the Workbench launchers installed alongside MintVID040 1.4.0 and ClariSSA 1.1. Check that both launcher paths exist before the test. The `video` parent stays on MultiView. The `cdxl` and `fli` types keep their inherited tool, and the dedicated `anim` icon keeps its unset tool.

The raw `.mjpeg` test file decoded in MintVID but was recognized as `jpeg` by the current DefIcons rules. Use `INFO TYPE=mjpeg` to check the saved association independently of that sample. The coverdisk SSA demo was recognized as `ssa` and ClariSSA accepted the load and play commands. AmiGent briefly disconnected, and on-screen playback was unverified.

## Regression checks for the new build

- After each save, run `INFO TYPE=<type>` and read the actual `def_<type>.info` from both scopes. Check the requested Default Tool, original Tool Types including disabled entries, and icon artwork, layout and stack metadata. For the root clear, check that the Default Tool is unset. The historical read-backs matched the intended associations in both scopes.
- **SAVE status regression.** The old build repeatedly reported **return code 10 / DOS error 203 (`object already exists`)** for the active `ENV:` phase after reporting the persistent `ENVARC:` write as saved and verified. Direct read-back showed the intended result in both scopes. The exact operation that emitted 203 on the A600 was never established. Test both a new dedicated icon and a replacement of an existing one. The fixed build should report success when both scopes are verified, including when the persistent write already makes the correct icon visible through `ENV:`. Record the return code, both stage results and the actual icon contents. If there is an error, retain the reported recovery paths and inspect both scopes before retrying.
- Run `TEST` with representative files and record both recognition and icon resolution. The original tests resolved AVI, MOV, MPEG, the SSA demo and recognized MOD files to their intended tools. The MJPEG and SMUS cases above exercise the installed recognition rules independently of the save results.
- End with `CHECK` and compare the two database hashes to the original. The recorded final state was **124 recognition types, 53 direct icons, zero errors, five warnings and one unverified tool**. The five unset-tool warnings were for `project`, `archive`, `diskarchive`, `install` and `anim`. The unverified path was `System:Prefs/Pointer`. The warning-based return code was 5. Both prefs files retained their original SHA-256.

## Related changes outside the DefIcons replay

The six picture datatype installations (ICO, PCX, REKO, Sun Raster, Targa and TIFF) added decoders for MultiView. No picture Default Tool or recognition rule was changed. Two sample pairs illustrate the difference between recognition and decoding:

- **Targa.** The installed rule matches the 80×64 dimension bytes at offset 12. The 80×64 sample resolved to MultiView, while the 16×16 sample decoded successfully but fell back to `project`.
- **TIFF.** The big-endian sample resolved to MultiView. A little-endian sample beginning with `49 49 2A 00` decoded successfully in WarpTIFF but fell back to `project`.

The ASCII and other discovery passes were read-only. The MintVID040 and ClariSSA installations supply the launchers referenced above. A rollback of the icon associations does not require reinstalling those applications or datatypes.

The separate 1 December cleanup deleted 41 per-file `.info` files in `Work:Music`, leaving the music files in place. Those icons were backed up on the PC in `C:\Users\kerrytho\AppData\Local\Temp\a600-work-music-info-6z95nyba`. Their deletion was a Workbench project-icon cleanup and is outside the DefIconsCLI replay.

See [A600 DefIcons and picture datatypes](A600-DefIcons-and-picture-datatypes.md) for the installation details and the MOD icon investigation.


# A600 DefIcons and picture datatypes

Updated 27 November 2026. Tested on AmiGent profile `A600` at `192.168.11.195`, with a 68040, `workbench.library` 47.42, MultiView 47.17 and `picture.datatype` 47.19.

## Installed picture datatypes

Each class is in `SYS:Classes/DataTypes/`. Its descriptor and matching `.info` file are in `DEVS:DataTypes/`.

- **Windows ICO** — IcoDT 43.4, class `ico.datatype`, descriptor `Windows Icon`. A 16×16 Windows ICO with a bitmap image decoded successfully. [Aminet readme](https://mirrors.xmission.com/aminet/util/dtype/IcoDT.readme)
- **PCX** — WarpPCX 45.6 (68040), class `WarpPCX.datatype`, descriptor `PCX`. A 16×16 PCX decoded successfully. [Aminet readme](https://mirrors.xmission.com/aminet/util/dtype/WarpPCXdt.readme)
- **REKO** — sdiREKO-DT 40.12 (68k), class `reko.datatype`, descriptor `REKO Cardset`. A generated 55-card planar cardset decoded to a 1232×520 picture object. [Aminet readme](https://mirrors.xmission.com/aminet/util/dtype/sdiREKO-DT.readme)
- **Sun Raster** — sundtype 43.1 (68020 build), class `sun.datatype`, descriptor `Sun Raster`. A 16×16, 24-bit Sun Raster sample decoded successfully. [Aminet readme](https://mirrors.xmission.com/aminet/util/dtype/sundtype.readme)
- **Targa** — TGAdt 47.1 (68k), class `TGA.datatype`, descriptor `TGA`. Both the 80×64 and 16×16 TGA samples decoded successfully. The descriptor uses the `.tga` suffix for detection. [Aminet readme](https://mirrors.xmission.com/aminet/util/dtype/TGAdt.readme)
- **TIFF** — WarpTIFF 45.12 (68040), class `WarpTIFF.datatype`, descriptor `TIFF`. Both little-endian and big-endian TIFF samples decoded successfully. [Aminet readme](https://mirrors.xmission.com/aminet/util/dtype/WarpTIFFdt.readme)

The Warp classes were built from the vendor's 68020 binaries using its supplied `spatch` utility and 68040 patches. WarpPCX and WarpTIFF are shareware and were installed as evaluation copies. [WarpDT registration information](https://www.warpdt.co.uk/register.php)

All 18 installed files were read back and matched the payload bytes. No existing datatype file was replaced. The first `AddDataTypes` command returned code 0 but left all six new descriptors absent from `AddDataTypes LIST`. `C:AddDataTypes REFRESH` loaded them, and a subsequent `LIST` showed all six. The existing `S:Startup-Sequence` already calls `AddDataTypes REFRESH QUIET`. A native probe then selected the expected decoder and created a picture object for each of eight samples. This verified the datatype API used by viewers such as MultiView. Workbench double-clicking was outside the test. [AddDataTypes command reference](https://wiki.amigaos.net/wiki/AmigaOS_Manual:_AmigaDOS_Command_Reference#ADDDATATYPES)

The follow-up inventory confirmed that all six added datatypes were still registered. The A600 also has `bmp.datatype`, `gif.datatype`, `ilbm.datatype`, `acbm.datatype`, `jpeg.datatype` and `png.datatype` for the corresponding types in the `picture` tree. Standard ILBM brushes use `ilbm.datatype`. PicView is the only child type for which no matching datatype was found. [ILBM brush format](https://wiki.amigaos.net/wiki/ILBM_IFF_Interleaved_Bitmap#GRAB)

## EaglePlayer music associations

EaglePlayer 2.06 was already installed at `SYS:Programs/EaglePlayer/Eagleplayer`. Its Workbench startup handling accepts a project filename, and the A600's configuration has `QuickStart yes` and `PlayerBatch yes`. QuickStart starts playback after a successful load. PlayerBatch selects some replayers by filename, so a file can pass DefIcons recognition and still need a name that matches EaglePlayer's batch patterns. [EaglePlayer readme and guide](https://mirrors.xmission.com/aminet/mus/play/Eagleplayer.readme) · [EaglePlayer source](https://mirrors.xmission.com/aminet/mus/play/Eagleplayer2.04-Sources.zip)

Verified the following dedicated Default Tools in both `ENV:Sys` and `ENVARC:Sys`. All point to `SYS:Programs/EaglePlayer/Eagleplayer`.

- `cmod` — Oktalyzer. Batch filenames include `OK.*` and `*.OKT`.
- `med` — OctaMED.
- `mod` — ProTracker. The ProTracker format loader and Protracker4 replayer are installed.
- `s3m` — PS3M. Batch filenames include `S3M.*` and `*.S3M`.
- `smus` — IFF-SMUS. The installed batch pattern is `SMUS.*`.
- `xm` — FastTracker II. Batch filenames include `XM.*` and `*.XM`.

Used `RAM:DefIconsCLI SETTOOL TYPE=<type> TOOL="SYS:Programs/EaglePlayer/Eagleplayer" SAVE REPLACE` after a successful dry run for each type. All six saves reported return code 10 and DOS error 203 on the active update, with the persistent save verified. Direct read-back found the expected Default Tool and preserved Tool Types in both copies. `INFO TYPE=<type>` resolved each as a dedicated icon in both scopes, and `TEST` resolved two existing MOD files to EaglePlayer. These checks covered recognition and icon configuration. Workbench double-clicking and playback were outside the test.

The `music` parent still points to MultiView, and `cakewalk`, `cmus`, `dmcs` and `midi` still inherit it. No matching EaglePlayer replayer or installed MultiView datatype was found for those four types. Both copies of `DefIcons.prefs` and both `def_music.info` files matched their pre-change contents. The follow-up `CHECK` reported 124 recognition types, 48 direct icons, zero errors, and the same five warnings and one unverified tool recorded below.

## Video players and Default Tools

### MintVID040 1.4.0

Installed the 68040 release drawer in `SYS:Programs/MintVID040/`, with the ReAction and GadTools interfaces, `mrplay`, the guide and licences. The downloaded LHA matched the publisher's SHA-256 `67309f0b6eb36d4d42ed1f32dbf6be5657ec881045ec7e3b8fb47f9d28a9f49d`. Windows LHA readers reported an invalid trailing header after processing the entries. The individual archive members passed their checks, and installed files matched the extracted payload on read-back. [MintVID 1.4.0 release](https://github.com/boingball/MintVID/releases/tag/1.4.0)

The shipped graphical interfaces do not accept a Workbench project at startup. `SYS:Programs/MintVID040/PlayVideo` accepts one Workbench project, resolves its full AmigaDOS path, and hands it to `mrplay` in the half-size native Workbench window mode. The source is `VideoDefaultTool.c` in the installation drawer. CLI tests through this launcher opened AVI/MJPEG, QuickTime/MJPEG, raw MJPEG and an MPEG-1 program stream. The player reports the recognized codecs and leaves its window open at the end of playback until it is closed.

`avi`, `mjpeg`, `mpeg` and `quicktime` now have dedicated `PlayVideo` Default Tools in both `ENV:Sys` and `ENVARC:Sys`. `DefIconsCLI TEST` confirmed native icon resolution for the AVI, QuickTime and MPEG samples. The raw `.mjpeg` sample was classified as `jpeg`, so that file still resolves to the picture tree's MultiView tool. The dedicated `mjpeg` icon applies when the recognition hook actually returns `mjpeg`.

### ClariSSA 1.1

Installed the editor, original Workbench icon, settings, macros and SSA demo in `SYS:Programs/ClariSSA/` from the Amiga Format 61a coverdisk. The installed executable reports version 1.1. The vendor's three shared macros (`LoadWork.clssa`, `SaveWork.clssa` and `MakeFileGadgets.clssa`) were copied to `REXX:`, which resolves to `Workbench:S` on this A600. The original installer also references an optional second disk containing SSA-View and SSAPlay. Those players were absent from this coverdisk. [Amiga Format 61a disk image](https://www.planetemu.net/en/rom/commodore-amiga-coverdisks-adf/amiga-format-061-1994-06-23-future-publishing-gb-disk-1-of-3-o-jul-1994)

The first automated launch timed out while the editor was showing its registration form. After the form was completed at the A600, the editor opened and published the `CLARISSA` ARexx port. `SYS:Programs/ClariSSA/PlaySSAAnimation` passes the selected project to the editor using ARexx and starts playback using the same command as the coverdisk demo. It checks for the demo's `FORM` / `SSA ANIM` signature so a text subtitle with a `.ssa` extension is rejected. DefIcons recognizes `ssa` by extension. The launcher source is in the installation drawer.

AmiGent temporarily disconnected during the coverdisk test. After reconnecting, the test log showed that ClariSSA accepted both `LoadAnim` and `PlayAnim`. On-screen playback was not independently observed. `DefIconsCLI TEST` identified the demo as `ssa` and resolved it to `PlaySSAAnimation`. Both the active and persistent `def_ssa.info` copies matched on read-back.

### DefIcons verification

DefIconsCLI returned code 10 and DOS error 203 on the active phase of all five video association saves. Both scopes contained byte-identical icons with the requested Default Tool, and `INFO TYPE=<type>` showed a dedicated icon in each scope. Both copies of `DefIcons.prefs` and both `def_video.info` files retained their pre-change hashes. `CHECK` reported 124 recognition types, 53 direct icons, zero errors, and the existing five warnings and one unverified tool.

## DefIcons issues to track

- **DefIcons recognition and datatype decoding use separate rules.** The `picture` icon directly assigns `SYS:Utilities/MultiView`, and its child types inherit it in `ENV:Sys` and `ENVARC:Sys`. `DefIconsCLI TEST` recognized the sample ICO, PCX, REKO, Sun Raster, 80×64 TGA and big-endian TIFF, and each resolved to MultiView.
- **TGA recognition is limited by image dimensions.** The current `targa` rule matches `50 00 40 00` at byte offset 12, the little-endian TGA width and height fields for 80×64. The 16×16 sample decoded through the TGA datatype but DefIcons classified it as `project`, whose Default Tool is unset. The recognition rule is still in place. [TGA layout and detection notes](https://mirrors.xmission.com/aminet/util/dtype/TGAdt.readme)
- **Little-endian TIFF misses the current DefIcons rule.** The installed rules check `4D 4D 00 2A` and `4D 4D 2A 00`. The sample beginning with `49 49 2A 00` decoded with WarpTIFF but fell back to `project`. The big-endian sample matched `tiff` and resolved to MultiView.
- **PicView catalogues have a Workbench viewer.** The DefIcons rule matches the PicView catalogue signature `50 56 44 03` at byte offset 16. No matching 68k MultiView datatype was found locally or online. PicView 2.04 launches from Workbench, requires MUI 3.3 or later, and opens `.pv` catalogues through **Project → Open**. Its ARexx `OPENPROJECT` command accepts a filename. Direct double-clicking through a DefIcons Default Tool remains unverified, and the A600 association still points to MultiView. [PicView package and guide](https://mirrors.xmission.com/aminet/gfx/misc/PicView2.lha)
- **IconEdit opens Amiga icons.** For Windows `.ico` viewing, the installed IcoDT supplies the decoder for the existing MultiView association. [IconEdit manual](https://wiki.amigaos.net/wiki/AmigaOS_Manual:_Utilities#IconEdit)
- **Standard IFF SMUS can miss the new association.** The installed DefIcons rule checks for `SMUS` at byte offset 24. A standard `FORM SMUS` file has that form identifier at offset 8. As a result, some files EaglePlayer can play may never reach it through this Default Tool. The recognition rule was left intact. [IFF SMUS specification](https://wiki.amigaos.net/wiki/SMUS_IFF_Simple_Musical_Score)
- **The DefIconsCLI icon save status can disagree with the on-disk result.** During the Archive and ADF edits, `SAVE` reported DOS error 203 on the `ENV:` update after saving `ENVARC:`. Direct reads confirmed the intended Default Tool in both copies. Inspect both scopes before retrying or restoring. `SETTOOL` also rejected an empty value. Clearing the Archive root required `SETICON ... USESOURCE` with a staged copy of `def_archive.info` whose Default Tool field was cleared. The source icon needed a drawer-qualified path such as `RAM:DefIcons-9B61/arc.info`.
- **Archive and ADF associations.** The generic `archive` icon has an unset Default Tool. The supported child types use dedicated Voodoo-X associations. ADF was restored separately to `c:DAControl` so Workbench can mount it as a floppy. The disabled `(WRITEPROTECTED=No)` Tool Type was preserved.
- **Configuration check.** After datatype installation, `DefIconsCLI CHECK` reported a valid database and hierarchy, 124 recognition types, zero errors and zero missing or invalid icons. Return code 5 reflected unset Default Tools on `project`, `archive`, `diskarchive`, `install` and `anim`, plus the existing unresolved `System:Prefs/Pointer` path for `prefs`. Earlier checks confirmed that `SYS:Prefs/Pointer` exists.
- **Recovery copies.** The active and persistent databases and original Archive icons are backed up at `Workbench:Prefs/DefIconsCLI-A600-20261127-9B61/`. The folder also holds the original persistent ADF icon. Both installed `DefIcons.prefs` files and both `def_picture.info` files matched their pre-install SHA-256 values after the datatype work. The two database copies each had SHA-256 `f9167de6ee7e54d4677a456feb7e22da1e6ac29474a6d17828d6d2edb1442569`.

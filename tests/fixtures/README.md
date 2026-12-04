# DefIconsCLI recognition fixtures

The collection exercises representative valid files from native recognition
through generated default-icon selection and metadata. The media lives in
`files/` and the standalone DiskObjects live in `icons/`. Keep every `.info`
outside `files/` so Workbench and the identification test generate defaults.

## Host checks and regeneration

Run `make test-recognition-fixtures` for the fixture checks or `make test`
for the complete host suite. The target runs the Python verifier and uses
the existing INI exporter to check that each verified type is defined by
the pinned database. The verifier also checks inventories, SHA-256 and sizes,
binary structures, metadata, and the four byte-identical MOD variants.

Run `python tests/generate_recognition_fixtures.py --output <scratch-dir>` to
reproduce the payloads. Omit `--output` to rebuild the checked-in copies after
an intentional change. The generator uses Python, ImageMagick 7.1.2-36
(libjpeg-turbo 3.2.1 for the reference JPEG), and the VBCC toolchain's
`vasmm68k_mot` 1.9a. Tool versions can affect binary output. Review any
byte change before updating `manifest.csv`, `SOURCES.md` and the WinUAE baseline.

## Database and WinUAE

The designated database is the existing
[68000 deficons-124.prefs](68000/deficons-124.prefs), 2,752 bytes and 124 types.
Its SHA-256 is
`3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba`.
It matched the installed active WinUAE database byte for byte. Each manifest
row carries this hash. `UNVERIFIED` is reserved for a sample without an established
native expectation. Record a separate checksum and native baseline when testing
another recognition database.

From the repository root, use the Python interpreter that has Amigent installed.

```powershell
make -B CPU=68000 all
python tests/run_recognition_winuae.py build/DefIconsCLI test-output/fixture-run-01
```

The runner pins the saved `WinUAE` profile to loopback and verifies returned
identity and AmigaOS 3.2. It creates a fresh RAM drawer, reads back uploaded
bytes, sets the AmigaDOS script protection bit, and runs the script and Hunk.
It compares `TEST EXPECT`, `INFO` and `CHECK` against the checked-in
[WinUAE baseline](winuae-baseline.json). A separate `icons` drawer contains
temporary text targets so `TEST` can load the three standalone real icons.
`--observe` collects a candidate snapshot for review while retaining checksum
and `EXPECT` checks. The runner records evidence locally and retains the
disposable RAM drawer for Workbench inspection. Choose a new output directory
for each run.

For manual acceptance, copy the two directories separately into a disposable
guest drawer. Set `Protect <drawer>/files/hello.script +s`. Open `files`
in Workbench, choose **View By → Icon** and **Show → All Files**, and inspect
the default art without snapshotting the drawer. Run the existing diagnostics.

```text
DefIconsCLI TEST <drawer>/files/music.mod EXPECT mod
DefIconsCLI INFO TYPE=mod
DefIconsCLI CHECK TYPE=mod VERBOSE
```

`TEST` shows the native recognised type and the file-associated DiskObject.
`INFO` shows direct, inherited and generic filesystem lookups separately in
active and persistent scopes. Compare the active/persistent paths and icon
bytes alongside the native metadata. The provider exposes generated icon
metadata, while the filesystem lookup supplies the source candidates.
Workbench cache provenance requires separate evidence. `CHECK` uses archive-first
configuration diagnostics and can return 5 for legitimate configuration
warnings even when the icon is readable.

## Phase 2B mutation regression

Use a disposable WinUAE boot environment with a unique test recognition type
and an isolated persistent backing store. Back up and hash both recognition
databases and record whether the fixture type has dedicated icons. Keep the
native recognition test payload and protection settings fixed. Run the
following only on that disposable type and verify each step with `TEST`,
`INFO`, `CHECK` and before/after DiskObject readbacks.

1. Run `SETICON TYPE=<type> ICON=<source> DRYRUN`, then do an `APPLY`
   using Classic artwork. Repeat with NewIcons or Colour artwork and
   `REPLACE SAVE`. With the default policy, verify the target's existing
   Default Tool and application ToolTypes together with the supplied art.
   Repeat with `USESOURCE` and compare the supplied metadata. Compare
   classic planar frames, Colour `FORM ICON` frames and NewIcons graphics.
2. Establish deliberately different active and archived icons, then run
   `SETTOOLTYPE TYPE=<type> KEY=MODE VALUE=Playback APPLY REPLACE`.
   Confirm the other scope, Default Tool, artwork, flag and disabled entry.
   Run `FLAG`, `ENABLE` and `DISABLE` on individual keys and confirm
   ordering and values. Repeat with `SAVE` and verify both scopes.
3. Run `DELETETOOLTYPE TYPE=<type> KEY=VERBOSE` first as a preview and
   then with `APPLY` and `SAVE` on fresh baselines. Test missing keys.
   Use `classic.info` to verify a case-insensitive duplicate `MODE`
   refusal, and NewIcons to verify that mutations of `IM1`/`IM2` are
   refused. Compare complete icon bytes after each refusal. The native
   fixture runner counts duplicate application keys from the `TEST` listing.
4. Run `DELETEICON TYPE=<type> APPLY` with a dedicated active icon and
   no archived counterpart. Confirm the dedicated icon disappears and the
   same recognised type inherits its parent icon or uses a generic
   fallback. With an archived dedicated icon, verify `APPLY` refuses.
   Then verify `SAVE` removes the dedicated icons in both scopes while
   the recognition database remains byte-identical.
5. Refresh or reopen the Workbench drawer after each mutation, inspect the
   displayed icon and repeat the native diagnostics. Reboot only the
   disposable guest and check that APPLY-only differences disappear and
   SAVE persists. Confirm original databases and icon state after restoring
   the test environment.

The fixture tree and related scripts are development assets. Standard Git
exports omit them. For a manually built runtime LHA or ZIP, stage only the
normal production binary and release documentation, then list the archive to
verify fixture exclusion.

See the [implementation report](../../FILE_RECOGNITION_FIXTURES_IMPLEMENTATION_REPORT.md)
for results and remaining acceptance work.

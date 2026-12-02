# DefIconsCli: ENV:, ENVARC: and Persistent Default Icons

**Historical design context:** This records the 18 November 2026 investigation
and later observations. Its proposals, checklist and compatibility
expectations reflect their time; consult [project status](PROJECT_STATUS.md)
and production source for current behavior and outstanding work. The
startup and storage evidence remains relevant.

**Technical design note**  
**Date:** 18 November 2026  
**Applies to:** Classic AmigaOS, particularly the AmigaOS 3.2-style startup configuration examined here  
**Source reviewed:** Uploaded `Startup-Sequence`, version `Startup-Sequence_HardDrive 47.25 (10.2.2025)`

**Scope note:** The Startup-Sequence evidence below describes one earlier
configuration and is not assumed to describe every test machine. On the real
68040 target checked on 18 November 2026, `ENV:` resolved to
`RAM Disk:ENV` and `ENVARC:` to `Workbench:Prefs/Env-Archive`. An explicit
`INFO` read had previously accessed an active icon under `RAM Disk:ENV/sys`.
A later test in the unique, disposable `DefIconsCLI-SaveProbe-20261118`
namespace found the two assignments independent for those paths: an archived
marker was not available through ENV, active-only writes did not appear in
ENVARC, and changing the archived file did not change an existing active
copy. Both writes are needed for SAVE on that boot. The test files and
directories were removed. This observation does not characterize every
AmigaDOS filesystem, external-link type, or startup configuration.

## Executive summary

The apparent difference between `ENV:Sys/` and `ENVARC:Sys/` is **expected** on the examined Amiga. Its startup script enables an AmigaOS 3.2 RAM-handler feature called an **external hardlink**, making archived environment files available **on demand** rather than copying the entire archive to RAM during boot.

This is **not a whitelist of default icon names**. The files visibly present in `ENV:Sys/` reflect files that have been accessed or created in the active environment; the full persistent set remains in `ENVARC:Sys/`.

For **DefIconsCli**, distinguish two operations:

- **Apply for this session:** install or update the active icon under `ENV:Sys/`.
- **Save permanently:** install or update the persistent icon under `ENVARC:Sys/` **and** update its active counterpart in `ENV:Sys/` so the current session is not left using an older copy.

Use the **logical assigns** `ENV:` and `ENVARC:` rather than hardcoding a volume or a physical path. Do not bulk-copy the icon archive into RAM merely to enumerate or manage it.

> **Important qualification:** The OS 3.2 FAQ documents retrieval on demand, but does not itself specify every cache-invalidation, directory-enumeration, or live Workbench icon-refresh edge case. The recommended dual-write strategy is therefore a conservative application design choice, and the test plan below calls out behaviour that should be verified on the target OS build.

> **DefIconsCLI v0.4.0 scope:** `CLONEICON` remains create-only and refuses
> existing icons. `SETICON` and `SETTOOL` require explicit `REPLACE` for an
> existing destination, retain a verified backup, stage metadata through
> icon.library, and roll back when safe. All mutation defaults to DRYRUN;
> SAVE stages ENVARC before ENV and reports partial results. The production
> commands were hardware-tested only against disposable roots.

## 1. Evidence from the actual Startup-Sequence

The uploaded file contains these commands, in this order:

```amigados
If EXISTS ENVARC:
   MakeLink RAM:ENV to ENVARC: FORCE
Else
   MakeDir RAM:ENV
EndIf
MakeDir RAM:T RAM:Clipboards

Resident C:Assign PURE

Assign ENV: RAM:ENV
```

Interpretation:

1. If `ENVARC:` exists, `RAM:ENV` is created as an **external hardlink** to the archive. This is an AmigaOS 3.2 RAM-handler feature, not ordinary cross-volume hardlink support for arbitrary file systems.
2. If `ENVARC:` does not exist, a normal `RAM:ENV` directory is created instead. The lazy archive behaviour is then unavailable.
3. The `ENV:` assign points at `RAM:ENV` in either case.
4. The startup script does **not** run the older bulk `Copy ENVARC: RAM:ENV ALL` operation.

Later, the same uploaded file contains:

```amigados
MakeLink RAM:Disk.info TO ENVARC:Sys/def_RAM.info SOFT
```

This is **a separate soft link** used for the **RAM Disk's Workbench icon**. It points directly at the archived `def_RAM.info` and should not be confused with the external hardlink used for `RAM:ENV`.

**No Startup-Sequence modification is required** for DefIconsCli to work with the inspected configuration.

## 2. How the environment works

### 2.1 The conventional Amiga layout

| Logical path | Typical role | Reboot persistence |
| --- | --- | --- |
| `ENVARC:` | Saved environment and preferences archive, normally on disk | Yes, assuming durable storage |
| `ENV:` | Active working environment | Normally no; it is rebuilt on boot |
| `ENVARC:Sys/def_*.info` | Saved default icon images | Yes |
| `ENV:Sys/def_*.info` | Active default icon images | Not on its own |

AmigaOS documentation describes `ENV:` as the working cache and `ENVARC:` as the archive. Classic preference editors commonly distinguish **Use** (active settings) from **Save** (active and archived settings).

### 2.2 Older, eager-copy arrangement

Older startup configurations typically create `RAM:ENV` and copy the contents of `ENVARC:` into it at boot, for example:

```amigados
Copy >NIL: ENVARC: RAM:ENV ALL NOREQ
```

The advantage is that the working environment is already resident. The disadvantage is the startup cost and RAM use for files that may never be needed, including large collections of default icons.

### 2.3 AmigaOS 3.2 copy on demand

The AmigaOS 3.2 FAQ, question **13.4**, explicitly describes the `MakeLink RAM:ENV to ENVARC: FORCE` command as an external hardlink that retrieves archived files when accessed through the RAM environment. It says this avoids unnecessary copies, conserves memory and slightly improves boot time.

Conceptually:

```text
Persistent storage                     RAM-backed working environment
ENVARC:Sys/                            ENV:Sys/
  def_drawer.info  ----------------->    def_drawer.info  (when needed)
  def_mod.info     ----------------->    def_mod.info     (when needed)
  def_archive.info                     (not yet materialised)
  def_iff.info                         (not yet materialised)
  ...                                  ...
```

The arrows represent **retrieval on access**, not a permanent linkage between two independently edited file contents.

The screenshot supplied with the discussion showed only a handful of entries on the `ENV:` side and many more default icons in `ENVARC:`. That is consistent with this mechanism. It does **not**, by itself, prove exactly which program accessed each cached file.

**The RAM saving comes from not materialising unused files**, not from AmigaOS having a special list of icon types that it allows in RAM.

## 3. Implications for DefIconsCli

### 3.1 Treat ENVARC: as the persistent source of truth

When listing available default icons for management, prefer to enumerate:

```text
ENVARC:Sys/def_*.info
```

Do not infer that an icon is uninstalled simply because it does not appear in `ENV:Sys/`. On an OS 3.2 system that is a likely false negative.

For **the currently effective icon**, the active environment matters too: an `ENV:` copy may override or differ from the archived version during the present session.

A useful user-facing status model is:

| Archived icon | Active icon | Suggested display |
| --- | --- | --- |
| Present | Absent/not yet materialised | Saved; available on demand |
| Present | Present, identical | Saved and active |
| Present | Present, different | Active differs from saved |
| Absent | Present | Session-only icon |
| Absent | Absent | No custom icon found |

**Caution:** Merely probing the active path might itself cause demand loading. To display these states without disrupting RAM use, first establish whether the target OS offers a non-materialising cache inspection method; otherwise label the state as a logical/derived status instead of promising a physically resident/not-resident result.

### 3.2 Define Apply and Save explicitly

**Apply / Use (temporary)**

- Write the new `def_*.info` into `ENV:Sys/` for the current session.
- Leave `ENVARC:Sys/` unchanged.
- Warn that the modification may be lost when the machine restarts.

**Save (persistent)**

- Ensure `ENVARC:` is available and writable.
- For a replacement-oriented future feature, back up an existing archived
  icon before replacing it.
- Write and verify the new icon to `ENVARC:Sys/`.
- Update `ENV:Sys/` with the same file for the current session.
- Report both results independently. A successful archive write and a failed active update must not be described as complete success.

`CLONEICON` remains a hard refusal when either destination exists. `SETICON`
and `SETTOOL` are the replacement-capable commands: they require `REPLACE`,
make and verify a unique backup, stage the new DiskObject through
`PutIconTagList`, and attempt rollback if installation or verification fails.
All three commands also preflight DOS object identity: existing file locks,
parent locks plus final filenames for absent targets, and the active target
against the physical SYS archive fallback. Indeterminate required identity is
a refusal rather than evidence that ENV and ENVARC are independent.

Conceptual CLI example (use a real icon source and test command semantics on the target system):

```amigados
; Temporary active replacement
Copy "MyIcons/def_iff.info" "ENV:Sys/def_iff.info"

; Permanent replacement plus current-session update
Copy "MyIcons/def_iff.info" "ENVARC:Sys/def_iff.info"
Copy "MyIcons/def_iff.info" "ENV:Sys/def_iff.info"
```

These commands illustrate destination choice, **not** a complete error-safe transaction. In C, handle protection bits, overwrite semantics, disk-full errors, partial writes, and file close/flush errors. Avoid relying on an implicit overwrite or assuming an existing icon is writable.

### 3.3 Why write both locations?

With lazy loading, there are at least two relevant states: archived content on disk and content already loaded into the active RAM environment. If DefIconsCli replaces the archive only, a previously loaded working copy may remain stale. Writing both locations gives a straightforward, predictable rule for the application.

The OS 3.2 FAQ confirms *on-demand retrieval* but is not a complete guarantee about automatic live cache invalidation after an archived file changes. The dual-write policy avoids needing to depend on that unspecified detail.

#### v0.4.0 hardware observation

The current 68040 target did not expose a marker written only under
`ENVARC:DefIconsCLI-SaveProbe-20261118` through the corresponding `ENV:` path.
An active-only marker likewise did not appear under ENVARC. After creating
the same-named marker in both roots, changing the archived content left the
active content unchanged. This demonstrates independent storage for the
tested directories on that boot; it is not evidence that all `ENV:` assigns
or filesystem links behave this way. SAVE writes and verifies both locations
for this reason. No live `ENV:Sys` or `ENVARC:Sys` icon was modified.

### 3.4 Avoid unnecessary RAM consumption

- Enumerate the **archive** to show what icons are available.
- Do not open/read every icon through `ENV:` merely to build a list.
- Load icon image data only for the preview, comparison or edit currently required.
- Free icon and image objects when they are no longer required.
- Do not implement an automatic `ENVARC:` to `ENV:` bulk copy as a workaround.

This is especially relevant to classic machines with tight RAM budgets.

### 3.5 Icon images and DefIcons classification rules are different

A default icon file (`def_iff.info`, `def_archive.info`, etc.) describes an **icon image and associated metadata**. DefIcons file-type recognition also depends on its own configuration and matching rules.

Replacing `def_iff.info` does **not automatically mean** that DefIcons has learned to classify another file format as IFF. If DefIconsCli is to edit classification rules, that deserves a **separate feature, storage investigation and save/restore contract**.

**Do not conflate** the two data types in the application architecture.

### 3.6 The special case of def_RAM.info

The inspected startup script links:

```amigados
MakeLink RAM:Disk.info TO ENVARC:Sys/def_RAM.info SOFT
```

Therefore, `ENVARC:Sys/def_RAM.info` is especially important to the RAM Disk icon at boot. When changing this icon:

- Preserve a backup of the archived file.
- Update the archived file for the next boot.
- Do not assume that changing it refreshes an icon already displayed by Workbench; test whether Workbench must be refreshed or restarted.
- Preserve the distinct external-hardlink versus soft-link terminology.

## 4. Recommended application architecture

A minimal separation of concerns:

```text
Icon discovery
    -> list default icons from ENVARC:Sys/

Icon metadata operation
  -> GetDiskObject from source or effective inherited icon
  -> change only requested metadata
  -> PutIconTagList into a unique staging directory

Persistence service
  -> Apply: stage, verify, and install under ENV:Sys/
  -> Save: backup and install ENVARC:Sys/, then ENV:Sys/
  -> rollback an individual failed replacement when safe

UI / CLI reporting
    -> show archived state, active state, and per-destination errors
```

The implemented commands are `SETICON TYPE=<type> ICON=<file> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]` and `SETTOOL TYPE=<type> TOOL=<path> [DRYRUN|APPLY|SAVE] [REPLACE]`. DRYRUN is the default. `PRESERVETOOL` preserves each destination's own Default Tool, or that scope's effective inherited tool when creating a child; APPLY only uses ENV. `USESOURCE` uses the supplied icon's Default Tool and ToolTypes. SETTOOL clones an inherited icon before changing its Default Tool. `REPLACE` is required for existing targets. Backups are retained after successful replacement, and their paths are printed for recovery. Production post-write verification checks that the icon reloads and the requested Default Tool matches; the disposable hardware harness separately compares additional metadata and artwork fields.

## 5. Compatibility expectations

| Environment | Expected setup | DefIconsCli requirement |
| --- | --- | --- |
| Classic AmigaOS with bulk ENV copy | `ENV:` populated at boot | Dual-write Apply/Save still works |
| AmigaOS 3.2 RAM external hardlink | `ENV:` loads archive entries on demand | Never equate absence in RAM with absence from archive |
| Custom ENV handler / third-party patch | Behaviour may vary | Use assigns and DOS APIs; verify rather than hardcode assumptions |
| `ENVARC:` missing or read-only | No normal persistent target | Apply may still work; Save must fail visibly or use a documented alternative |

Avoid deciding capabilities from the Workbench version string alone. Where practical, test real file-system behaviour on a disposable test path.

For offline preference files, BACKUP/IMPORT/DELETE share an
destination policy: every logical output beneath `ENV:` or `ENVARC:` is refused,
as is a direct output whose parent lock exactly matches either protected root.
The SYS archive parent protects `deficons.prefs` but not unrelated filenames.
This is `LOCK_SAME` object-identity protection, not a claim that every custom
handler, link or unavailable assignment can be enumerated. A genuinely missing
protected parent does not block a separate ordinary output; any other
inspection error causes refusal. RESTORE and the explicit IMPORT/DELETE
APPLY/SAVE modes are intentionally exempt because they are authorized
installation paths. Direct database APPLY uses ENV only; SAVE writes ENVARC
then ENV through the RESTORE stage/verify/rollback primitives. Logical
ENV/ENVARC aliases are collapsed to one destination when DOS identity proves
they are the same file.

Phase 2 WinUAE testing exposed a lazy-ENV collision: after moving the active
database aside, the ENV handler recreated that name and the staged Rename
returned DOS 203. APPLY and the active half of SAVE now preserve a verified
recovery copy, write a verified active shadow directly, and restore those bytes
if installation or verification fails. ENVARC continues to use staged
same-volume Rename. A persistent commit can leave an empty recovery directory
locked by a running object; this is reported as RC 5 with its path and becomes
removable after that object or the system restarts.

## 6. Verification and regression test plan

Use a **disposable uniquely named `.info` file** in a backup or test installation; do not overwrite supplied system defaults during the first tests.

1. **Clean boot inspection.** Compare directory listings under `ENVARC:Sys/` and `ENV:Sys/`. Record that enumeration and GUI tools themselves may influence the cache.
2. **On-demand read.** Select a known archived entry; read it via `ENV:` and inspect whether it becomes materialised in RAM. Redirect binary output to `NIL:` if testing from Shell. Check behaviour with the exact installed RAM handler.
3. **Session-only Apply.** Replace only the active test icon. Verify the archived file is unchanged. Reboot and confirm the temporary change disappears.
4. **Persistent Save.** Save to archive and active environment; reboot and confirm that the new icon persists.
5. **Already-cached replacement.** Load the old icon first, then replace it through Save. Verify that a subsequent access sees the new icon in the same session and after a reboot.
6. **Archive-only replacement.** Replace only the test icon in `ENVARC:` while an old `ENV:` version exists. Document the actual invalidation behaviour rather than assuming it.
7. **RAM Disk icon.** Back up `def_RAM.info`, replace it, restart or refresh Workbench as appropriate, then verify the displayed RAM Disk icon. Restore the original afterward.
8. **Failure injection.** Test read-only destinations, protected files, full disk, missing `ENVARC:`, interrupted copy, and missing source file. Check rollback/reporting.
9. **Legacy OS installation.** Run Apply and Save tests with a traditional eager-copy environment.
10. **Memory and boot impact.** Compare DefIconsCli's archive-first enumeration with an implementation that reads all icons through `ENV:`; avoid accidental bulk materialisation.

The precise behaviour of directory enumeration, cache invalidation, soft-link changes and Workbench refresh should be recorded as **verified test results**, not inferred solely from the FAQ.

## 7. Implementation checklist

- [x] Use `ENV:` and `ENVARC:` assigns, not hardcoded drive names.
- [ ] Enumerate permanent `def_*.info` icons from the archive.
- [x] Distinguish Use/Apply from Save in CLI and documentation.
- [x] Write active and archived destinations for Save.
- [x] Back up existing icons before replacement.
- [x] Verify staged writes and report destination-specific stage results.
- [ ] Avoid forced loading of all archived icons into RAM.
- [ ] Distinguish icon-image management from classification-rule management.
- [ ] Handle `def_RAM.info` with its startup soft link in mind.
- [ ] Test on both eager-copy and lazy-copy environments.
- [ ] Verify immediate Workbench refresh behaviour rather than promising it.
- [x] Document backup paths and recovery guidance.

## 8. Sources

### Examined user-provided materials

1. Uploaded **`Startup-Sequence`**, version `Startup-Sequence_HardDrive 47.25 (10.2.2025)`. Confirmed the `MakeLink RAM:ENV to ENVARC: FORCE`, `Assign ENV: RAM:ENV`, and `MakeLink RAM:Disk.info TO ENVARC:Sys/def_RAM.info SOFT` commands.
2. Supplied screenshot comparing `RAM:ENV/Sys/` with `DH0:Prefs/Env-Archive/Sys/`.

### Public documentation

1. **AmigaOS 3.2 FAQ, section 13.4**, on RAM-handler external hardlinks and copy-on-demand: https://www.amigaportal.cz/node/149233
2. **AmigaOS Manual: Additional Amiga Directories**, descriptions of `ENVARC:` and `ENV:`: https://wiki.amigaos.net/wiki/AmigaOS_Manual%3A_AmigaDOS_Additional_Amiga_Directories
3. **AmigaOS documentation: Preferences**, Use and Save behaviour: https://wiki.amigaos.net/wiki/Preferences
4. **AmigaOS Manual: AmigaDOS Command Reference**, `MakeLink` and related commands: https://wiki.amigaos.net/wiki/AmigaOS_Manual%3A_AmigaDOS_Command_Reference

---

**Bottom line:** On the inspected Amiga, `ENVARC:Sys/` is where DefIconsCli should look for and preserve the **permanent** default icons, while `ENV:Sys/` is the **active** working environment. Support both without defeating AmigaOS 3.2's on-demand RAM optimisation.

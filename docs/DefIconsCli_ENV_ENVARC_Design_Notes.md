# DefIconsCli: ENV:, ENVARC: and Persistent Default Icons

**Technical design note**  
**Date:** 18 November 2026  
**Applies to:** Classic AmigaOS, particularly the AmigaOS 3.2-style startup configuration examined here  
**Source reviewed:** Uploaded `Startup-Sequence`, version `Startup-Sequence_HardDrive 47.25 (10.2.2025)`

**Scope note:** The Startup-Sequence evidence below describes the earlier
configuration from which this note was written. It must not be assumed to
describe every test machine. On the real 68040 target checked on 18 November
2026, `ENV:` resolved to `RAM Disk:ENV` and `ENVARC:` to
`Workbench:Prefs/Env-Archive`; an explicit `INFO` read resolved an accessed
active icon under `RAM Disk:ENV/sys` and its saved counterpart under
`Workbench:Prefs/Env-Archive/Sys`. That observation is consistent with
on-demand active materialisation, but did not prove that the real machine
uses the same external-hardlink arrangement as the reviewed Startup-Sequence.
No writes through the live assignments were used to test their relationship.

## Executive summary

The apparent difference between `ENV:Sys/` and `ENVARC:Sys/` is **expected** on the examined Amiga. Its startup script enables an AmigaOS 3.2 RAM-handler feature called an **external hardlink**, making archived environment files available **on demand** rather than copying the entire archive to RAM during boot.

This is **not a whitelist of default icon names**. The files visibly present in `ENV:Sys/` reflect files that have been accessed or created in the active environment; the full persistent set remains in `ENVARC:Sys/`.

For **DefIconsCli**, distinguish two operations:

- **Apply for this session:** install or update the active icon under `ENV:Sys/`.
- **Save permanently:** install or update the persistent icon under `ENVARC:Sys/` **and** update its active counterpart in `ENV:Sys/` so the current session is not left using an older copy.

Use the **logical assigns** `ENV:` and `ENVARC:` rather than hardcoding a volume or a physical path. Do not bulk-copy the icon archive into RAM merely to enumerate or manage it.

> **Important qualification:** The OS 3.2 FAQ documents retrieval on demand, but does not itself specify every cache-invalidation, directory-enumeration, or live Workbench icon-refresh edge case. The recommended dual-write strategy is therefore a conservative application design choice, and the test plan below calls out behaviour that should be verified on the target OS build.

> **DefIconsCLI v0.3.0 scope:** `CLONEICON` only creates a new dedicated icon
> when neither the active nor persistent destination exists. It never replaces
> or backs up an existing icon. Its DRYRUN previews both scopes; APPLY writes
> only ENV; SAVE stages and verifies ENVARC first, then ENV. These clone
> semantics are stricter than the general replacement design options below.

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

For the v0.3.0 **CLONEICON** command, an existing active or archived target is
instead a hard refusal; there is no backup, replacement, FORCE, or OVERWRITE
option. The replacement guidance here describes a future icon-editing
operation and must not be applied to CLONEICON.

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

Icon reader/editor
    -> load a selected source .info file
    -> preserve intended icon metadata

Persistence service
    -> Apply: write ENV:Sys/
    -> Save: backup, write ENVARC:Sys/, verify, then update ENV:Sys/
    -> Restore: restore archive backup and re-apply active copy

UI / CLI reporting
    -> show archived state, active state, and per-destination errors
```

Recommended command semantics for DefIconsCli (proposed names, not claims about its existing command-line interface):

- `list`: enumerate persistent icons, optionally compare selected active versions.
- `apply`: install an icon into `ENV:` for this session.
- `save`: install persistently and activate now.
- `backup` / `restore`: protect existing `.info` files.
- `verify`: compare file contents or deliberate icon metadata, according to what the user wants to check.

Consider supporting a read-only **dry run** that reports target paths and overwrite actions before any changes are made.

## 5. Compatibility expectations

| Environment | Expected setup | DefIconsCli requirement |
| --- | --- | --- |
| Classic AmigaOS with bulk ENV copy | `ENV:` populated at boot | Dual-write Apply/Save still works |
| AmigaOS 3.2 RAM external hardlink | `ENV:` loads archive entries on demand | Never equate absence in RAM with absence from archive |
| Custom ENV handler / third-party patch | Behaviour may vary | Use assigns and DOS APIs; verify rather than hardcode assumptions |
| `ENVARC:` missing or read-only | No normal persistent target | Apply may still work; Save must fail visibly or use a documented alternative |

Avoid deciding capabilities from the Workbench version string alone. Where practical, test real file-system behaviour on a disposable test path.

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

- [ ] Use `ENV:` and `ENVARC:` assigns, not hardcoded drive names.
- [ ] Enumerate permanent `def_*.info` icons from the archive.
- [ ] Distinguish Use/Apply from Save in CLI and documentation.
- [ ] Write active and archived destinations for Save.
- [ ] Back up existing archived icons before destructive changes.
- [ ] Verify writes and provide destination-specific error messages.
- [ ] Avoid forced loading of all archived icons into RAM.
- [ ] Distinguish icon-image management from classification-rule management.
- [ ] Handle `def_RAM.info` with its startup soft link in mind.
- [ ] Test on both eager-copy and lazy-copy environments.
- [ ] Verify immediate Workbench refresh behaviour rather than promising it.
- [ ] Document restore/recovery procedures.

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

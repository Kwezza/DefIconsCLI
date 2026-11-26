# Native DefIcons identification implementation report

Status date: 25 November 2026

## Implemented

`DefIconsCLI TEST <filename> [EXPECT <type>]` now performs
read-only identification through the active AmigaOS 3.2 global icon.library
identification hook.

The implementation opens and closes the shared icon.library instance used by
the existing icon resolver. It queries the global hook with
`ICONCTRLA_GetGlobalIdentifyHook`, then calls `GetIconTagList()` with:

- `ICONGETA_IdentifyBuffer`, pointing to a 256-byte buffer;
- `ICONGETA_IdentifyOnly=TRUE`;
- `ICONA_ErrorCode`.

`DATABASE` is not accepted with TEST. The invalid combination is rejected
during argument validation before the alternative path is read, the target
file is identified, or icons are resolved. Other commands retain their
existing DATABASE support.

The V47 AutoDocs specify that a successful identify-only request returns
`NULL`, clears the error code, and writes the raw type into the buffer. A
returned DiskObject with an empty identification buffer is treated as a
provider that did not implement `IdentifyOnly`; the DiskObject is freed. All
successfully returned DiskObjects are released with `FreeDiskObject()`.

A second call retrieves the icon associated with the file. It uses
`ICONGETA_FailIfUnavailable=FALSE`, `ICONGETA_IsDefaultIcon`,
`ICONGETA_GetPaletteMappedIcon=FALSE`, `ICONGETA_RemapIcon=FALSE`, and
`ICONGETA_GenerateImageMasks=FALSE`. This avoids display remapping while
preserving classic DiskObject dimensions and metadata. The report contains
Workbench type, Default Tool, every bounded ToolType entry, stack size, and
dimensions.

For a file with a real `.info`, the filename call returns that real icon.
The command therefore makes another named-default call with
`ICONGETA_GetDefaultName`; this is what retrieves the default metadata without
removing or hiding the real icon. The selected parent type comes from the
existing parsed hierarchy when available, allowing an inherited active icon
to be requested by name.

Hierarchy metadata is read only from `ENV:DefIcons.prefs`, matching the active
engine. TEST does not fall back to `ENVARC:DefIcons.prefs`; an inaccessible or
invalid active database leaves hierarchy unavailable while native
identification and DiskObject metadata remain reportable.

`ENV:Sys` and `ENVARC:Sys` paths, ownership, inheritance and generic fallback
availability are still filesystem-derived resolver results. The output
explicitly labels them as inferred candidates rather than claiming runtime
provenance. The native command reuses the selected database only for this
context; recognition is never reimplemented from its rules.

## Versions

- `icon.library` V47 is required for `ICONGETA_IdentifyBuffer` and
  `ICONGETA_IdentifyOnly`.
- DefIcons 47.8 or newer is the minimum documented OS 3.2 provider version;
  its release notes say it added support for those tags.
- A DefIcons 47.1-47.7 process may install an identification hook but cannot
  be assumed to support identify-only requests.

The installed test target reported `icon.library 47.5`, Workbench 47.5 and
DefIcons 47.9.

## Target verification

The 68000 production build completed with VBCC. On the configured WinUAE
AmigaOS 3.2 target the native command verified:

- `Workbench:Temp/amigent.lha` as `lharc`, including PASS for
  `EXPECT lharc`;
- ASCII text with a path containing spaces as `ascii`;
- an ILBM/IFF image as `ilbm`, inherited from the `picture` icon;
- an Amiga executable as `tool`, with no Default Tool;
- an unknown binary payload as `project`, demonstrating the successful
  generic fallback is distinct from unsupported identification;
- a file with its own `.info`, reported as a real `WBDRAWER` DiskObject while
  separately retrieving the `project` default;
- a missing path, returned as missing with AmigaDOS code 10;
- an expected-type mismatch, returned as warning code 5;
- TEST with `DATABASE`, with `DATABASE` plus EXPECT, and with a nonexistent
  DATABASE path, all rejected with code 10 before access;
- DATABASE before the filename and the `DATABASE <path>` keyword/value syntax,
  confirming ReadArgs position handling does not bypass the restriction;
- `INFO DATABASE=ENV:DefIcons.prefs`, confirming another supported command
  retains its existing DATABASE behavior.

The LHA, ASCII, IFF, executable and real-icon cases returned 0 for matching
EXPECT values. No target preferences or installed icon files were modified.

Host tests also cover case-insensitive EXPECT comparison and report cleanup.
The existing icon-resolver and CHECK suites passed after the new command was
linked.

## Live-rule and ARexx boundaries

Previous target evidence described external replacement and restoration of
`ENV:DefIcons.prefs` producing `project -> lharc` behavior without restarting
Workbench. This session did not repeat that mutation because the repository's
Amiga integration policy forbids modifying installed recognition rules through
Amigent. The production TEST path still calls the active hook on every
invocation and requires no Workbench refresh or explicit database reload.
Users testing a modified recognition database must apply it explicitly before
invoking TEST; TEST never installs, backs up, restores, or activates one.

An ARexx comparison attempt was abandoned after a malformed reference left a
`rx` process waiting behind a "Please insert volume" requester and blocked the
DefIcons port. The target was cleanly restarted; no persistent file was
changed. ARexx remains a verification reference only and is not used by the
TEST implementation.

## Remaining unconfirmed

- Installed `ENV:DefIcons.prefs` deletion/restoration activation was not
  repeated in this session.
- ARexx/native comparison remains unconfirmed for this implementation.
- Physical hardware was not used; the verified target is the configured
  WinUAE 68030 guest running the 68000 production binary.
- The unavailable-active-database continuation path was not forced on target
  because the integration policy forbids moving or replacing the installed
  `ENV:DefIcons.prefs`; it is implemented and covered by the command flow.
- The explicit native API does not expose a runtime source path, so
  inferred template provenance cannot prove which file Workbench cached.

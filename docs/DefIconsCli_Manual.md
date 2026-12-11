# DefIconsCLI User Manual

Version 1.1.0 for AmigaOS 3.2 (Workbench V47)

Use DefIconsCLI from the Amiga Shell to see how DefIcons recognises a
file, change the icon or program it uses in Workbench, or add rules for
a new file type. The Quick Start below walks you through these tasks.

For a shorter syntax reference, see the [Command List](CommandList.md).
For details of the database format and how AmigaOS handles it, see the
[DefIcons Technical Reference](DefIcons_Technical_Reference.md).

## Quick Start

### 1. Open a Shell

Use AmigaOS 3.2 (Workbench V47) with DefIcons running. If you unpacked
`DefIconsCLI` to the RAM Disk, copy it to `C:` to run it from any Shell.

```
Copy RAM:DefIconsCLI C:
DefIconsCLI LIST
```

`LIST` shows the file types DefIcons knows about. Type `DefIconsCLI HELP`
for the built-in command reference.

### 2. Check a file

Replace the example path with a file on your Amiga. Quote paths that
contain spaces.

```
DefIconsCLI TEST "Work:Audio/My Sample.wav"
```

`TEST` shows the recognised type, icon and Default Tool. If it reports
`Real .info file: Yes`, Workbench uses the file's own icon. To try a
default icon change, choose a file without its own `.info` and select
**Show All Files** in its Workbench drawer.

If `TEST` reports `wav`, run `DefIconsCLI INFO TYPE=wav` to see the
current and saved icons and their Default Tools.

### 3. Try a different Default Tool

Replace `Work:Audio/Player` with the full path to your player. If `INFO`
shows `Own` for either icon, back up the dedicated icon and add `REPLACE`
to the command, including the preview. See [What to back up](#92-what-to-back-up).

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player DRYRUN
```

Read the preview, then repeat with `APPLY` in place of `DRYRUN` to try it
until you restart. In Workbench, choose **Update** from the **Window**
menu and double-click your test file. To keep the change, preview again
with `DRYRUN REPLACE`, then repeat with `SAVE REPLACE`.

### 4. Export an INI file and import a new type

Use `LIST` to check that `mod` exists, `quicknote` is unused and `ascii`
is a child of `project`. Export `mod` to use as a template.

```
DefIconsCLI EXPORT INI TYPE=mod >RAM:quicknote.ini *>RAM:quicknote-errors.txt
```

If the export succeeds, open `RAM:quicknote.ini` in a text editor and
change `Name=` to `quicknote`, `Parent=` to `project` and replace the
`[Rules]` section as shown below. This matches file names ending in
`.quicknote`.

```ini
[DefIcons]
Version=1
Scope=Type

[Type]
Name=quicknote
Parent=project

[Rules]
Rule1=NAMEPATTERN,"#?.quicknote"
Rule2=END
```

Preview inserting the new type before the general `ascii` rule so
DefIcons tries `quicknote` first.

```
DefIconsCLI IMPORT INI FILE=RAM:quicknote.ini BEFORE=ascii DRYRUN
```

Before saving, back up your recognition database to disk. If the active
and saved databases differ, back up both. `SAVE` also keeps any earlier
session-only changes to the recognition database. See
[What to back up](#92-what-to-back-up).

When the preview looks right and your backups are in place, save the
new type and test it with a sample file.

```
DefIconsCLI IMPORT INI FILE=RAM:quicknote.ini BEFORE=ascii SAVE
Echo "test" >RAM:sample.quicknote
DefIconsCLI TEST RAM:sample.quicknote EXPECT quicknote
```

### 5. Update an existing type's rules

To make `quicknote` recognise `.qnote` as well, edit `RAM:quicknote.ini`
and set `Rule1=NAMEPATTERN,"#?.(quicknote|qnote)"`. Keep `Name=` and
`Parent=` as they are. Preview the new rules with `REPLACE`.

```
DefIconsCLI IMPORT INI FILE=RAM:quicknote.ini REPLACE DRYRUN
```

When the preview looks right, save the updated rules and test the
second extension.

```
DefIconsCLI IMPORT INI FILE=RAM:quicknote.ini REPLACE SAVE
Echo "test" >RAM:sample.qnote
DefIconsCLI TEST RAM:sample.qnote EXPECT quicknote
```

Use [the INI command reference](#86-import-export-and-edit-recognition-types)
for more on importing, exporting and editing rules.

## Contents

- [Quick Start](#quick-start)

1. [Introduction](#1-introduction)
2. [System requirements](#2-system-requirements)
3. [Installation](#3-installation)
4. [Understanding DefIcons](#4-understanding-deficons)
5. [Getting started](#5-getting-started)
6. [Temporary and permanent changes](#6-temporary-and-permanent-changes)
7. [Practical examples](#7-practical-examples)
8. [Complete command reference](#8-complete-command-reference)
9. [Safety, backups and recovery](#9-safety-backups-and-recovery)
10. [Troubleshooting](#10-troubleshooting)
11. [Known limitations](#11-known-limitations)
12. [Glossary](#12-glossary)
13. [Credits, licence and support](#13-credits-licence-and-support)

## 1. Introduction

### 1.1 What DefIconsCLI is

DefIconsCLI is a Shell utility that lets you look at and change the
DefIcons configuration on an AmigaOS 3.2 system.

DefIcons is the part of AmigaOS that recognises files that do not have
their own icon. When you open a drawer with "Show All Files" selected,
Workbench asks DefIcons to identify each file without an icon. DefIcons
might decide that a file is a picture, a sound sample or a text file,
and Workbench then displays a suitable default icon. When you
double-click one of these files, its default icon's Default Tool
determines which program opens it.

DefIconsCLI lets you work with that configuration from the Shell. You can:

- see which file types DefIcons knows about and how they are organised;
- find out which type DefIcons assigns to a particular file;
- inspect the default icon, Default Tool and Tool Types used for a type;
- check the whole configuration for errors, missing icons and missing
  programs;
- change the Default Tool or Tool Types of a type;
- install, copy, back up, restore or remove default icons;
- add new file types, change recognition rules, and move, rename or
  delete file types;
- export file types as plain text and import them on another Amiga;
- back up and restore the complete recognition database.

### 1.2 Why you might want it

AmigaOS 3.2 includes the Default Icons Preferences editor
(`SYS:Prefs/DefaultIcons`), which is the usual graphical way to edit the
DefIcons recognition rules. DefIconsCLI is designed to work alongside
this editor, not replace it. It is useful when you want to:

- answer questions such as "why does this file open in the wrong
  program?" or "which icon will this file get?";
- make the same change repeatedly, or from a script;
- preview a change before making it;
- try a change for the current session only, without making it
  permanent;
- keep separate backup copies of the database and of individual default
  icons;
- share a file type definition with another Amiga user as a short text
  file;
- check the configuration for problems that are not obvious from
  Workbench.

### 1.3 How it works, in brief

Most commands that can change your configuration only show a preview
if you do not give a mode keyword. They do not make those changes.
The exception is `RESTORE`, which writes immediately unless you specify
`DRYRUN`. `BACKUP` and `BACKUPICON` also create their output files
immediately. When you want to change the installed configuration, you
can choose one of these modes:

- `APPLY` changes the current session only. The change is lost when the
  Amiga is restarted.
- `SAVE` changes the permanent configuration and the current session.

This is the same idea as the Use and Save buttons in Preferences editors.
Section 6 explains it in detail.

## 2. System requirements

### 2.1 Operating system

DefIconsCLI supports AmigaOS 3.2 with an installed `workbench.library`
of version 47. Later major versions of Workbench pass the
minimum-version check, but have not been independently verified. Support
for those versions is not claimed.

The program checks the installed Workbench version before running an
operational command. On an older system, or if the library is missing,
the command stops with return code 10 before reading a database or
making a configuration change, and reports the versions it found.
AmigaOS 3.1, 3.1.4, 3.5 and 3.9 normally provide older Workbench
versions and are refused as a result. Running `DefIconsCLI` with no
arguments (or only whitespace) or with `HELP` shows the introduction or
command reference without performing this check or opening a database.

You can skip this check for one command with the `UNSAFE` switch.
This is intended only for development and diagnosis. On older systems it has
caused the Amiga to crash or reset. Do not use it on a system you care
about. See section 11.

### 2.2 Processor

The program is compiled for the Motorola 68000 instruction set, so it
does not need a 68020 or better, or a maths coprocessor.

The program automatically requests a 64 KB (65,536-byte) stack when it
starts. If the Shell stack is smaller, the program's startup code
provides the larger stack without changing the Shell's own stack
setting. You do not need to use the `Stack` command before running the
program normally from the Shell.

Automatic stack allocation has been verified on a 68000 with 16 KB and 4
KB Shell stacks. The program's `CHECK ALL QUIET` diagnostic also
completed when launched directly from a 4 KB Shell. Running the program
through `Execute` with a 4 KB Shell stack has not been verified with the
final build (see section 11).

### 2.3 Libraries and system components

- `workbench.library` V47 (minimum version for operational commands;
  later versions pass the check but are unverified). The no-argument
  introduction and `HELP` do not require it.
- `icon.library` for all icon-related reports and commands. `SETICON`
  and `SETTOOL` check for `icon.library` V44 or later.
- The `TEST` command asks the running DefIcons system to identify a file.
  It needs `icon.library` V47 and the identification support provided by
  DefIcons 47.8 or later, as supplied with AmigaOS 3.2.
- DefIcons itself (`C:DefIcons`) must be installed and running for
  `TEST` and for any change to affect Workbench.

No other libraries or third-party software are required.

### 2.4 Preference files and icon formats

DefIconsCLI reads and writes the DefIcons recognition database used by
AmigaOS 3.2, normally stored as `ENV:DefIcons.prefs` and
`ENVARC:deficons.prefs`.

There is no guarantee that database files from other systems will work. Files from
earlier DefIcons releases, other operating systems or replacement
Workbench programs may store different information. DefIconsCLI checks every
database before using it and refuses a file it does not understand,
rather than guessing. See section 10.4.

Default icons are ordinary Workbench icon files. The commands work with
classic (planar) icons, NewIcons and AmigaOS 3.5 style colour icons
(often called GlowIcons). Tests covered representative icons of each
kind, but not every possible icon variant.

### 2.5 Tested and untested configurations

Confirmed by testing:

- AmigaOS 3.2 with Kickstart 47.102, Workbench 47.5 and DefIcons 47.9,
  on an emulated plain 68000 Amiga without a maths coprocessor, with
  2 MB of Chip RAM and 8 MB of Fast RAM. The latest 1.0.0 compatibility
  correction build was checked on WinUAE 68000, including direct 4 KB and
  16 KB Shell stack probes, `CHECK ALL QUIET`, `CLONEICON SAVE` and
  explicit active and RAM-disk `RESTORE`. These were focused checks, not
  a repeat of the full acceptance matrix. The 4 KB Shell `CHECK ALL QUIET`
  completed with return code 10 because the test installation already
  contained configuration errors, not because the command failed to run.
- AmigaOS 3.2 with Kickstart 47.111, Workbench 47.5, `icon.library` 47.5
  and DefIcons 47.9, on a real Amiga 600 with a 68040 accelerator, and on
  an emulated 68030 Amiga using WinUAE. These configurations were tested
  with pre-release builds of version 1.0.
- Correct refusal, without a crash, on an emulated 68000 Amiga running
  Kickstart 3.1 with Workbench 2.04.

Not independently verified:

- Other AmigaOS 3.2.x updates and later Workbench versions. They pass
  the version check, but have not been tested.

Not supported:

- Any system whose `workbench.library` is older than V47.
- AROS, MorphOS, AmigaOS 4 and replacement Workbench programs. Passing
  the minimum library-version check does not establish compatibility.

For details of exactly which builds were tested and what the tests
covered, see the [68000 compatibility corrections
report](V1_68000_COMPATIBILITY_CORRECTIONS_REPORT.md) and [project
status](PROJECT_STATUS.md). The earlier physical A600 acceptance
evidence applies to the builds identified in those reports.

### 2.6 Memory and disk space

The 4 December 2026 compatibility correction build is 214,280 bytes
(about 209 KiB). The recognition database is normally only a few
kilobytes. Allow enough free memory for the program, its 64 KB stack,
and the database and icons being processed. No formal minimum memory
requirement has been established. Version 1.0.0 has been tested on a
68000 system with 2 MB of Chip RAM and 8 MB of Fast RAM; earlier builds
were tested on systems with more memory (up to 256 MB of Fast RAM).

## 3. Installation

### 3.1 Copying the program

DefIconsCLI is a single program file. It has no installer and needs no
additional assigns, libraries or configuration files beyond the standard
system requirements in section 2. You do not need to change your Startup-Sequence.

You can run it from any drawer. You do not have to copy it into `C:`,
but doing so lets you type `DefIconsCLI` from any Shell without giving
its full path. For example, if the program is in `RAM:`:

```
Copy RAM:DefIconsCLI C:
```

If you prefer not to add files to `C:`, put it in any drawer you like,
such as `Work:Tools/`, and run it with its full path:

```
Work:Tools/DefIconsCLI LIST
```

The examples in this manual assume that the program is in `C:` or in
another directory on your Shell command path.

The program does not have a Workbench icon. It is designed to run from the Shell.

### 3.2 Running the program

Open a Shell and type the program name followed by a command. The
command names and keywords are not case-sensitive, so `list`, `List` and
`LIST` all work. This manual writes them in capitals for clarity.

Typing the program name on its own shows a short introduction:

```
DefIconsCLI
```

### 3.3 Built-in help

You can see the complete built-in command summary with:

```
DefIconsCLI HELP
```

In a Shell window, the program shows help one page at a time. Press the
Space bar or Return for the next page, or Q (or Ctrl-C) to stop. If you
redirect the help to a file, DefIconsCLI writes all of it without pauses
or formatting codes. This is useful if you want to print it or read it
in an editor:

```
DefIconsCLI HELP >RAM:DefIconsCLI-help.txt
```

`HELP` does not accept any further words. `DefIconsCLI HELP LIST` is
rejected.

### 3.4 Removing the program

Delete the program file. DefIconsCLI does not install anything else.
Backup files that you created yourself remain wherever you saved them.

## 4. Understanding DefIcons

You do not need to know how the DefIcons database is stored to use
DefIconsCLI. This section introduces the concepts used throughout the
manual.

### 4.1 Icons and .info files

On the Amiga, the icon for a file is stored in a separate file with the
same name followed by `.info`. The icon for `Work:Letter.txt` is
`Work:Letter.txt.info`. As well as the picture, an icon contains other
information, including:

- the icon type, such as Tool icon (a program) or Project icon (a
  document);
- for a Project icon, the Default Tool: the program that opens the file
  when you double-click it;
- Tool Types: short lines of text that pass settings to a program, such
  as `PUBSCREEN=Workbench`.

Many files, particularly those copied from other computers or unpacked
from archives, have no `.info` file. Workbench can only display them
when "Show All Files" is selected. This is where DefIcons comes in.

### 4.2 How DefIcons recognises files

DefIcons holds a list of file types, such as `ilbm`, `mod` or `ascii`.
Each type has recognition rules. A rule might check:

- the file name, for example "ends with `.mod`";
- bytes at a particular position, for example "starts with `FORM` and
  has `ILBM` at position 8";
- whether the file contains readable text;
- the file's protection bits.

When Workbench needs an icon for a file, DefIcons works through its
recognition tree. It checks the rules in order, considering child types
under matching parents (sections 4.3 and 4.4).

### 4.3 Parent and child types

The types are arranged in a family tree. For example, on a standard
AmigaOS 3.2 installation `wav`, `mp3` and `8svx` are children of
`sound`, and `sound` is a child of `project`:

```
project
  sound
    8svx
    mp3
    wav
  ascii
    c
    rexx
```

This matters for two reasons.

First, DefIcons only considers a child type if its parent's rules have
already matched. DefIcons only tries the children of `ascii` for files
it has already identified as readable text. A rule placed under `ascii`
will therefore never recognise a binary file, however well its own rule
matches.

Second, a child type can share its parent's default icon. If there is no
icon for `wav`, the `wav` file uses the icon for `sound`. This is
described in section 4.5.

The top-level type, usually `project`, is called a root.

### 4.4 Rule order

For each parent, DefIcons tries the child types from top to bottom. The
first match wins. If two types could match the same file, DefIcons uses
the one higher in the list. This is why DefIconsCLI lets you choose the
position of a type when you add or move it.

### 4.5 Default icons and def_ files

The default icon DefIcons supplies for a type is an ordinary icon file named `def_`
followed by the type name and `.info`. The default icon for the type
`mod` is `def_mod.info`. These files are kept in the `Sys` directory of
the environment, for example `ENVARC:Sys/def_mod.info`.

If a type has its own `def_` icon, this manual calls it a dedicated
icon. If it has none, DefIconsCLI looks for its parent's icon, then the
grandparent's, and so on. When a type uses an ancestor's icon, it
inherits that icon. If no ancestor has an icon either, DefIconsCLI falls
back to `def_project.info` and then `def_tool.info`.

Because of inheritance, changing the icon for `sound` affects every
sound type that has no dedicated icon of its own. If you only want to
change `wav`, you first give `wav` a dedicated icon. Several DefIconsCLI
commands do this automatically, as explained in section 8.

### 4.6 Recognition rules versus default icons

It helps to keep two things separate:

- The recognition database decides which type a file belongs to. It
  contains the type names, the family tree and the rules. It does not
  contain any pictures or Default Tools.
- The default icons decide what a file of that type looks like and which
  program opens it.

Renaming or deleting a type in the database does not rename or delete
its `def_` icon, and changing an icon does not change any rules.

### 4.7 The DefIcons preference database

The recognition rules are stored in one file, the DefIcons preference
database. On AmigaOS 3.2, you will normally find two copies:

- `ENV:DefIcons.prefs`, the copy used by the current session;
- `ENVARC:deficons.prefs`, the permanent copy, kept on your system disk
  in `SYS:Prefs/Env-Archive/`.

AmigaDOS file names are not case-sensitive, so `DefIcons.prefs` and
`deficons.prefs` refer to the same name. Section 6 explains how these
copies work together.

DefIconsCLI can also work on a copy of the database stored anywhere you
like, such as in `RAM:`. This is a safe way to experiment.

## 5. Getting started

The commands in this section only read information. They do not change
your configuration.

The sample reports below illustrate output from tested AmigaOS 3.2
configurations. The output you see will depend on your installation.

### 5.1 List the recognised file types

```
DefIconsCLI LIST
```

This shows the family tree of all recognised types and the total number
of types. Child types are indented under their parents:

```
DefIconsCLI 1.1.0 - Type Hierarchy
Database: ENV:DefIcons.prefs

project
  sound
    8svx
    mp3
...
  key
  kickstart

Total types: 124
```

The `Database:` line tells you which database file DefIconsCLI read.

For a plain list with one name per line, suitable for saving to a file,
use `FLAT`:

```
DefIconsCLI LIST FLAT >RAM:types.txt
```

### 5.2 Look at one type

```
DefIconsCLI INFO TYPE=mod
```

`INFO` shows the type's place in the tree and its default icon in both
the current session and the permanent configuration. For example:

```
DefIconsCLI 1.1.0 - Type Information

Database:       ENV:DefIcons.prefs
Type:           mod
Parent:         music
Generation:     3
Has children:   No

Resolution basis: filesystem-derived; not the live Workbench cache

ACTIVE (ENV:Sys) - Own
  Source type:  mod
  Logical path: ENV:Sys/def_mod.info
  Physical path: RAM Disk:ENV/sys/def_mod.info
  Icon type: 4
  Default Tool: SYS:Programs/EaglePlayer/Eagleplayer
...
Active/persistent association: Same
```

`Own` means that `mod` has a dedicated icon. For a type that shares its
parent's icon, the report shows `Inherited`, with the parent named as
the source type. `Icon type: 4` is the internal number for a Project
icon.

The `Resolution basis` line reminds you that DefIconsCLI checks the
files on disk. Workbench may still be displaying an older icon that it
loaded earlier.

### 5.3 See the recognition rules for a type

```
DefIconsCLI EXPORT INI TYPE=mod
```

This prints the type in DefIcons INI format, a simple text format
described in section 8.6:

```
[DefIcons]
Version=1
Scope=Type

[Type]
Name=mod
Parent=music

[Rules]
Rule1=NAMEPATTERN,"(mod.#?|#?.mod|#?.mod.#?)"
Rule2=END
```

There is only one recognition rule here. It matches any file whose name starts with
`mod.`, ends with `.mod` or contains `.mod.`. The patterns use normal
AmigaDOS wildcards.

### 5.4 Find out which type a file is

```
DefIconsCLI TEST Work:Documents/Notes.txt
```

`TEST` asks the running DefIcons system how it classifies the file, and
reports the type, its parent and the icon and Default Tool that would be
used. If you expect a particular type, add `EXPECT`:

```
DefIconsCLI TEST Work:Documents/Notes.txt EXPECT ascii
```

The report ends with `Result: PASS` or `Result: FAIL`. If the type does
not match, the command returns code 5. This is useful in scripts.

### 5.5 See which types have their own icons

```
DefIconsCLI LIST ICONS
DefIconsCLI LIST INHERITED
```

`LIST ICONS` shows the default icon and Default Tool that each type uses
in the permanent configuration. `LIST INHERITED` lists only the types
that borrow an icon from an ancestor.

### 5.6 Check the whole configuration

```
DefIconsCLI CHECK ALL QUIET
```

This checks both copies of the database, compares them, and checks every
default icon and Default Tool they use. At the end, you get a summary
like this:

```
Health check complete
  Errors:                2
  Warnings:              5
  Unverified findings:   1
  Informational findings:18

No configuration files modified.
```

Findings are labelled `ERROR`, `WARNING`, `UNVERIFIED` or `INFO`. A
warning such as `Default Tool: <unset>` is common on a standard
installation and usually harmless. Section 10 explains the common
findings.

### 5.7 Make a backup before changing anything

Make backups before running any command that changes the configuration.
This takes a few seconds:

```
MakeDir Work:DefIconsBackup
DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-original.prefs
DefIconsCLI BACKUPICON TYPE=mod FILE=Work:DefIconsBackup/def_mod.info
```

The first DefIconsCLI command backs up the selected recognition database
(normally the active database in `ENV:`). The second copies the default
icon used by one type. Section 9 describes backups and recovery in full,
including how to keep separate backups when `ENV:` and `ENVARC:` differ.

## 6. Temporary and permanent changes

### 6.1 ENV: and ENVARC:

AmigaOS keeps settings in two places:

- `ENVARC:` (environment archive) is a directory on your system disk,
  normally `SYS:Prefs/Env-Archive/`. It holds the permanent settings and
  survives a restart.
- `ENV:` is the working copy used by the running system. It is normally
  `RAM:ENV`, in the RAM Disk, so its contents are lost when the Amiga is
  switched off or restarted. During startup, its contents come from `ENVARC:` again.

This is why a Preferences editor has both Use and Save buttons. Use
changes `ENV:` only, so the setting lasts until the next restart. Save
changes both `ENVARC:` and `ENV:`, so the setting is kept.

For DefIcons the relevant files are:

- the active database, `ENV:DefIcons.prefs`;
- the saved database, `ENVARC:deficons.prefs`;
- the active default icons, `ENV:Sys/def_<type>.info`;
- the saved default icons, `ENVARC:Sys/def_<type>.info`.

DefIconsCLI calls the `ENV:` copies active and the `ENVARC:` copies
persistent.

### 6.2 AmigaOS 3.2 on-demand environment

In older AmigaOS versions, the entire contents of `ENVARC:` were copied
into `RAM:ENV` during startup. A standard AmigaOS 3.2 Startup-Sequence
instead links `RAM:ENV` to `ENVARC:`, so files are only loaded from the
archive when needed.

Because of this, `ENV:Sys` might show only a few icons, even though many
more are saved in `ENVARC:Sys`. The rest are loaded as needed.
DefIconsCLI works with this setup. Just reading a setting can make
AmigaOS load it into the RAM Disk. This is normal and does not change
your configuration. This can happen with read-only commands such as
`INFO`, `CHECK` and `TEST`, as well as with `DRYRUN` previews. So you
might see more files in `ENV:` afterwards, even though DefIconsCLI has
not changed your configuration. Read-only operations do not edit your
persistent settings or your existing active settings.

When you save a new default icon in `ENVARC:`, the matching active icon
may become available through `ENV:` without a separate write.
DefIconsCLI checks that the active icon is correct before deciding if it
needs to write it again. It does not need all saved icons to be copied
into `ENV:` ahead of time. This was verified during the final 68000
compatibility correction tests (see section 2.5).

DefIconsCLI does not change your Startup-Sequence or assigns, and you do
not need to change them.

### 6.3 The modes: DRYRUN, APPLY, SAVE and OUTPUT

Commands that can make changes accept the following mode keywords. You
can only use one at a time.

- `DRYRUN`: Preview only. The command checks everything it would do and
  reports the result without writing a new database or icon or changing
  the installed configuration. AmigaOS may still fetch existing saved
  settings into `ENV:` as described in section 6.2. For most editing
  commands this is what happens if you give no mode at all.
- `APPLY`: Change the active copy in `ENV:` only. The change takes effect
  for the current session and is lost after a restart. This is the
  equivalent of Use.
- `SAVE`: Change the persistent copy in `ENVARC:` first, then the active
  copy in `ENV:`. The change survives a restart. This is the equivalent of
  Save.
- `OUTPUT=<file>`: Database editing commands only. Write the result to a
  new, separate database file and leave the installed database alone. Useful
  for experiments.

The details vary between groups of commands. Section 8 explains the
rules for each command, and sections 6.4 to 6.7 cover the most important
differences.

### 6.4 Which commands write immediately

Most commands only preview unless you give `APPLY` or `SAVE`. There are
a few exceptions:

- `BACKUP` and `BACKUPICON` create their backup file at once. They do
  not change your configuration.
- `RESTORE` with no mode keyword writes immediately. Without `DATABASE`
  it replaces both the persistent and active database; with `DATABASE`
  it writes only the specified destination. This is how the command
  originally worked, and that behaviour is kept for compatibility. Use
  `RESTORE ... DRYRUN` first if you want a preview.

### 6.5 What survives a restart

- A change made with `APPLY` lasts until the Amiga is restarted.
- A change made with `SAVE` to the installed configuration is kept after
  a restart. `RESTORE` without a mode or `DATABASE` also restores both
  installed copies.
- A file written with `OUTPUT` is kept where you saved it, provided the
  destination is not temporary storage such as the RAM Disk. It does
  not affect DefIcons unless you later restore it.
- `DRYRUN` changes nothing.

This was confirmed by tests on AmigaOS 3.2 in which `APPLY` changes
disappeared after a restart and `SAVE` changes remained.

### 6.6 Saving after temporary changes

Database commands and icon commands behave differently when you use
`SAVE` after earlier `APPLY` changes.

For database commands (`IMPORT INI`, `DELETE`, `MOVE` and `RENAME`),
`SAVE` starts from the current active database. This means any earlier
`APPLY` changes to the rules become permanent at the same time. The
program warns you before saving if the active and persistent databases
differ. If you do not want to keep the earlier temporary changes,
restart the Amiga first, or restore a backup.

For icon commands (`SETICON`, `SETTOOL`, `SETTOOLTYPE`,
`DELETETOOLTYPE`, `CLONEICON` and `RESTOREICON`), `SAVE` builds the
permanent icon from the permanent configuration. An unrelated temporary
icon change made earlier with `APPLY` is not copied into `ENVARC:`.

### 6.7 When APPLY is refused

`APPLY` promises a change that will disappear at the next restart. With
some system layouts, DefIconsCLI cannot guarantee that, so it refuses
`APPLY`:

- If `ENV:DefIcons.prefs` and `ENVARC:deficons.prefs` turn out to be the
  same file, database `APPLY` is refused. Use `DRYRUN` to inspect the
  proposed change, or edit an offline copy. Only use `SAVE` if you want
  to make the change permanent. Do not change your system assigns just
  to bypass this safety check.
- `DELETEICON ... APPLY` is refused if a dedicated icon for the type
  still exists in `ENVARC:Sys`. With an on-demand environment, AmigaOS
  could load the deleted active icon from the archive again. Use `SAVE`
  to remove it from both places.

### 6.8 Does Workbench notice the change?

Changing a file on disk does not necessarily change what the running
system is doing. DefIconsCLI does not use any official command to make
DefIcons reload its rules. After a change it reports:

```
Recognition engine activation: Not established
DefIcons may require restarting, or the Amiga may require rebooting.
```

This message is a precaution and does not mean the change failed. Here
is what tests on AmigaOS 3.2 with DefIcons 47.9 showed:

- Recognition changes made with `APPLY` or `SAVE` were used by the
  running DefIcons system immediately, without a restart.
- After an icon change, a drawer window that was already open showed
  the new icon once Update was chosen from the Workbench Window menu.
- `SAVE` changes were still present after a restart, and `APPLY` changes
  were gone.

Your installation may behave differently. If you cannot see a change:

1. Use `TEST` to see how the running system now classifies the file.
2. In Workbench, choose Update from the Window menu for the drawer, or
   close and reopen it.
3. If that does not help, restart the Amiga. After a restart, DefIcons
   and Workbench start again from the saved configuration.

Remember that changes made only to `ENV:` are lost after a restart.

## 7. Practical examples

The examples start with simple read-only tasks and work up to changes
to the recognition rules.

The type names in these examples come from AmigaOS 3.2 installations.
Follow each example as a separate task unless it forms part of a stated
sequence. For `CLONEICON`, choose a type with no dedicated icon in
either scope. File names such as `Work:Music/Tune.mod` and
`Work:Icons/MyWave.info` are examples. Use files that exist on your
system instead. Examples that delete or restructure types use a
disposable type called `dictest`, which you create in example 7.12.

Use `DRYRUN` before changing preferences, wherever the command supports
it. Read the preview before repeating the command with `APPLY` or
`SAVE`. These examples assume you have already created the backup
drawers and that the type and paths you choose suit your installation.

### 7.1 List the recognised file types

Goal: see all types, or save their names to a file.

```
DefIconsCLI LIST
DefIconsCLI LIST FLAT >RAM:types.txt
```

Result: you see the family tree on screen and get a plain list in `RAM:types.txt`.
Nothing is changed.

### 7.2 Examine the recognition rules of a type

Goal: understand why files are recognised as `mod`.

```
DefIconsCLI EXPORT INI TYPE=mod
```

Result: DefIconsCLI prints the rules, as shown in section 5.3. To keep them,
redirect the output to a file:

```
DefIconsCLI EXPORT INI TYPE=mod >RAM:mod.ini
```

### 7.3 Identify the type of a file

Goal: find out why `Tune.mod` opens in an unexpected program.

```
DefIconsCLI TEST Work:Music/Tune.mod
```

Result: the report shows the identified type and the Default Tool that
the file's default icon will use. If the type is right but the program
is wrong, change the Default Tool (example 7.6). If the type is wrong,
check the recognition rules (examples 7.12 to 7.14).

### 7.4 Check the configuration for problems

Goal: find missing icons, missing programs and damaged icons.

```
DefIconsCLI CHECK ALL QUIET
```

For more detail about one type:

```
DefIconsCLI CHECK TYPE=mod
```

Nothing is changed. Section 10 explains common findings.

### 7.5 Back up before making changes

Goal: keep backup copies you can restore later.

```
MakeDir Work:DefIconsBackup
DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-original.prefs
DefIconsCLI BACKUPICON TYPE=wav FILE=Work:DefIconsBackup/wav-icon.info
```

Result: a copy of the database, and a copy of the icon currently used by
`wav`. If `wav` inherits its icon from `sound`, the report says so, and
the backup contains the `sound` icon.

You must choose a new backup file name each time so that the file does
not already exist.

### 7.6 Change the Default Tool for a type

Goal: open `wav` files with a different player. In this example the
player is `Work:Audio/Player`.

If `wav` already has a dedicated icon in either scope, back it up first
and add `REPLACE` to both the preview and `APPLY` commands below. If the
active and persistent icons differ, back up both (see section 9.2).

Preview first:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player DRYRUN
```

If `wav` currently inherits its icon from `sound`, the preview shows
that DefIconsCLI will create a dedicated `def_wav.info`. This leaves the
`sound` icon and other sound types unchanged.

Try the change just for the current session:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player APPLY
```

Double-click a `wav` file in Workbench to try it. If you are happy with
the result, preview the permanent change and then save it:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player DRYRUN REPLACE
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player SAVE REPLACE
```

The temporary `APPLY` creates a dedicated active icon if there was none.
Use `REPLACE` when saving it. This tells DefIconsCLI that you want to
change an existing icon, even when previewing the change.

If the program cannot be found, DefIconsCLI warns you but still makes
the change. To check the result, run `DefIconsCLI INFO TYPE=wav`. To
reverse it, restore the original icon if it was dedicated (example
7.18), or remove the new dedicated icon if it originally inherited its
icon (example 7.9).

### 7.7 Add, change and remove Tool Types

Goal: add `PUBSCREEN=Workbench` to the `mod` default icon.

Make a backup of the icon before starting (example 7.5, substituting
`mod` for `wav`).

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench DRYRUN REPLACE
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench SAVE REPLACE
```

`REPLACE` is needed because `mod` already has a dedicated icon. You also
need it for the `DRYRUN` preview. DefIconsCLI refuses the preview
without it. Running the command again with a different value replaces
the existing entry instead of adding a second one.

To add a Tool Type with no value, sometimes called a flag:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET FLAG SAVE REPLACE
```

To switch a Tool Type off without deleting it, use the following
command. DefIconsCLI stores it in brackets as `(QUIET)`, which programs
ignore:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET DISABLE SAVE REPLACE
```

Switch it back on:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET ENABLE SAVE REPLACE
```

Remove it completely:

```
DefIconsCLI DELETETOOLTYPE TYPE=mod KEY=QUIET SAVE REPLACE
```

Values containing spaces or `=` must be quoted:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=OPTIONS VALUE="MODE = FAST" DRYRUN REPLACE
```

Verify with `DefIconsCLI INFO TYPE=mod`, which lists the application
Tool Types.

### 7.8 Change the default icon picture

Goal: give `wav` files a different icon, using an icon you have prepared
as `Work:Icons/MyWave.info`.

If `wav` already has a dedicated icon in either scope, back it up first
(example 7.5). If both scopes differ, back up both (section 9.2). Add
`REPLACE` to both commands before running them.

```
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info DRYRUN
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info SAVE
```

DefIconsCLI takes the picture from your icon and keeps the Default Tool
and Tool Types that `wav` files already use. If you want the Default
Tool and Tool Types from your icon as well, add `USESOURCE`.

If you already have a drawer open, you may need to choose Update from
the Window menu before you see the new icon.

### 7.9 Remove a default icon

Goal: remove the dedicated `wav` icon so that `wav` files use the
`sound` icon again.

```
DefIconsCLI DELETEICON TYPE=wav DRYRUN
DefIconsCLI DELETEICON TYPE=wav SAVE
```

The preview names the icon that `wav` files will inherit afterwards.
Only the `def_wav.info` files are removed; the recognition rules are
unchanged.

There is no undo. If you think you might want the icon back, back it up with
`BACKUPICON` first.

### 7.10 Give a type its own copy of an inherited icon

Goal: prepare `wav` for later changes by giving it an exact copy of the
icon it currently inherits.

```
DefIconsCLI CLONEICON TYPE=wav DRYRUN
DefIconsCLI CLONEICON TYPE=wav SAVE
```

The icon should look the same, but `wav` now has its own `def_wav.info`.
With `SAVE`, DefIconsCLI verifies the result in both scopes and never
overwrites a pre-existing dedicated icon. If `wav` already has its own
icon in either scope, choose a different type that inherits its icon.

### 7.11 Make a temporary change, then decide

Goal: try a new Default Tool for this session only.

If `wav` already has a dedicated icon in either scope, back it up first
and add `REPLACE` to both commands below.

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player DRYRUN
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player APPLY
```

To keep the change, preview the command with `DRYRUN REPLACE` and then
repeat it with `SAVE REPLACE`. To discard it, restart the Amiga.

### 7.12 Add a new recognised file type

Goal: teach DefIcons to recognise files ending in `.dictest`. This also
creates the disposable type used in later examples. First, use `LIST` or
`INFO` to check that the name `dictest` is not already used. Make a
database backup before importing.

Create a text file called `RAM:dictest.ini` with a text editor, such as
`Ed RAM:dictest.ini`, containing:

```
[DefIcons]
Version=1
Scope=Type

[Type]
Name=dictest
Parent=project

[Rules]
Rule1=NAMEPATTERN,"#?.dictest"
Rule2=END
```

The parent is `project` because the rule depends only on the file name.
If you placed it under `ascii`, for example, it would only recognise text files.

Preview, then save the new type before `ascii`, so the generic text
rule does not claim the example file first. This assumes `ascii` is a
child of `project` on your installation; use `LIST` to confirm the
hierarchy before proceeding:

```
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini BEFORE=ascii DRYRUN
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini BEFORE=ascii SAVE
```

If you do not specify a position, the new type becomes its parent's last
child. To place it elsewhere, add `FIRST`, `LAST`, `BEFORE=<type>` or
`AFTER=<type>` to the command. For example, this alternative places
`dictest` just before `key`, assuming `key` is also a child of
`project`. This shows an alternative position, not an extra step in the
`dictest` recognition test.

```
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini BEFORE=key SAVE
```

You can only import a new type once. DefIconsCLI refuses a second import
because the name already exists. Use `REPLACE` to change its rules
(example 7.13) or `MOVE` to change its position.

Check that it works with a sample file:

```
Echo "test" >RAM:sample.dictest
DefIconsCLI TEST RAM:sample.dictest EXPECT dictest
```

If the file is still recognised as another type, inspect the order and
parent rules as described in section 10.3.

The new type has no icon of its own, so its files use the `project`
icon until you add one with `CLONEICON` or `SETICON`. To remove the
type again, see example 7.15.

### 7.13 Edit the recognition rules of a type

Goal: change `dictest` to recognise `.dictest` and `.dict` files.

Export the current definition, edit it, and import it with `REPLACE`:

```
DefIconsCLI EXPORT INI TYPE=dictest >RAM:dictest.ini
Ed RAM:dictest.ini
```

In the editor, change the rule line to:

```
Rule1=NAMEPATTERN,"#?.(dictest|dict)"
```

Then preview and save:

```
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini REPLACE DRYRUN
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini REPLACE SAVE
```

`REPLACE` changes only the rules. The type keeps its name, position,
parent and children. The `Parent=` line in the file must match the
existing parent; use `MOVE` to change the parent.

To reverse the change, import the previous version of the file with
`REPLACE`, or restore a database backup.

### 7.14 Move and rename a type

Goal: move `dictest` to the top of the `project` list, then rename it.

```
DefIconsCLI MOVE TYPE=dictest FIRST DRYRUN
DefIconsCLI MOVE TYPE=dictest FIRST SAVE
DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest DRYRUN
DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest SAVE
```

To move a type under a different parent:

```
DefIconsCLI MOVE TYPE=dicttest PARENT=archive DRYRUN
```

When you move a type, all its children move with it. Moving a type can change
which files it recognises (section 4.3) and which icon it inherits.
Renaming does not rename its `def_` icon: a type renamed from `dictest`
to `dicttest` no longer uses `def_dictest.info`.

### 7.15 Remove a file type

Goal: remove the disposable type.

```
DefIconsCLI DELETE TYPE=dicttest DRYRUN
DefIconsCLI DELETE TYPE=dicttest SAVE
```

If the type has children, you must delete them along with the type by
adding `RECURSIVE`. The preview lists every type that would be removed:

```
DefIconsCLI DELETE TYPE=basic RECURSIVE DRYRUN
```

Deleting a type does not delete its `def_` icon. If you no longer need
the icon, remove it separately with `DELETEICON` before deleting the
type.

Avoid deleting types that came with AmigaOS unless you have a backup.

### 7.16 Export and import the whole database

Goal: keep a readable text copy of all the rules, or copy them to
another Amiga running AmigaOS 3.2.

```
DefIconsCLI EXPORT INI >Work:DefIconsBackup/all-types.ini
```

On the other Amiga, preview and then replace its whole database:

```
DefIconsCLI IMPORT INI FILE=Work:DefIconsBackup/all-types.ini REPLACE DRYRUN
DefIconsCLI IMPORT INI FILE=Work:DefIconsBackup/all-types.ini REPLACE SAVE
```

`REPLACE` is required because a complete database file replaces every
type. It cannot be combined with `FIRST`, `LAST`, `BEFORE` or `AFTER`.

The INI file does not contain default icons. Copy these separately,
for example with `BACKUPICON` and `RESTOREICON`.

### 7.17 Experiment safely on a copy

Goal: try several changes without touching the installed database.

Use the single-type INI file from example 7.12, and an installed
database that does not already contain `dictest`. If you need to, finish
example 7.15 or use a copy of the original backup as `RAM:copy.prefs`
instead of running the first `BACKUP` command below.

```
DefIconsCLI BACKUP FILE=RAM:copy.prefs
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini DATABASE=RAM:copy.prefs OUTPUT=RAM:step1.prefs
DefIconsCLI MOVE TYPE=dictest FIRST DATABASE=RAM:step1.prefs OUTPUT=RAM:step2.prefs
DefIconsCLI LIST DATABASE=RAM:step2.prefs
DefIconsCLI CHECK DATABASE=RAM:step2.prefs
```

`DATABASE=` selects the file to read and `OUTPUT=` the new file to
create. Each output must be a new file name.

Once you are happy with the result, you can install it with `RESTORE`, after
making a backup of your current database:

```
DefIconsCLI RESTORE FILE=RAM:step2.prefs DRYRUN
DefIconsCLI RESTORE FILE=RAM:step2.prefs SAVE
```

### 7.18 Restore earlier backups

Goal: restore the backups from example 7.5 to both installed scopes.
Use this approach when both scopes should use the same backup.
If you kept separate active and persistent database backups, restore the
saved database first using `SAVE`, then restore the active backup using
`APPLY`. For a type that originally had separate dedicated icons in both
scopes, use the same order with `RESTOREICON`, adding `REPLACE` where
required. Preview each operation. This preserves the distinction between
temporary and permanent settings.

Restore the recognition database:

```
DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs DRYRUN
DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs SAVE
```

Restore a default icon:

```
DefIconsCLI RESTOREICON TYPE=wav FILE=Work:DefIconsBackup/wav-icon.info DRYRUN
DefIconsCLI RESTOREICON TYPE=wav FILE=Work:DefIconsBackup/wav-icon.info SAVE REPLACE
```

`RESTOREICON` always creates or replaces a dedicated icon for the type.
If the type previously inherited its icon in both scopes, use
`DELETEICON TYPE=wav SAVE` instead to return it to inheritance. If it
originally had a dedicated icon only in the active environment, remove
the new dedicated icons with `DELETEICON ... SAVE`, then restore the
original active icon with `RESTOREICON ... APPLY`. Preview these
operations first. An active icon cannot be removed by `APPLY` while a
persistent dedicated icon exists, because AmigaOS can fetch it again
(see section 6.7).

## 8. Complete command reference

### 8.1 Reading command templates

Each command uses the same syntax notation as the built-in help:

- `DefIconsCLI` is followed by the command name, such as `LIST`.
- Type words in capitals as shown. Case does not matter.
- `<name>` stands for a value you supply, such as a type or a path.
- Square brackets `[ ]` mark something optional. Do not type the
  brackets.
- A vertical bar `|` separates alternatives; choose one.
- Braces `{ }` enclose alternatives. You must choose exactly one.

You can give keyword arguments, written `KEYWORD=<value>`, in any order
after the command name. As with other AmigaDOS commands, you can use a
space instead of `=`, so `TYPE=mod` and `TYPE mod` are equivalent.

A switch, such as `SAVE` or `REPLACE`, is a single word that turns an
option on.

Quote any value that contains spaces:

```
DefIconsCLI BACKUP FILE="Work:Backup Files/DefIcons.prefs"
```

Give each keyword no more than once. DefIconsCLI rejects keywords that a
command does not use rather than ignoring them.

`VERBOSE` may be typed with or without quotes; `LIST VERBOSE` and
`LIST "VERBOSE"` give the same result, as do `CHECK VERBOSE` and
`CHECK "VERBOSE"`. `VERBOSE` and `QUIET` are rejected by commands that
do not use them.

### 8.2 Options common to many commands

- `TYPE=<name>`: The name of a recognition type, as shown by `LIST`. Not
  case-sensitive. At most 255 characters.
- `DATABASE=<path>`: Use this database file instead of the installed one.
  Accepted by `LIST`, `INFO`, `CHECK`, `EXPORT INI`, `BACKUP`, and by
  `IMPORT INI`, `DELETE`, `MOVE` and `RENAME` with `DRYRUN` or `OUTPUT`. For
  `RESTORE` it names the file to be replaced. When `DATABASE` is not given,
  the program reads `ENV:DefIcons.prefs`, then `ENVARC:deficons.prefs`, then
  `SYS:Prefs/Env-Archive/deficons.prefs`, using the first one found.
- `UNSAFE`: Skip the Workbench version check for this command only. Accepted
  by every command except `HELP` and `TEST`. It does not relax any other
  check. On unsupported systems it can crash or reset the Amiga.

File and path values can be up to 511 characters long.

Return codes are listed in section 8.10.

### 8.3 Help

#### HELP

Purpose: display the built-in command summary.

Syntax:

```
DefIconsCLI HELP
```

- Required arguments: none.
- Optional arguments: none. Any further word is rejected.
- Default behaviour: in a Shell window the text is shown one page at a
  time (Space or Return for the next page, Q or Ctrl-C to stop). When
  redirected to a file, it is written in full without pauses or
  formatting codes.
- Changes data: no. Neither `HELP` nor the no-argument introduction
  reads the database or performs the Workbench version check.

Example:

```
DefIconsCLI HELP >RAM:help.txt
```

Running `DefIconsCLI` with no command shows a short introduction
instead.

### 8.4 Inspect and diagnose

#### LIST

Purpose: show the recognised types.

Syntax:

```
DefIconsCLI LIST [FLAT|VERBOSE|ICONS|INHERITED] [DATABASE=<path>]
```

- Required arguments: none.
- Optional arguments: one display mode, and `DATABASE`.
- Default behaviour: show the family tree, indented, with a total.
- Display modes:
  - `FLAT` prints only the type names, one per line, with no heading.
    Useful if you want to redirect the list to a file.
  - `VERBOSE` adds each type's parent, generation (depth in the tree)
    and whether it has children.
  - `ICONS` shows, for every type, the default icon and Default Tool
    from the permanent configuration (`ENVARC:Sys`), and whether the
    icon is the type's own or inherited.
  - `INHERITED` lists only types without their own permanent icon.
- Changes data: no.

Examples:

```
DefIconsCLI LIST
DefIconsCLI LIST FLAT >RAM:types.txt
DefIconsCLI LIST VERBOSE
DefIconsCLI LIST ICONS DATABASE=RAM:copy.prefs
```

Notes: `ICONS` and `INHERITED` look at the permanent icons only. Use
`INFO` to see the active icon for a type.

Related: `INFO`, `CHECK`.

#### INFO

Purpose: show the details of one type.

Syntax:

```
DefIconsCLI INFO TYPE=<name> [DATABASE=<path>]
```

- Required arguments: `TYPE`.
- Optional arguments: `DATABASE`.
- Default behaviour: report the type's parent, generation and children,
  then its default icon separately for the active (`ENV:Sys`) and
  persistent (`ENVARC:Sys`) configuration. For each configuration, the
  report shows whether the icon is the type's own, inherited, a generic
  fallback or missing; the source type and file; the icon type; the
  Default Tool; and the application Tool Types. The report does not
  include image data.
- Changes data: no.

Example:

```
DefIconsCLI INFO TYPE=wav
```

Related: `LIST`, `TEST`, `CHECK`.

#### TEST

Purpose: ask the running DefIcons system which type a file is.

Syntax:

```
DefIconsCLI TEST <filename> [EXPECT <type>]
```

- Required arguments: the file name.
- Optional arguments: `EXPECT`, followed by a type name. `EXPECT=<type>`
  also works.
- Default behaviour: identify the file through the running DefIcons
  system and report the type, its parent, whether the file already has
  its own `.info` file, and the icon and Default Tool that Workbench
  would use. With `EXPECT`, the report ends with `Result: PASS` or
  `Result: FAIL`.
- Changes data: no.
- Requirements: DefIcons must be running. `TEST` always uses the active
  configuration, so `DATABASE` and `UNSAFE` are refused.
- Return codes: 0 if identified (and, with `EXPECT`, matching); 5 for a
  mismatch, or if no icon could be obtained; 10 for errors; 20 if the
  running system does not provide the identification service.

Examples:

```
DefIconsCLI TEST Work:Music/Tune.mod
DefIconsCLI TEST "Work:My Files/Notes.txt" EXPECT ascii
```

Notes: the best way to check whether a change has taken effect is to use
`TEST`, which reports what DefIcons currently does. It does not apply
the rules itself.

Related: `INFO`, `IMPORT INI`.

#### CHECK

Purpose: check one database, and the icons and programs it refers to.

Syntax:

```
DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]
```

- Required arguments: none.
- Optional arguments: `VERBOSE`, `TYPE` to check one type only, and
  `DATABASE`.
- Default behaviour: check the structure and family tree of the database
  and, for every type, its effective default icon, the Tool Types in
  that icon and its Default Tool. The report lists only problems,
  followed by a summary.
- `VERBOSE` also lists successful checks.
- Changes data: no.
- Return codes: 0 if nothing was found; 5 for warnings or unverified
  items; 10 if errors were found.

Examples:

```
DefIconsCLI CHECK
DefIconsCLI CHECK VERBOSE TYPE=mod
DefIconsCLI CHECK DATABASE=RAM:copy.prefs
```

Notes:

- The icon and Default Tool checks always use the installed icons, even
  when `DATABASE` names a different database.
- CHECK also warns about rules too long for the Default Icons
  Preferences editor to display safely.
- If a Default Tool is given as a bare name, such as `MultiView`,
  DefIconsCLI cannot locate it without the Shell's command path. It
  reports the tool as unverified rather than missing.

Related: `CHECK ALL`, `INFO`.

#### CHECK ALL

Purpose: check the complete installed configuration.

Syntax:

```
DefIconsCLI CHECK ALL [VERBOSE|QUIET]
```

- Required arguments: none.
- Optional arguments: `VERBOSE` for more detail, or `QUIET` for problems
  and the summary only.
- Default behaviour:
  - read the active and persistent databases separately, check each, and
    report whether they are identical, equivalent, different or not
    comparable;
  - check the default icons and Default Tools they use, including icons
    present only in the current session;
  - report leftover files from interrupted DefIconsCLI operations
    (section 9.6).
- Changes data: no. It never repairs or deletes anything.
- `TYPE` and `DATABASE` are not accepted.
- Return codes: as for `CHECK`. A completed report can return 5 or 10
  because warnings or errors were found. If DefIconsCLI rejects the
  command or cannot finish checking, read the error message to find out
  why.

Example:

```
DefIconsCLI CHECK ALL QUIET
```

Notes: `CHECK ALL` does not look for unused `def_` icons that belong to
no type, does not check icon pictures, and does not start any programs.

Related: `CHECK`, `BACKUP`.

### 8.5 Back up and restore the database

#### BACKUP

Purpose: back up a recognition database.

Syntax:

```
DefIconsCLI BACKUP FILE=<backup-file> [DATABASE=<path>]
```

- Required arguments: `FILE`, the new backup file.
- Optional arguments: `DATABASE`, the database to copy. Without it, the
  first database found in the usual order (normally
  `ENV:DefIcons.prefs`) is copied.
- Default behaviour: check the database, make an exact copy if it is
  valid, then compare the copy with the original.
- Changes data: creates the backup file only.
- Limits: databases up to 64 KB.
- Restrictions: the backup file must not already exist, and its drawer
  must already exist. Backups inside `ENV:`, `ENVARC:` or onto the
  system's own `deficons.prefs` are refused, so that a backup cannot
  overwrite the configuration it protects.

Examples:

```
DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-2026-12-04.prefs
DefIconsCLI BACKUP FILE=RAM:saved.prefs DATABASE=ENVARC:deficons.prefs
```

Related: `RESTORE`, `EXPORT INI`, `BACKUPICON`.

#### RESTORE

Purpose: restore a database backup.

Syntax:

```
DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>] [DRYRUN|APPLY|SAVE]
```

- Required arguments: `FILE`, the backup to restore.
- Optional arguments: `DATABASE`, and one mode.
- Default behaviour (no mode, no `DATABASE`): **replace the persistent
  database and then the active database immediately.** This is not a
  preview.
- Modes without `DATABASE`:
  - `DRYRUN` checks the backup and both destinations and writes nothing.
  - `APPLY` restores the active database only (`ENV:DefIcons.prefs`).
  - `SAVE` restores `ENVARC:deficons.prefs` and then
    `ENV:DefIcons.prefs`.
- With `DATABASE`: DefIconsCLI uses only that file as the destination,
  whichever mode you give. `DRYRUN` still makes no configuration change.
  If the explicit destination is the installed active database,
  DefIconsCLI uses the active on-demand ENV: transaction handling; a
  normal offline copy uses the ordinary file transaction. If you name
  the installed active database explicitly, the saved database stays
  unchanged as long as the two are separate files.
- Changes data: yes, except with `DRYRUN`.
- Safety: DefIconsCLI checks the backup before writing anything.
  Ordinary file destinations use a checked temporary replacement. The
  installed active database, including when named explicitly, is
  restored using a verified write suited to the AmigaOS 3.2 on-demand
  environment. If something goes wrong, DefIconsCLI tries to put the
  original back and reports any recovery files.
- Restrictions: the backup file cannot also be the destination.

Examples:

```
DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs DRYRUN
DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs SAVE
DefIconsCLI RESTORE FILE=RAM:saved.prefs DATABASE=RAM:test.prefs
```

If you want to restore only the installed active database, prefer `APPLY` without an
explicit destination. Preview the operation first:

```
DefIconsCLI RESTORE FILE=RAM:saved.prefs DRYRUN
DefIconsCLI RESTORE FILE=RAM:saved.prefs APPLY
```

This does not change `ENVARC:` when the two installed copies are separate.
Use `SAVE` without `DATABASE` to restore both.

Warnings: `RESTORE` is designed to replace existing files. Make a new
`BACKUP` of the current database first if you might want it again. Only
the recognition rules are restored; default icons are not changed.

Related: `BACKUP`, `IMPORT INI`.

### 8.6 Import, export and edit recognition types

These four commands share the same modes:

- No mode, or `DRYRUN`: preview only. Without `DATABASE` the preview is
  based on the active database.
- `OUTPUT=<file>`: create a new database file from the selected source
  and leave the installed database alone. The output file must not
  already exist and may not be inside `ENV:` or `ENVARC:`.
- `APPLY`: change the active database.
- `SAVE`: change the persistent and then the active database. See
  section 6.6.
- `DATABASE` may be combined with `DRYRUN` or `OUTPUT`, but not with
  `APPLY` or `SAVE`.

All four commands check the entire resulting database before writing it.
None of them changes any default icon. If the change you asked for is
already present, there is no need to rewrite an unchanged file. `SAVE`
may still synchronise the active and persistent copies when they differ.

#### EXPORT INI

Purpose: export recognition types as DefIcons INI text.

Syntax:

```
DefIconsCLI EXPORT INI [TYPE=<name>] [DATABASE=<path>]
```

- Required arguments: the word `INI`.
- Optional arguments: `TYPE` to export one type; `DATABASE`.
- Default behaviour: write the complete database, in order, to the
  Shell window. Redirect it with `>` to save it.
- Changes data: no.

Examples:

```
DefIconsCLI EXPORT INI >Work:DefIconsBackup/all-types.ini
DefIconsCLI EXPORT INI TYPE=mod >RAM:mod.ini
```

Notes: the exported text contains no headings or reports. On the tested
AmigaOS 3.2 Shell, however, `>` on its own also captures error messages.
If you want to keep error messages out of the file, redirect them
separately with `*>`, as shown in section 8.10. A single-type export
contains the type's name, parent and rules only, not its children or
icon.

The INI format in brief:

- `[DefIcons]` contains `Version=1` and either `Scope=Type` (one type)
  or `Scope=Database` (all types).
- `[Type]` contains `Name=` and `Parent=`. An empty `Parent=` means a
  top-level type. A complete database also numbers each type with
  `Index=`.
- `[Rules]` contains `Rule1=`, `Rule2=` and so on, ending with `END`.
- Lines starting with `;` or `#` are comments.

Rule actions are `NAMEPATTERN`, `MATCH`, `SEARCH`, `SEARCHSKIPSPACES`,
`FILESIZE`, `PROTECTION`, `ISASCII`, `MACROCLASS`, `OR` and `END`. The
easiest way to see how these actions work is to export existing types
and look at their rules.

Related: `IMPORT INI`.

#### IMPORT INI

Purpose: add a type, replace a type's rules, or replace the whole
database from an INI file.

Syntax:

```
DefIconsCLI IMPORT INI FILE=<ini-file> [DATABASE=<path>]
  [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

The example spans three lines to make it easier to read. Type the
command on one line.

- Required arguments: the word `INI`, and `FILE`.
- Optional arguments: one position or `REPLACE`; `DATABASE`; one mode.
- Default behaviour: preview (`DRYRUN`).
- For a `Scope=Type` file:
  - if you do not give a position, the type becomes the last child of
    the parent named in the file;
  - `FIRST` or `LAST` makes it the parent's first or last child;
  - `BEFORE=<type>` or `AFTER=<type>` places it next to a sibling with
    the same parent; `AFTER` places it after that sibling's children;
  - `REPLACE` replaces only the rules of an existing type with the same
    name. Its spelling, position, parent and children are kept, and the
    parent in the file must match.
- For a `Scope=Database` file, `REPLACE` is required and positions are
  not allowed. DefIconsCLI rebuilds the entire database from the file.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.
- Refused: a new type whose name already exists (in any letter case); an
  unknown parent; an invalid file; positions combined with `REPLACE`.
- Limits: INI files up to 64 KB.

Examples:

```
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini DRYRUN
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini AFTER=iff SAVE
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini REPLACE APPLY
DefIconsCLI IMPORT INI FILE=RAM:all-types.ini REPLACE DATABASE=RAM:copy.prefs OUTPUT=RAM:new.prefs
```

Warnings: a type's position and parent decide which files reach it
(section 4.3). A correct rule placed under the wrong parent may never
match.

Related: `EXPORT INI`, `DELETE`, `MOVE`.

#### DELETE

Purpose: remove a type, or a type and all its children.

Syntax:

```
DefIconsCLI DELETE TYPE=<name> [RECURSIVE] [DATABASE=<path>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`.
- Optional arguments: `RECURSIVE`; `DATABASE`; one mode.
- Default behaviour: preview. Without `RECURSIVE`, DefIconsCLI refuses
  to delete a type that has children.
- `RECURSIVE` removes the type and every type below it. The preview
  lists them all.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.
- Restrictions: the last remaining type cannot be deleted.

Examples:

```
DefIconsCLI DELETE TYPE=dictest DRYRUN
DefIconsCLI DELETE TYPE=dictest SAVE
DefIconsCLI DELETE TYPE=basic RECURSIVE DATABASE=RAM:copy.prefs OUTPUT=RAM:nobasic.prefs
```

Warnings: deleting types leaves their `def_` icons in place. Deleting
a type and importing it again later puts it at the end of its parent
unless you give a position, which may change which files it recognises.

Related: `DELETEICON`, `IMPORT INI`, `BACKUP`.

#### MOVE

Purpose: change a type's position or parent.

Syntax:

```
DefIconsCLI MOVE TYPE=<name> [PARENT=<parent>]
  [FIRST|LAST|BEFORE=<type>|AFTER=<type>] [DATABASE=<path>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`, and at least one of `PARENT` or a
  position.
- Optional arguments: `PARENT`; one position; `DATABASE`; one mode.
- Default behaviour: preview. If you give `PARENT` but no position, the
  type becomes the new parent's last child. If you give a position but
  no `PARENT`, the type stays under its current parent.
- The type's children always move with it.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.
- Restrictions: a type cannot be moved below one of its own children. A
  type that is not already at the top level cannot be moved to the top
  level. Top-level types can be reordered.

Examples:

```
DefIconsCLI MOVE TYPE=dictest FIRST DRYRUN
DefIconsCLI MOVE TYPE=dictest PARENT=archive SAVE
DefIconsCLI MOVE TYPE=mod BEFORE=med DATABASE=RAM:copy.prefs OUTPUT=RAM:moved.prefs
```

Warnings: moving a type can change which files it recognises, and which
icon and Default Tool it inherits. The command prints a reminder.

Related: `RENAME`, `IMPORT INI`.

#### RENAME

Purpose: change a type's name.

Syntax:

```
DefIconsCLI RENAME TYPE=<name> NEWNAME=<new-name> [DATABASE=<path>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE` and `NEWNAME`.
- Optional arguments: `DATABASE`; one mode.
- Default behaviour: preview. The type keeps its rules, position, parent
  and children.
- Valid names: printable characters only, up to 255 characters, without
  `/` or `:`, and not matching another type's name, regardless of case. Changing
  only the letter case, such as `wav` to `WAV`, is allowed.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.

Examples:

```
DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest DRYRUN
DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest SAVE
```

Warnings: the `def_` icon is not renamed. After renaming, the type uses
the icon matching its new name if one exists, otherwise it inherits its
parent's icon. Rename or recreate the icon yourself if needed.

Related: `MOVE`, `CLONEICON`, `SETICON`.

### 8.7 Manage default icons

These commands work on the `def_<type>.info` files in `ENV:Sys` and
`ENVARC:Sys`. They all follow the rules below except for `BACKUPICON`,
which makes a copy and has no modes:

- No mode, or `DRYRUN`: preview only.
- `APPLY` changes `ENV:Sys` only; `SAVE` changes `ENVARC:Sys` first and
  then `ENV:Sys`.
- `DATABASE` is not accepted; the installed database is always used to
  find parents for inheritance.
- If the type already has a dedicated icon in the scope you are
  changing, `REPLACE` is required. For `SETICON`, `SETTOOL`,
  `SETTOOLTYPE` and `DELETETOOLTYPE` it is required even for a `DRYRUN`
  preview. `RESTOREICON` previews without it, but refuses to restore
  with `APPLY` or `SAVE` unless you give it. `CLONEICON` never replaces,
  and `DELETEICON` does not accept `REPLACE`.
- Commands that create or modify an icon create a dedicated icon if
  needed. When a command keeps existing settings, it takes them from the
  icon the type currently uses. The parent's icon is not changed.
  `DELETEICON` removes a dedicated icon from the selected scope or
  scopes; `BACKUPICON` does not change installed icons.
- Type names containing `/`, `\`, `:`, `*`, `?` or `#` are refused,
  because they cannot form a safe icon file name.

#### CLONEICON

Purpose: give a type its own exact copy of the icon it inherits.

Syntax:

```
DefIconsCLI CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`.
- Default behaviour: preview.
- Behaviour: copies the nearest ancestor's icon, or the generic
  `def_project.info` or `def_tool.info`, byte for byte.
- With `SAVE`, DefIconsCLI creates the persistent icon first and verifies
  the active icon. If the on-demand environment already supplies the
  correct icon, DefIconsCLI does not need a separate active write.
- Restrictions: both active and persistent destinations are checked
  before copying. The command refuses an existing dedicated icon in
  either scope, even with `APPLY` or `DRYRUN`. It never overwrites a
  pre-existing dedicated icon.

Examples:

```
DefIconsCLI CLONEICON TYPE=wav DRYRUN
DefIconsCLI CLONEICON TYPE=wav SAVE
```

Related: `SETICON`, `DELETEICON`.

#### SETICON

Purpose: install a new picture for a type's default icon.

Syntax:

```
DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE]
  [REPLACE] [USESOURCE]
```

- Required arguments: `TYPE`, and `ICON`, the full name of an existing
  `.info` file.
- Optional arguments: one mode; `REPLACE`; `USESOURCE`.
- Default behaviour: preview. When applied, the picture (normal and
  selected images, including NewIcons and colour icon images) and the
  icon type come from your icon. DefIconsCLI keeps the Default Tool and
  Tool Types that the type already uses.
- `USESOURCE` takes the Default Tool and Tool Types from your icon as
  well.
- Requirements: `icon.library` V44 or later.

Examples:

```
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info DRYRUN
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info SAVE REPLACE
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info SAVE USESOURCE
```

Warnings: when DefIconsCLI replaces an existing dedicated icon, it keeps
a backup copy and shows its location in the report. Make your own backup
with `BACKUPICON` as well.

Related: `BACKUPICON`, `RESTOREICON`, `SETTOOL`.

#### DELETEICON

Purpose: remove a type's dedicated default icon so that it inherits
again.

Syntax:

```
DefIconsCLI DELETEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`.
- Default behaviour: preview the removal and show which icon the type
  will inherit afterwards.
- `APPLY` removes only the active icon, and is refused if a permanent
  dedicated icon exists (section 6.7). `SAVE` removes both.
- `REPLACE` is not accepted.
- If the type has no dedicated icon, the report says that there is no
  need to change anything.
- Changes data: yes, with `APPLY` or `SAVE`. Recognition rules are not
  changed.

Example:

```
DefIconsCLI DELETEICON TYPE=wav SAVE
```

Warnings: there is no undo. Use `BACKUPICON` first.

Related: `BACKUPICON`, `CLONEICON`.

#### BACKUPICON

Purpose: save an exact copy of the icon a type uses.

Syntax:

```
DefIconsCLI BACKUPICON TYPE=<name> FILE=<backup>
  [SCOPE=ACTIVE|PERSISTENT|EFFECTIVE] [REPLACE]
```

- Required arguments: `TYPE` and `FILE`.
- Optional arguments:
  - `SCOPE=ACTIVE` copies the icon used in the current session;
  - `SCOPE=PERSISTENT` copies the icon from the permanent configuration;
  - `SCOPE=EFFECTIVE`, the default, uses the active icon when one is
    available and otherwise the permanent one;
  - `REPLACE` allows an existing backup file to be overwritten.
- Default behaviour: copy the icon at once. The report identifies the
  backup operation, selected scope, source icon and backup destination.
  If the type inherits its icon, the report names the type the icon
  really belongs to.
- Changes data: creates the backup file only.

Examples:

```
DefIconsCLI BACKUPICON TYPE=mod FILE=Work:DefIconsBackup/def_mod.info
DefIconsCLI BACKUPICON TYPE=wav FILE=RAM:wav.info SCOPE=PERSISTENT
```

Related: `RESTOREICON`, `BACKUP`.

#### RESTOREICON

Purpose: restore an icon backup as a type's dedicated icon.

Syntax:

```
DefIconsCLI RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN|APPLY|SAVE]
  [REPLACE]
```

- Required arguments: `TYPE` and `FILE`.
- Default behaviour: preview. DefIconsCLI checks that the backup is a
  valid icon.
- Behaviour: DefIconsCLI installs the complete backup byte for byte,
  including the picture, Default Tool, Tool Types and other icon
  settings.
- `REPLACE` is required to restore over an existing dedicated icon with
  `APPLY` or `SAVE`. A `DRYRUN` preview does not need it, so include
  `REPLACE` in the preview if you plan to use it when restoring the
  icon.

Example:

```
DefIconsCLI RESTOREICON TYPE=mod FILE=Work:DefIconsBackup/def_mod.info SAVE REPLACE
```

Notes: the restored icon is always dedicated to the type, even if you
backed up an inherited icon.

Related: `BACKUPICON`, `DELETEICON`.

### 8.8 Manage Default Tools and Tool Types

These commands follow the icon command rules in section 8.7.

#### SETTOOL

Purpose: set or clear the Default Tool of a type's icon.

Syntax:

```
DefIconsCLI SETTOOL TYPE=<name> {TOOL=<path>|CLEAR} [DRYRUN|APPLY|SAVE]
  [REPLACE]
```

- Required arguments: `TYPE`, and either `TOOL` or `CLEAR`.
- `TOOL=<path>` sets the program used to open files of this type.
- `CLEAR` removes the Default Tool. Workbench will then have no program
  to open files of this type when you double-click them.
- Default behaviour: preview. DefIconsCLI keeps everything else in the
  icon.
- A missing program produces a warning but does not stop the change.
- Requirements: `icon.library` V44 or later.

Examples:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=SYS:Utilities/MultiView DRYRUN
DefIconsCLI SETTOOL TYPE=mod TOOL=Work:Audio/Player SAVE REPLACE
DefIconsCLI SETTOOL TYPE=mod CLEAR SAVE REPLACE
```

Related: `INFO`, `CHECK`, `SETTOOLTYPE`.

#### SETTOOLTYPE

Purpose: add, change, enable or disable one Tool Type.

Syntax:

```
DefIconsCLI SETTOOLTYPE TYPE=<name> KEY=<key>
  {VALUE=<value>|FLAG|ENABLE|DISABLE} [DRYRUN|APPLY|SAVE] [REPLACE]
```

- Required arguments: `TYPE`, `KEY`, and exactly one action.
- Actions:
  - `VALUE=<value>` sets `KEY=value`, replacing an existing entry for
    the same key;
  - `FLAG` sets `KEY` on its own, with no value;
  - `DISABLE` puts an existing entry in brackets, such as `(KEY=value)`,
    so programs ignore it;
  - `ENABLE` removes the brackets again.
- Default behaviour: preview. DefIconsCLI keeps the other Tool Types,
  their order and the rest of the icon.
- Keys: matched regardless of case; up to 127 printable characters; no
  spaces, `=`, `(` or `)`.
- Values: up to 1023 characters. Quote values containing spaces.
- Refused: keys `IM1` to `IM8`, which hold NewIcons picture data;
  `ENABLE` or `DISABLE` for a key that does not exist; a key that
  appears more than once in the icon.

Examples:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench SAVE REPLACE
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET FLAG DRYRUN REPLACE
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET FLAG SAVE REPLACE
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET DISABLE SAVE REPLACE
```

Notes: `REPLACE` refers to replacing the existing dedicated icon file,
not to replacing the Tool Type. It is needed whenever the type already
has its own icon.

Related: `DELETETOOLTYPE`, `INFO`.

#### DELETETOOLTYPE

Purpose: remove one Tool Type.

Syntax:

```
DefIconsCLI DELETETOOLTYPE TYPE=<name> KEY=<key> [DRYRUN|APPLY|SAVE]
  [REPLACE]
```

- Required arguments: `TYPE` and `KEY`.
- Default behaviour: preview. The command removes the entry whether it
  is enabled or disabled. If the key does not exist, nothing happens and
  the command succeeds.

Example:

```
DefIconsCLI DELETETOOLTYPE TYPE=mod KEY=PUBSCREEN SAVE REPLACE
```

Related: `SETTOOLTYPE`.

### 8.9 Command and mode summary

- Read-only: `HELP`, `LIST`, `INFO`, `TEST`, `CHECK`, `CHECK ALL`,
  `EXPORT INI`.
- Creates a backup file at once: `BACKUP`, `BACKUPICON`.
- Database changes, preview by default: `IMPORT INI`, `DELETE`, `MOVE`,
  `RENAME`. Modes `DRYRUN`, `OUTPUT`, `APPLY`, `SAVE`.
- Database restore: `RESTORE`. **Writes at once if no mode is given.**
  Modes `DRYRUN`, `APPLY`, `SAVE`.
- Icon changes, preview by default: `CLONEICON`, `SETICON`,
  `DELETEICON`, `RESTOREICON`, `SETTOOL`, `SETTOOLTYPE`,
  `DELETETOOLTYPE`. Modes `DRYRUN`, `APPLY`, `SAVE`.

### 8.10 Return codes

DefIconsCLI sets the standard AmigaDOS return code. You can test it in
scripts with `If WARN` or `If ERROR`.

- 0: success, a successful preview, or nothing needed to be done.
- 5 (WARN): a warning or non-matching result, such as `CHECK` warnings,
  a `TEST` mismatch, an empty database, or a completed operation with a
  cleanup warning. Some completed operations, such as `BACKUP`, can
  return 0 and still report a staging-directory cleanup warning. Always
  read the report as well as checking the return code.
- 10 (ERROR): invalid arguments, unsupported Workbench, a file or data
  error, a refused or failed change, or `CHECK` errors.
- 20 (FAIL): not enough memory, or the running system does not provide
  the identification service needed by `TEST`.

DefIconsCLI sends messages to the Shell's error output where AmigaOS
provides one. On the tested AmigaOS 3.2 Shell, an ordinary `>`
redirection captures both the normal output and the messages. To keep an
exported file free of messages, redirect them separately with `*>`:

```
DefIconsCLI EXPORT INI >RAM:all.ini *>RAM:errors.txt
```

## 9. Safety, backups and recovery

### 9.1 Built-in protection

DefIconsCLI is designed to avoid damaging your configuration:

- Changes are previewed by default (except `RESTORE`; see section 6.4).
- Every database is checked before it is used, and every new database is
  checked completely before it is written.
- Ordinary replacements use checked temporary files. Active `ENV:`
  updates use verified writes suitable for the on-demand environment.
  DefIconsCLI checks the result and avoids redundant active icon writes
  when the intended icon is already available.
- If something goes wrong part-way through a change, DefIconsCLI tries
  to put the original files back and reports the result.
- Backup and output files are never written over existing files (except
  `BACKUPICON REPLACE`), and are not allowed inside `ENV:` or `ENVARC:`.
- `REPLACE` is required to replace an existing dedicated icon with
  `SETICON`, `SETTOOL`, `SETTOOLTYPE`, `DELETETOOLTYPE` or
  `RESTOREICON`. `CLONEICON` never overwrites, and `DELETEICON` does not
  accept `REPLACE`. See section 8.7 for preview behaviour.

These safeguards have been tested, but they cannot cover everything. For
example, a power cut or a filing system fault can occur while writing.
Keep your own backups.

### 9.2 What to back up

Before making changes, back up:

1. The recognition database:

   ```
   DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-original.prefs
   ```

2. The default icon of each type you intend to change:

   ```
   DefIconsCLI BACKUPICON TYPE=wav FILE=Work:DefIconsBackup/wav.info
   ```

3. Optionally, all saved default icons, using the standard AmigaDOS
   `Copy` command:

   ```
   Copy ENVARC:Sys Work:DefIconsBackup/Sys ALL CLONE
   ```

If your active and persistent settings differ, keep separate backups
before changing them. For the saved database, use `BACKUP` with
`DATABASE=ENVARC:deficons.prefs`. For a saved icon, use `BACKUPICON`
with `SCOPE=PERSISTENT`. To back up the active copies specifically, use
`DATABASE=ENV:DefIcons.prefs` or `SCOPE=ACTIVE` respectively. Choose
separate, new backup file names. Make a note of whether each icon is
dedicated or inherited so you can restore its original inheritance
state.

Keep backups on a disk other than the RAM Disk, as AmigaOS clears the
RAM Disk when you restart the Amiga.

### 9.3 Restoring

- Database: `RESTORE FILE=<backup> SAVE` (section 8.5).
- One icon: `RESTOREICON TYPE=<name> FILE=<backup> SAVE REPLACE`
  (section 8.7).
- A type that previously had no dedicated icon:
  `DELETEICON TYPE=<name> SAVE`, so that it inherits again.

Use `SAVE` without `DATABASE` to restore both installed databases.
`APPLY` restores only the active copy. `RESTORE` without a mode or
`DATABASE` also restores both copies immediately, so preview it first.
If you have separate backups, restore the persistent configuration first
and then apply the active backup (example 7.18). After restoring, use
`CHECK ALL` to confirm the result and refresh Workbench windows or
restart if necessary (section 6.8).

### 9.4 Operations that need extra care

- `RESTORE` without a mode keyword writes immediately, replacing both
  installed databases unless a single `DATABASE` destination is supplied.
- `IMPORT INI` with a complete database file and `REPLACE` replaces
  every type.
- `DELETE ... RECURSIVE` removes a type and all types below it.
- `DELETEICON` removes icon files; there is no undo.
- `MOVE`, `RENAME` and `DELETE` of a parent type can change the icons
  and Default Tools inherited by its children, and can change which
  files are recognised at all. A moved or renamed type keeps its rules
  but not necessarily its icon.
- `SAVE` of a database change also makes any earlier `APPLY` database
  changes permanent (section 6.6).

Always read the `DRYRUN` preview first.

### 9.5 Copies kept by icon commands

Before an icon command replaces an existing dedicated icon, DefIconsCLI
copies the original and checks the copy. If DefIconsCLI keeps a copy
after the command finishes, the report shows its location as
`Active backup` or `Persistent backup`. DefIconsCLI does not remove
these copies automatically. They are useful for recovery, but are not a
substitute for your own backups.

### 9.6 Recovery files after a failure

If a change fails and the original cannot be fully restored,
DefIconsCLI stops with return code 10 and lists the files it has kept.
Database recovery files have names beginning with `DBK`, and icon
transaction drawers have names beginning with `DIC`, in the same
directory as the file being changed. For example:

```
ENVARC:Sys/DIC45ca000350063300
```

`CHECK ALL` reports such files as possible recovery artefacts. Do not
delete them until you have checked that your configuration is correct,
for example with `CHECK ALL` and `INFO`. If in doubt, restore your own
backup first.

Sometimes a completed change may leave a temporary file or drawer that
DefIconsCLI cannot remove. Read the cleanup warning and inspect the
reported location before removing anything. A cleanup warning does not
necessarily mean the change failed. Check both the reported transaction
outcome and the return code.

### 9.7 Incompatible database files

DefIconsCLI refuses to read a database it does not fully understand,
rather than risk writing a damaged file. This protects you when a
database comes from another system. See section 10.4.

## 10. Troubleshooting

### 10.1 "Unsupported installed Workbench"

DefIconsCLI either found an installed Workbench older than V47 or could
not open the required library. It refused the operational command before
reading or changing your configuration. Use the supported AmigaOS 3.2
Workbench V47 environment. Later versions pass the check but are
unverified. Do not use `UNSAFE` to get past this check on an older
system.

### 10.2 The database cannot be found

Without `DATABASE`, DefIconsCLI looks for `ENV:DefIcons.prefs`, then
`ENVARC:deficons.prefs`, then `SYS:Prefs/Env-Archive/deficons.prefs`. If
it cannot find any of these files, the DefIcons preferences have
probably never been saved, or `ENV:` or `ENVARC:` is not assigned. Check
the assigns with:

```
Assign
```

If you have a backup, restore it with `RESTORE ... SAVE`. The usual
commands for editing the installed database need `ENV:DefIcons.prefs` to
be available.

### 10.3 A file is not recognised, or is recognised as the wrong type

1. Run `DefIconsCLI TEST <file>` to see the current result.
2. Use `EXPORT INI TYPE=<type>` to read the rules of the type you
   expected.
3. Check the type's parent with `INFO`. DefIcons only tries a child type
   if its parent's rules matched. For example, it only tries types under
   `ascii` for text files.
4. Check the order and the more specific types. An earlier sibling with
   a broader rule may match first, and a child type may claim the file
   before you expect it to. For example, on a standard installation a
   text file called `Readme` is identified as `doc`, a child of `ascii`,
   rather than as `ascii`. Use `MOVE` to change the order.
5. A file that already has its own `.info` file uses that icon, not a
   default icon. `TEST` reports this as `Real .info file: Yes`.

### 10.4 The database is reported as invalid or incompatible

DefIconsCLI is designed for the database layout used by AmigaOS 3.2.
DefIconsCLI may reject files from another DefIcons release or operating
system, for example if they contain duplicate type names or unsupported
rule actions. A structurally valid file may still be incompatible with
the native Default Icons Preferences editor.

Do not try to use an incompatible file as your installed database. Use a backup
made on this system, or rebuild the configuration with the Default Icons
Preferences editor.

**Warning: AmigaOS 4.x databases and the AmigaOS 3.2 editor.** A
reported test with an AmigaOS 4.1 database resulted in a Guru Meditation
when selecting the `country` type in the AmigaOS 3.2 Default Icons
Preferences editor. Later controlled tests localised the problem to the
Advanced Settings view of the editor. Do not load unfamiliar databases
into the installed preferences editor just because their file format can be parsed.

The `country` rule contains 42 raw data bytes which expand to 132
characters when displayed with escapes. This expansion could explain the
compatibility problem, but the exact internal fault has not been
established.

DefIconsCLI uses a conservative limit of 80 escaped characters per
variable recognition operand when generating an edited database. This is
not a universal DefIcons file-format limit. `CHECK` can report operands
that exceed it, and you can still inspect or export a structurally valid database without changing it. A targeted leaf `DELETE` or `IMPORT INI ...
REPLACE` can repair an offending rule or type if the entire resulting
database satisfies the safeguard. Other incompatible records must not
remain in the output.

Use a separate backup. Where possible, inspect an independent copy with
`CHECK DATABASE=<path>` before opening it in the native editor. For the
investigation and the exact limit calculation, see sections 8.4 and 14.6
of the [DefIcons Technical Reference](DefIcons_Technical_Reference.md).

### 10.5 Changes disappear after a restart

If you made the change with `APPLY`, it only affects the current session.
Repeat it with `SAVE`, using `REPLACE` for an existing dedicated icon
where the command requires it. Use `CHECK ALL` to see whether the active and
persistent databases differ.

### 10.6 A saved change does not appear in Workbench

Even though the files have changed, Workbench may still show icons it
loaded earlier. Choose Update from the Window menu for the drawer, or
close and reopen it. Use `TEST` to confirm what DefIcons now reports. If
necessary, restart the Amiga. See section 6.8.

### 10.7 ENV: and ENVARC: show different contents

This difference is often normal:

- With the AmigaOS 3.2 on-demand environment, `ENV:Sys` lists only the
  icons that have been used so far (section 6.2).
- `APPLY` deliberately makes the active copy different until the next
  restart.

`INFO TYPE=<name>` shows both copies side by side, and `CHECK ALL`
compares the two databases and lists icons that exist only in the
current session.

### 10.8 A default icon is missing

`INFO` and `CHECK` report `MISSING` when neither the type nor any of its
ancestors has a default icon and the generic `def_project.info` and
`def_tool.info` are also absent. Restore a backup, or install an icon
with `SETICON`.

### 10.9 Common CHECK findings

- `Default Tool: <unset>; associated project files may not open`:
  Workbench has no program to open these files when you double-click
  them. Set a tool with `SETTOOL` if you want one. On a standard
  installation several types have no Default Tool.
- "Default Tool location could not be accessed": the program's volume is
  not available, or the path is wrong. The path is reported as
  unverified, not missing.
- "DiskObject contains malformed application ToolTypes": an icon
  contains Tool Type lines that DefIconsCLI cannot interpret safely.
  Icon commands may refuse to change such an icon. Inspect it with
  `INFO`, or replace it with `SETICON ... USESOURCE` or `RESTOREICON`.
- "DefIconsCLI transaction directory": see section 9.6.

### 10.10 A command is refused

- "requires TYPE and its matching ICON or TOOL argument": a required
  argument is missing, two alternatives were combined, or a keyword was
  used that this command does not accept.
- "SETTOOL refused: Type 'wav' already has a dedicated icon. Specify
  REPLACE to modify the existing icon." (or the same message for
  another icon command): repeat the command with `REPLACE`. For
  `SETICON`, `SETTOOL`, `SETTOOLTYPE` and `DELETETOOLTYPE` this applies
  to `DRYRUN` previews too. Nothing was changed. The message may be
  followed by a `Reason:` line repeating the cause.
- "RESTOREICON refused: ... Specify REPLACE to restore over the existing
  icon.": add `REPLACE` if you want the backup to replace the current
  icon.
- "BACKUPICON refused: the backup destination already exists.": choose
  a new file name, or add `REPLACE` to overwrite the old backup. In
  version 1.0.0 this message is followed by `Reason: A dedicated icon
  already exists.`; that line refers to the backup file, not to the
  type's icon.
- "A dedicated icon already exists": `CLONEICON` never overwrites.
- "The output file already exists" or "The backup file already exists":
  choose a new file name.
- "The backup destination is protected": choose a location outside
  `ENV:` and `ENVARC:`.
- "DATABASE cannot be combined with APPLY or SAVE": for `IMPORT INI`,
  `DELETE`, `MOVE` and `RENAME`, use `OUTPUT` to write a separate file or
  leave out `DATABASE` to change the installed database. `RESTORE` is
  different: `DATABASE` selects a single destination (section 8.5).
- "CHECK accepts VERBOSE, ...": use a supported `CHECK` or `CHECK ALL`
  form from the syntax above.
- "TEST does not support UNSAFE.": remove `UNSAFE`. In version 1.0.0
  the same message is also shown when `UNSAFE` is given with a
  misspelt or unknown command name, so check the spelling of the
  command as well.

### 10.11 Protected files and drawers

If a database or icon is protected against writing or deletion, or the
disk is write-protected, the change fails with a DOS error. DefIconsCLI
tries to put the original back. Check the protection bits with `List`
and change them with `Protect` if appropriate, then try again.

When a volume is not mounted, DefIconsCLI reports an error instead of
opening a "Please insert volume" requester.

## 11. Known limitations

The following apply to version 1.0.0.

Compatibility:

- AmigaOS 3.2 with Workbench V47 is supported. Later Workbench versions
  pass the minimum-version check but are unverified. On older systems
  operational commands are refused; forcing them with `UNSAFE` has
  caused crashes and resets in testing.
- The AmigaOS 3.2 database layout is the supported target. Databases from
  other systems may be refused or may be unsafe to open in the native
  editor, even if structurally valid (section 10.4).
- Testing has used representative icons, filing systems and
  configurations. Unusual handlers, link types and alternative assign
  arrangements have not all been tested.

Behaviour:

- DefIconsCLI does not tell the running DefIcons system or Workbench to
  reload. Changes took effect immediately on the tested systems, but
  this is not guaranteed (section 6.8).
- A type that is not already at the top level cannot be moved to the top
  level.
- Renaming, moving or deleting a type never renames, moves or deletes
  its `def_` icon.
- `CLONEICON` copies the icon contents but not the file's date, comment
  or protection bits.
- `SETICON` and `SETTOOL` save icons through `icon.library`. The icon
  settings are preserved, but the file may not be byte-identical to the
  original. Use `RESTOREICON` for an exact copy.
- `LIST ICONS` and `LIST INHERITED` show the permanent icons only.
- `CHECK` and `CHECK ALL` do not repair anything, do not delete recovery
  files, do not look for unused icons and do not check icon pictures. Scope
  validation uses logical `ENV:`/`ENVARC:` paths and DOS object identity, so
  custom boot-volume names do not affect the associated-icon check. A location
  that cannot be inspected is reported as unverified, not as a corrupt icon.
- `TEST` reports what the running DefIcons system does; DefIconsCLI does
  not evaluate recognition rules itself. The exact meaning of some
  rarely used rule settings has not been fully established, although
  they are always preserved exactly.
- DefIconsCLI cannot check Default Tools given without a full path.
- DefIconsCLI cannot fully protect against a power cut or system failure
  during a change.

Not yet verified for this release:

- Visual refresh of Workbench windows and double-click launching after
  changes have been checked on an emulated Amiga, but not repeated on
  real hardware.
- Low-stack invocation through `Execute` has not been verified with the
  final 1.0.0 build. Starting the program directly from the Shell with
  automatic stack allocation has been verified (section 2.2). This is a
  limitation of the testing. It does not mean you need to increase the
  stack for ordinary Shell use.

## 12. Glossary

- Active: The settings currently in use, held in `ENV:`. Lost at restart
  unless saved.
- APPLY: DefIconsCLI mode that changes the active settings only.
- Assign: A logical name such as `ENV:` or `C:` that stands for a
  directory.
- Child type: A type placed under another type in the DefIcons family
  tree.
- Dedicated icon: A default icon belonging to one type, such as
  `def_wav.info` for `wav`.
- Default icon: An icon supplied by DefIcons for files that have no
  `.info` file.
- Default Tool: The program, stored in a Project icon, that opens the
  file when it is double-clicked.
- DefIcons: The AmigaOS program (`C:DefIcons`) that identifies files and
  supplies default icons.
- DRYRUN: DefIconsCLI mode that previews a change without making it.
- `ENV:`: The working environment directory, normally `RAM:ENV`.
- `ENVARC:`: The permanent environment directory, normally
  `SYS:Prefs/Env-Archive`.
- Inherited icon: An icon a type shares with a parent or another
  ancestor because it has no icon of its own.
- INI file: The plain-text format DefIconsCLI uses to export and import
  recognition types.
- Parent type: The type directly above another type in the family tree.
- Persistent: The saved settings in `ENVARC:`, which survive a restart.
- Project icon: An icon representing a document or data file.
- Protection bits: File attributes, such as read, write, execute and
  delete, shown by `List` and changed by `Protect`.
- Recognition database: The DefIcons preference file that holds all
  types and their rules.
- Recognition rule: A test, such as a file name pattern or bytes at a
  fixed position, that decides whether a file belongs to a type.
- Root type: A type at the top of the family tree, usually `project`.
- SAVE: DefIconsCLI mode that changes the persistent and active
  settings.
- Startup-Sequence: The script in `S:` that AmigaOS runs when it starts.
- Tool icon: An icon representing a program.
- Tool Types: Lines of text in an icon that pass settings to a program.
- Type: A named kind of file known to DefIcons, such as `ilbm` or `mod`.

## 13. Credits, licence and support

Copyright (c) 2026 Kerry Thompson.

Project website:

```
https://github.com/Kwezza/DefIconsCLI
```

If you find a problem, please report it through the project website. Include the
DefIconsCLI version shown by `Version C:DefIconsCLI`, your AmigaOS
version, the exact command you typed, and the full output.

DefIconsCLI is released under the MIT License. You can find the licence
in the `LICENSE` file supplied with DefIconsCLI and in the project
repository. It is also reproduced here:

```
MIT License

Copyright (c) 2026 Kerry Thompson

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the
"Software"), to deal in the Software without restriction, including
without limitation the rights to use, copy, modify, merge, publish,
distribute, sublicense, and/or sell copies of the Software, and to
permit persons to whom the Software is furnished to do so, subject to
the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
```

DefIconsCLI is an independent utility. DefIcons, the Default Icons
Preferences editor, Workbench and AmigaOS are not part of DefIconsCLI
and are not included with it.


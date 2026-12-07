# DefIconsCLI User Manual (STE edition)

Version 1.0.0 for AmigaOS 3.2 (Workbench V47)

This manual describes DefIconsCLI 1.0.0. To identify the program, enter
`Version C:DefIconsCLI`. The version string is
`DefIconsCLI 1.0 (4.12.2026)`. The source code and test reports support
the descriptions in this manual. The manual identifies conditions that tests have not verified.

This edition uses Simplified Technical English (STE) writing principles.
It retains Amiga technical terms and command syntax. It is not a
formally validated ASD-STE100 document. See the
[original user manual](DefIconsCli_Manual.md) for comparison.

For a short command reference, see the [Command List](CommandList.md).
For information about the database format and how AmigaOS uses it,
see the [DefIcons Technical Reference](DefIcons_Technical_Reference.md).

## Contents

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

DefIconsCLI is a Shell utility for AmigaOS 3.2. Use it to examine and
change the DefIcons configuration.

DefIcons identifies files that do not have their own icons. Open a drawer
in Workbench with "Show All Files" selected. Workbench asks DefIcons to
identify each file without an icon. For example, DefIcons can identify
a picture, a sound sample or a text file. Workbench displays a
default icon for that type. When you double-click the file, Workbench
uses the Default Tool in the default icon to open the file.

Use DefIconsCLI in the Shell to do these tasks:

- List the file types and their hierarchy.
- Identify the type that DefIcons uses for a file.
- Examine the default icon, Default Tool and Tool Types for a type.
- Check the configuration for errors, missing icons and missing programs.
- Change the Default Tool or Tool Types of a type.
- Install, copy, back up, restore or remove default icons.
- Add file types and change recognition rules.
- Move, rename or delete file types.
- Export file types as text. Import the text on another Amiga.
- Back up and restore the complete recognition database.

### 1.2 Why you might want it

AmigaOS 3.2 includes the Default Icons Preferences editor
(`SYS:Prefs/DefaultIcons`). Use this editor to change recognition rules
in a graphical interface. DefIconsCLI is an additional utility. It does
not replace the editor. Use DefIconsCLI for these tasks:

- Find why a file opens in an incorrect program.
- Find which icon a file uses.
- Make the same change again, or use a script.
- Preview a change before you make it.
- Test a change in the current session only.
- Keep separate backups of the database and individual default icons.
- Share a file type definition as a short text file.
- Find configuration problems that Workbench does not show.

### 1.3 How it works, in brief

Most editing commands show a preview if you do not specify a mode.
They do not change the configuration during the preview.
**CAUTION:** `RESTORE` writes immediately unless you specify `DRYRUN`.
`BACKUP` and `BACKUPICON` also write their output files immediately.
Select one of these modes to change the installed configuration:

- `APPLY` changes the current session only. The changes do not remain
  after you restart the Amiga.
- `SAVE` changes the permanent configuration and the current session.

These modes are equivalent to the Use and Save buttons in Preferences
editors. See section 6 for more information.

## 2. System requirements

### 2.1 Operating system

Use DefIconsCLI on AmigaOS 3.2 with `workbench.library` version 47.
Later Workbench major versions pass the minimum-version check.
Independent tests have not verified these versions.
DefIconsCLI does not claim support for them.

DefIconsCLI checks the installed Workbench version before it executes an
operational command. If the version is too old or the library is missing,
the command stops with return code 10. It does not read a database or
change the configuration. It reports the versions that it finds.

AmigaOS 3.1, 3.1.4, 3.5 and 3.9 usually supply older Workbench versions.
DefIconsCLI refuses operational commands on these systems.

Enter `DefIconsCLI` with no arguments (or only whitespace) to see the
introduction. Enter `DefIconsCLI HELP` to see the command reference.
Neither operation checks the Workbench version or opens a database.

**CAUTION:** The `UNSAFE` switch skips the Workbench check for one
command. Use this switch only for development and diagnosis. Tests on
older systems caused the Amiga to crash or reset. Do not use this
switch on a system that you must protect. See section 11.

### 2.2 Processor

The program uses the Motorola 68000 instruction set. A 68020 processor
or better is not necessary. A maths coprocessor (FPU) is not necessary.

DefIconsCLI automatically uses a 64 KB application stack at startup.
You do not need to increase the Shell stack with the `Stack` command.
Tests used direct Shell commands with a standard 4096-byte Shell stack.

### 2.3 Libraries and system components

- `workbench.library` V47 is the minimum version for operational
  commands. Later versions pass the check but are unverified.
  The no-argument introduction and `HELP` do not need this library.
- Icon reports and commands need `icon.library`. `SETICON` and
  `SETTOOL` check for V44 or later.
- `TEST` uses the running DefIcons system to identify a file.
  It needs `icon.library` V47 and DefIcons 47.8 or later with
  identification support. AmigaOS 3.2 supplies this support.
- Install and run DefIcons (`C:DefIcons`) before you use `TEST`.
  DefIcons must run for changes to have an effect in Workbench.

You do not need other libraries or third-party software.

### 2.4 Preference files and icon formats

DefIconsCLI reads and writes the AmigaOS 3.2 DefIcons recognition
database. The usual locations are `ENV:DefIcons.prefs` and
`ENVARC:deficons.prefs`.

Databases from other systems can have different contents. This includes
earlier DefIcons versions, other operating systems and Workbench
replacements. DefIconsCLI checks each database before it uses it.
It refuses a database that it cannot interpret. See section 10.4.

Default icons are standard Workbench icon files. The commands support
classic (planar) icons, NewIcons and AmigaOS 3.5 style colour icons
(also called GlowIcons). Tests used examples of each format.
Tests did not include all possible icon variations.

### 2.5 Tested and untested configurations

Confirmed by testing:

- Emulated Motorola 68000 Amiga with AmigaOS 3.2, Kickstart 47.102,
  Workbench 47.5 and DefIcons 47.9. It had no FPU, 2 MB of Chip RAM
  and 8 MB of Fast RAM.
  - Tests of the latest 1.0.0 compatibility correction build used
    WinUAE 68000. They included direct Shell stack tests at 4 KB
    and 16 KB, `CHECK ALL QUIET`, `CLONEICON SAVE` and
    `RESTORE` to explicit active and RAM Disk destinations.
    The tests did not repeat the complete acceptance test matrix.
- Real Amiga 600 with a 68040 accelerator and WinUAE with a 68030.
  Both used AmigaOS 3.2 with Kickstart 47.111, Workbench 47.5,
  `icon.library` 47.5 and DefIcons 47.9.
  Tests used pre-release builds of version 1.0.
- Emulated 68000 Amiga with Kickstart 3.1 and Workbench 2.04.
  DefIconsCLI correctly refused the command and did not crash.

Not independently verified:

- Other AmigaOS 3.2.x updates and later Workbench versions.
  The version check accepts them, but tests have not verified them.

Not supported:

- Systems with `workbench.library` older than V47.
- AROS, MorphOS, AmigaOS 4 and Workbench replacements.
  A successful minimum-version check does not prove compatibility.

For the exact build and test details, see the
[68000 compatibility corrections report](V1_68000_COMPATIBILITY_CORRECTIONS_REPORT.md)
and [project status](PROJECT_STATUS.md). The real A600 acceptance
tests apply only to the builds in these reports.

### 2.6 Memory and disk space

The compatibility correction build of 4 December 2026 is 214,280 bytes
(approximately 209 KiB). The recognition database is usually only a few
kilobytes. There is no formal minimum memory requirement.
Tests used systems with 2 MB of Chip RAM and 8 MB to 256 MB of Fast RAM.

## 3. Installation

### 3.1 Copying the program

DefIconsCLI is one program file. It has no installer. You do not need
additional assigns, libraries or configuration files. Do not change
the Startup-Sequence to install DefIconsCLI.

You can run the program from any drawer. If you copy it to `C:`, you
can enter `DefIconsCLI` in any Shell without its full path.
For example, if the program is in `RAM:`:

```
Copy RAM:DefIconsCLI C:
```

Alternatively, put the program in a different drawer, for example
`Work:Tools/`. Enter its full path to run it:

```
Work:Tools/DefIconsCLI LIST
```

The examples in this manual assume that the program is in `C:` or
in another drawer in the Shell command path.

DefIconsCLI has no Workbench icon. Use the Shell to run it.

### 3.2 Running the program

Open a Shell. Enter the program name followed by a command.
The case of command names and keywords does not matter.
For example, `list`, `List` and `LIST` have the same effect.
This manual uses capital letters for command names and keywords.

Enter the program name without a command to see a short introduction:

```
DefIconsCLI
```

### 3.3 Built-in help

To see the complete built-in command reference, enter:

```
DefIconsCLI HELP
```

In a Shell window, DefIconsCLI shows one page of help at a time.
Press Space or Return to see the next page. Press Q or Ctrl-C to stop.
Redirect the output to a file to get all the text without pauses or
formatting codes. You can print this file or read it in a text editor:

```
DefIconsCLI HELP >RAM:DefIconsCLI-help.txt
```

Do not add more words after `HELP`. DefIconsCLI refuses
`DefIconsCLI HELP LIST`.

### 3.4 Removing the program

Delete the program file. There are no other installed DefIconsCLI files.
Your backup files remain in the locations where you saved them.

## 4. Understanding DefIcons

You do not need to know the database format to use DefIconsCLI.
This section explains the terms and concepts in this manual.

### 4.1 Icons and .info files

On the Amiga, a separate file contains the icon for a file.
Its name is the file name with `.info` added.
For example, the icon for `Work:Letter.txt` is
`Work:Letter.txt.info`. An icon contains a picture and other data:

- Icon type: for example, Tool icon (a program) or Project icon
  (a document).
- Default Tool (for a Project icon): the program that opens the file
  when you double-click it.
- Tool Types: short lines of text that give settings to a program,
  for example `PUBSCREEN=Workbench`.

Many files have no `.info` file. For example, files from other
computers or archives frequently have no icon. Select "Show All Files"
in Workbench to see these files. DefIcons supplies their default icons.

### 4.2 How DefIcons recognises files

DefIcons contains a list of file types, for example `ilbm`, `mod` and
`ascii`. Each type has recognition rules. A rule can check:

- The file name, for example, "ends with `.mod`".
- Bytes at a specific position, for example, "starts with `FORM`
  and has `ILBM` at position 8".
- If the file contains readable text.
- The file's protection bits.

When Workbench needs an icon for a file, DefIcons checks its types
in order. It uses the first type whose rules match.

### 4.3 Parent and child types

The types form a tree. For example, on a standard AmigaOS 3.2 system,
`wav`, `mp3` and `8svx` are children of `sound`.
The `sound` type is a child of `project`:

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

There are two effects of this structure.

First, DefIcons checks a child type only if the parent's rules match.
For example, it checks the children of `ascii` only for readable
text files. A rule under `ascii` cannot identify a binary file.
This is true even if the child's own rule matches the binary file.

Second, a child type can use its parent's default icon. If there is no
icon for `wav`, a file of type `wav` uses the icon for `sound`.
See section 4.5.

The type at the top of a tree is a root type, usually `project`.

### 4.4 Rule order

DefIcons checks the children of one parent in order from top to
bottom. The first match has priority. If two children match a file,
DefIcons selects the child nearest the top. Use DefIconsCLI to select
the position of a type when you add or move it.

### 4.5 Default icons and def_ files

A default icon is a standard icon file. Its name starts with `def_`,
then the type name, then `.info`. For example, the default icon for
`mod` is `def_mod.info`. The `Sys` directory of the environment
contains these files, for example `ENVARC:Sys/def_mod.info`.

A dedicated icon is the `def_` icon for a specific type.
If the type has no dedicated icon, DefIconsCLI looks for its parent's
icon. If the parent has no icon, it looks at the next ancestor.
When a type uses an ancestor's icon, it inherits that icon.
If there is no ancestor icon, DefIconsCLI tries `def_project.info`
first and then `def_tool.info` as generic default icons.

If you change the icon for `sound`, you also change the icon for sound
types that inherit it. To change only `wav`, first give `wav` a
dedicated icon. Some DefIconsCLI commands do this automatically.
See section 8.

### 4.6 Recognition rules versus default icons

The recognition database and default icons have different functions:

- The recognition database identifies the type of a file. It contains
  type names, the tree of types and recognition rules. It contains no
  pictures or Default Tools.
- Default icons control the appearance of the file and which program
  opens it.

If you rename or delete a type, DefIconsCLI does not rename or delete
its `def_` icon. If you change an icon, the rules do not change.

### 4.7 The DefIcons preference database

One database file contains the recognition rules.
AmigaOS 3.2 usually has two copies of this file:

- `ENV:DefIcons.prefs`: the copy that the current session uses.
- `ENVARC:deficons.prefs`: the permanent copy on your system disk
  in `SYS:Prefs/Env-Archive/`.

AmigaDOS file names are not case-sensitive.
`DefIcons.prefs` and `deficons.prefs` refer to the same name.
See section 6 for the relationship between the two copies.

You can use DefIconsCLI with a separate copy of the database,
for example in `RAM:`. Use a copy to test changes safely.

## 5. Getting started

This section uses only read-only commands.
They do not change your configuration (see section 6.2).

The examples show output from a standard AmigaOS 3.2 system.
The output on your system can be different.

### 5.1 List the recognised file types

```
DefIconsCLI LIST
```

The output shows the tree of recognised types and the total.
Child types appear below and to the right of their parents:

```
DefIconsCLI 1.0.0 - Type Hierarchy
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

The `Database:` line identifies the database file.

Use `FLAT` to get a list with one name on each line.
You can save this list to a file:

```
DefIconsCLI LIST FLAT >RAM:types.txt
```

### 5.2 Look at one type

```
DefIconsCLI INFO TYPE=mod
```

`INFO` shows the position of the type in the tree.
It also shows its default icon in the current session and the
permanent configuration. For example:

```
DefIconsCLI 1.0.0 - Type Information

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

`Own` shows that `mod` has a dedicated icon. If a type uses its
parent's icon, the report shows `Inherited`. It identifies the parent
as the source type. `Icon type: 4` is the internal number for a Project icon.

The `Resolution basis` line shows that DefIconsCLI uses the files on
disk. Workbench can still show an older icon that it loaded earlier.

### 5.3 See the recognition rules for a type

```
DefIconsCLI EXPORT INI TYPE=mod
```

This command prints the type in DefIcons INI format. This is a text
format. See section 8.6:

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

This rule identifies a file if its name starts with `mod.`, ends with
`.mod` or contains `.mod.`. The patterns use AmigaDOS wildcards.

### 5.4 Find out which type a file is

```
DefIconsCLI TEST Work:Documents/Notes.txt
```

`TEST` asks the running DefIcons system to identify the file.
It reports the type, parent, icon and Default Tool for the file.
If you expect a specific type, add `EXPECT`:

```
DefIconsCLI TEST Work:Documents/Notes.txt EXPECT ascii
```

The last line of the report is `Result: PASS` or `Result: FAIL`.
If the type does not match, the return code is 5. A script can use
this return code.

### 5.5 See which types have their own icons

```
DefIconsCLI LIST ICONS
DefIconsCLI LIST INHERITED
```

`LIST ICONS` shows the default icon and Default Tool for each type
in the permanent configuration. `LIST INHERITED` lists only types
that inherit an icon.

### 5.6 Check the whole configuration

```
DefIconsCLI CHECK ALL QUIET
```

This command checks both copies of the database and compares them.
It checks the default icons and Default Tools that the databases use.
The last part of the report is a summary, for example:

```
Health check complete
  Errors:                2
  Warnings:              5
  Unverified findings:   1
  Informational findings:18

No configuration files modified.
```

The report uses four labels: `ERROR`, `WARNING`, `UNVERIFIED` and
`INFO`. A standard system can have warnings such as
`Default Tool: <unset>`. This warning is usually harmless.
See section 10 for common findings.

### 5.7 Make a backup before changing anything

Make backups before you change the configuration:

```
MakeDir Work:DefIconsBackup
DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-original.prefs
DefIconsCLI BACKUPICON TYPE=mod FILE=Work:DefIconsBackup/def_mod.info
```

The first DefIconsCLI command copies the recognition database.
The second command copies the default icon for one type.
See section 9 for backup and recovery instructions.

## 6. Temporary and permanent changes

### 6.1 ENV: and ENVARC:

AmigaOS keeps settings in two places:

- `ENVARC:` (environment archive) is a directory on the system disk.
  Its usual location is `SYS:Prefs/Env-Archive/`.
  It contains the permanent settings. They remain after a restart.
- `ENV:` contains the settings that the running system uses.
  Its usual location is `RAM:ENV` in the RAM Disk. When you switch
  off or restart the Amiga, the contents of the RAM Disk are lost.
  During startup, AmigaOS supplies the settings from `ENVARC:` again.

Preferences editors have two buttons for these operations:
- Use changes `ENV:` only. The change lasts until the next restart.
- Save changes `ENVARC:` and `ENV:`. The change remains after a restart.

For DefIcons the relevant files are:

- the active database, `ENV:DefIcons.prefs`;
- the saved database, `ENVARC:deficons.prefs`;
- the active default icons, `ENV:Sys/def_<type>.info`;
- the saved default icons, `ENVARC:Sys/def_<type>.info`.

In DefIconsCLI, active means the `ENV:` copies.
Persistent means the `ENVARC:` copies.

### 6.2 AmigaOS 3.2 on-demand environment

Older AmigaOS versions copied all of `ENVARC:` into `RAM:ENV`
during startup. The standard AmigaOS 3.2 Startup-Sequence links
`RAM:ENV` to `ENVARC:`. AmigaOS gets each file from the archive
only when a program requests it.

There can be fewer icons in `ENV:Sys` than in `ENVARC:Sys`.
AmigaOS loads the other icons when a program requests them.
DefIconsCLI supports this operation.

When DefIconsCLI reads a setting, AmigaOS can copy it into the RAM Disk.
This is normal. It is not a change to the configuration. Read-only
commands (`INFO`, `CHECK` and `TEST`) and `DRYRUN` previews
can have this effect. You can see more files in `ENV:` after these
commands. DefIconsCLI does not edit the persistent settings or the
existing active settings during a read-only operation.

DefIconsCLI does not change the Startup-Sequence or assigns.
You do not need to change them.

### 6.3 The modes: DRYRUN, APPLY, SAVE and OUTPUT

Use a mode keyword with an editing command. Specify only one mode.

- `DRYRUN`: Preview the change. The command checks the operation
  and reports the result. It does not write a new database or icon.
  It does not change the installed configuration. AmigaOS can copy
  saved settings into `ENV:` (see section 6.2). For most editing
  commands, `DRYRUN` is the default mode.
- `APPLY`: Change only the active copy in `ENV:`. The change lasts
  until the next restart. This is equivalent to Use in Preferences.
- `SAVE`: Change the persistent copy in `ENVARC:` first.
  Then change the active copy in `ENV:`. The change remains after a
  restart. This is equivalent to Save in Preferences.
- `OUTPUT=<file>`: Write the result to a new database file.
  Do not change the installed database. Only database editing commands
  accept this mode. Use it to test changes on a separate file.

Different commands have different mode rules. See section 8 for the
rules for each command. Sections 6.4 to 6.7 explain the main differences.

### 6.4 Which commands write immediately

Most editing commands preview the change if you do not specify
`APPLY` or `SAVE`. These commands are exceptions:

- `BACKUP` and `BACKUPICON`: Write the backup file immediately.
  They do not change the configuration.
- `RESTORE`: Writes immediately if you do not specify a mode.
  Without `DATABASE`, it replaces the persistent and active databases.
  With `DATABASE`, it writes only to the specified destination.
  This behaviour keeps compatibility with the earlier command.
  **CAUTION:** Use `RESTORE ... DRYRUN` first to preview the change.

### 6.5 What survives a restart

- `APPLY`: The change lasts until the next restart.
- `SAVE`: The change remains after a restart.
- `OUTPUT`: The file remains in its destination, unless the destination
  is temporary storage such as the RAM Disk. The file does not affect
  DefIcons unless you restore it.
- `DRYRUN`: No configuration change.

Tests on AmigaOS 3.2 confirmed this behaviour. After a restart,
`APPLY` changes were absent and `SAVE` changes were present.

### 6.6 Saving after temporary changes

`SAVE` has different effects for database commands and icon commands
if you made temporary changes with `APPLY` before.

For `IMPORT INI`, `DELETE`, `MOVE` and `RENAME`, `SAVE`
uses the current active database. It also makes earlier `APPLY`
database changes permanent. If the active and persistent databases
are different, DefIconsCLI gives a warning before it saves.
If you do not want to save earlier temporary changes, restart the
Amiga first or restore a backup.

For `SETICON`, `SETTOOL`, `SETTOOLTYPE`, `DELETETOOLTYPE`,
`CLONEICON` and `RESTOREICON`, `SAVE` uses the persistent
configuration to build the permanent icon. It does not copy an
unrelated earlier `APPLY` icon change into `ENVARC:`.

### 6.7 When APPLY is refused

`APPLY` makes a temporary change. In some system configurations,
DefIconsCLI cannot make a temporary change safely.
It refuses `APPLY` in these conditions:

- `ENV:DefIcons.prefs` and `ENVARC:deficons.prefs` refer to the same
  file. Use `DRYRUN` to examine the change, or edit an offline copy.
  Use `SAVE` only if you want a permanent change.
  **CAUTION:** Do not change system assigns to bypass this check.
- `DELETEICON ... APPLY` cannot remove an active icon if a dedicated
  icon for that type still exists in `ENVARC:Sys`. AmigaOS can load
  the icon from the archive again. Use `SAVE` to remove both icons.

### 6.8 Does Workbench notice the change?

A change to a file on disk does not necessarily change the running
system. DefIconsCLI does not use an official command to make DefIcons
reload its rules. After a change it reports:

```
Recognition engine activation: Not established
DefIcons may require restarting, or the Amiga may require rebooting.
```

This message does not mean that the command failed.
Tests on AmigaOS 3.2 with DefIcons 47.9 gave these results:

- The running DefIcons system used recognition changes from `APPLY`
  or `SAVE` immediately. A restart was not necessary.
- After an icon change, the open Workbench drawer displayed the new
  icon when the user selected Update from the Window menu.
- After a restart, the `SAVE` changes remained.
  The `APPLY` changes were absent.

Other systems can behave differently. If you cannot see a change:

1. Use `TEST` to see which type the running DefIcons system identifies.
2. Select Update from the Window menu in Workbench. Alternatively,
   close the drawer and open it again.
3. If you still cannot see the change, restart the Amiga. DefIcons
   and Workbench then use the saved configuration.

Only changes that you save with `SAVE` remain after a restart.

## 7. Practical examples

The first examples use read-only commands. Later examples show how
to change the recognition rules.

These examples use type names from a standard AmigaOS 3.2 system.
File names such as `Work:Music/Tune.mod` and `Work:Icons/MyWave.info`
are examples. Use files that exist on your system. Examples that delete
or move types use a test type named `dictest`.
Create this test type in example 7.12.

First, use `DRYRUN` in the editing examples.
Read the preview before you repeat a command with `APPLY` or `SAVE`.

### 7.1 List the recognised file types

Goal: see all types, or save their names to a file.

```
DefIconsCLI LIST
DefIconsCLI LIST FLAT >RAM:types.txt
```

Result: The screen shows the tree. The file `RAM:types.txt` contains
the list. The configuration does not change.

### 7.2 Examine the recognition rules of a type

Goal: understand why files are recognised as `mod`.

```
DefIconsCLI EXPORT INI TYPE=mod
```

Result: The output shows the rules (see section 5.3).
To save the rules, redirect the output to a file:

```
DefIconsCLI EXPORT INI TYPE=mod >RAM:mod.ini
```

### 7.3 Identify the type of a file

Goal: find out why `Tune.mod` opens in an unexpected program.

```
DefIconsCLI TEST Work:Music/Tune.mod
```

Result: The report shows the type and the Default Tool for the file.
If the type is correct but the program is incorrect, change the
Default Tool (example 7.6). If the type is incorrect, examine the
recognition rules (examples 7.12 to 7.14).

### 7.4 Check the configuration for problems

Goal: find missing icons, missing programs and damaged icons.

```
DefIconsCLI CHECK ALL QUIET
```

For more detail about one type:

```
DefIconsCLI CHECK TYPE=mod
```

The command does not change the configuration. See section 10 for
common findings.

### 7.5 Back up before making changes

Goal: Make backup copies before you change the configuration.

```
MakeDir Work:DefIconsBackup
DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-original.prefs
DefIconsCLI BACKUPICON TYPE=wav FILE=Work:DefIconsBackup/wav-icon.info
```

Result: The first backup contains the database. The second backup
contains the icon that `wav` uses. If `wav` inherits from `sound`,
the report identifies `sound` as the source. The backup contains
the `sound` icon.

Use a new file name for each backup. Do not use an existing file name.

### 7.6 Change the Default Tool for a type

Goal: Open `wav` files with a different player.
This example uses `Work:Audio/Player`.

Preview first:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player DRYRUN
```

If `wav` inherits the `sound` icon, the preview shows a new dedicated
icon, `def_wav.info`. The command does not change the `sound` icon
or other sound types.

Try the change for this session only:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player APPLY
```

Double-click a `wav` file in Workbench to test the change.
If the result is correct, make the change permanent:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player SAVE
```

If `wav` has a dedicated icon, add `REPLACE` to the command.
DefIconsCLI refuses the command without `REPLACE`, even in a
`DRYRUN` preview. This switch confirms that you want to change
the existing icon:

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player SAVE REPLACE
```

If DefIconsCLI cannot find the program, it gives a warning.
It still makes the change. To verify the result, enter
`DefIconsCLI INFO TYPE=wav`. To reverse the change, see example 7.9
or 7.18.

### 7.7 Add, change and remove Tool Types

Goal: add `PUBSCREEN=Workbench` to the `mod` default icon.

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench DRYRUN REPLACE
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench SAVE REPLACE
```

The `mod` type has a dedicated icon. Add `REPLACE`, also for the
`DRYRUN` preview. Without this switch, DefIconsCLI refuses the
preview. If you repeat the command with a different value, it
replaces the existing Tool Type. It does not add a second one.

To add a Tool Type without a value (a flag):

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET FLAG SAVE REPLACE
```

To disable a Tool Type without deleting it:
The icon stores the Tool Type in parentheses as `(QUIET)`.
Programs ignore a disabled Tool Type:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET DISABLE SAVE REPLACE
```

To enable the Tool Type again:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET ENABLE SAVE REPLACE
```

To delete the Tool Type:

```
DefIconsCLI DELETETOOLTYPE TYPE=mod KEY=QUIET SAVE REPLACE
```

Put quotation marks around values that contain spaces or `=`:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=OPTIONS VALUE="MODE = FAST" DRYRUN REPLACE
```

To verify the result, enter `DefIconsCLI INFO TYPE=mod`.
The report shows the application Tool Types.

### 7.8 Change the default icon picture

Goal: Use a different icon for `wav` files.
This example uses your prepared icon, `Work:Icons/MyWave.info`.

```
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info DRYRUN
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info SAVE
```

DefIconsCLI uses the picture from the supplied icon.
It keeps the Default Tool and Tool Types that `wav` uses.
To use the Default Tool and Tool Types from the supplied icon,
add `USESOURCE`.

If `wav` has a dedicated icon, first back it up (example 7.5).
Add `REPLACE` to the command.

If the new icon does not appear in an open drawer, select Update
from the Window menu.

### 7.9 Remove a default icon

Goal: Remove the dedicated `wav` icon. Files of type `wav`
can then inherit the `sound` icon again.

```
DefIconsCLI DELETEICON TYPE=wav DRYRUN
DefIconsCLI DELETEICON TYPE=wav SAVE
```

The preview identifies the icon that `wav` will inherit.
The command removes only the `def_wav.info` files.
It does not change the recognition rules.

**CAUTION:** There is no Undo operation.
Use `BACKUPICON` before you remove an icon that you may need again.

### 7.10 Give a type its own copy of an inherited icon

Goal: Give `wav` an exact copy of the icon that it inherits.
You can then change its dedicated icon.

```
DefIconsCLI CLONEICON TYPE=wav DRYRUN
DefIconsCLI CLONEICON TYPE=wav SAVE
```

The appearance does not change, but `wav` now has a dedicated
`def_wav.info`. This command never replaces an existing icon.

### 7.11 Make a temporary change, then decide

Goal: try a new Default Tool for this session only.

```
DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player APPLY
```

To keep the change after a restart, repeat the command with `SAVE`.
To remove the temporary change, restart the Amiga.

### 7.12 Add a new recognised file type

Goal: Make DefIcons identify files with names that end in `.dictest`.
This creates the test type for later examples.

Use a text editor to create the file `RAM:dictest.ini`.
For example, enter `Ed RAM:dictest.ini`. Put this text in the file:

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

Use `project` as the parent because the rule uses only the file name.
If you use `ascii` as the parent, DefIcons checks the rule only
for text files.

First preview the change. Then save it:

```
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini DRYRUN
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini SAVE
```

Without a position keyword, the new type becomes the last child
of its parent. To select a position, use `FIRST`, `LAST`,
`BEFORE=<type>` or `AFTER=<type>`. For example, to put `dictest`
before `key`, use this alternative to the preceding `SAVE` command:

```
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini BEFORE=key SAVE
```

DefIconsCLI refuses a second import of a type with the same name.
Use `REPLACE` to change its rules (example 7.13).
Use `MOVE` to change its position.

Verify it with a sample file:

```
Echo "test" >RAM:sample.dictest
DefIconsCLI TEST RAM:sample.dictest EXPECT dictest
```

The new type has no dedicated icon. Its files inherit the `project`
icon until you add a dedicated icon with `CLONEICON` or `SETICON`.
To remove the type, see example 7.15.

### 7.13 Edit the recognition rules of a type

Goal: change `dictest` to recognise `.dictest` and `.dict` files.

Export the type definition. Edit it in a text editor.
Then import it with `REPLACE`:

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

`REPLACE` changes only the recognition rules.
It keeps the type name, position, parent and children.
The `Parent=` line must match the existing parent.
To change the parent, use `MOVE`.

To reverse the change, import the earlier file with `REPLACE`.
Alternatively, restore a database backup.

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

When you move a type, all its children move with it.
This can change the files that DefIcons identifies as this type (see
section 4.3). It can also change the icon that the type inherits.
When you rename a type, its `def_` icon name does not change.
If you rename `dictest` to `dicttest`, the type no longer uses
`def_dictest.info`.

### 7.15 Remove a file type

Goal: remove the disposable type.

```
DefIconsCLI DELETE TYPE=dicttest DRYRUN
DefIconsCLI DELETE TYPE=dicttest SAVE
```

To delete a type that has children, add `RECURSIVE`.
This deletes the type and all its children. The preview lists all
the types that the command will delete:

```
DefIconsCLI DELETE TYPE=basic RECURSIVE DRYRUN
```

`DELETE` does not delete the `def_` icon for the type.
If you do not want the dedicated icon, use `DELETEICON` before
you delete the type.

**CAUTION:** Make a backup before you delete a type that AmigaOS
supplies.

### 7.16 Export and import the whole database

Goal: Keep a text copy of all recognition rules, or transfer the rules
to another Amiga with AmigaOS 3.2.

```
DefIconsCLI EXPORT INI >Work:DefIconsBackup/all-types.ini
```

On the other Amiga, preview and then replace its whole database:

```
DefIconsCLI IMPORT INI FILE=Work:DefIconsBackup/all-types.ini REPLACE DRYRUN
DefIconsCLI IMPORT INI FILE=Work:DefIconsBackup/all-types.ini REPLACE SAVE
```

You must specify `REPLACE` when you import a complete database.
The command replaces all types. Do not specify `FIRST`, `LAST`,
`BEFORE` or `AFTER` with it.

The INI file does not contain default icons. Copy the icons separately,
for example with `BACKUPICON` and `RESTOREICON`.

### 7.17 Experiment safely on a copy

Goal: try several changes without touching the installed database.

```
DefIconsCLI BACKUP FILE=RAM:copy.prefs
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini DATABASE=RAM:copy.prefs OUTPUT=RAM:step1.prefs
DefIconsCLI MOVE TYPE=dictest FIRST DATABASE=RAM:step1.prefs OUTPUT=RAM:step2.prefs
DefIconsCLI LIST DATABASE=RAM:step2.prefs
DefIconsCLI CHECK DATABASE=RAM:step2.prefs
```

Use `DATABASE=` to select the input file. Use `OUTPUT=` to specify
the new output file. Use a different, new file name for each output.

When the result is correct, make a backup of the installed database.
Then use `RESTORE` to install the result:

```
DefIconsCLI RESTORE FILE=RAM:step2.prefs DRYRUN
DefIconsCLI RESTORE FILE=RAM:step2.prefs SAVE
```

### 7.18 Restore earlier backups

Goal: return to the state saved in example 7.5.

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
If the type inherited its icon before, use `DELETEICON TYPE=wav SAVE`
instead. The type will then inherit its icon again.

## 8. Complete command reference

### 8.1 Reading command templates

The command syntax uses the same format as the built-in help:

- Enter `DefIconsCLI` followed by the command name, for example `LIST`.
- Enter words in capital letters as shown. The case does not matter.
- Replace `<name>` with a value, for example a type or a path.
- Square brackets `[ ]` show an optional item. Do not enter the brackets.
- A vertical bar `|` separates alternatives. Select one alternative.
- Braces `{ }` contain alternatives. You must select exactly one.

Enter keyword arguments in the form `KEYWORD=<value>`.
You can enter them in any order after the command name.
You can also use a space instead of `=`. For example,
`TYPE=mod` and `TYPE mod` have the same effect.

A switch is a single word that selects an option, for example
`SAVE` or `REPLACE`.

Quote any value that contains spaces:

```
DefIconsCLI BACKUP FILE="Work:Backup Files/DefIcons.prefs"
```

Specify each keyword only once. DefIconsCLI refuses keywords that
a command does not accept. It does not ignore them.

Quotation marks around `VERBOSE` are optional.
`LIST VERBOSE` and `LIST "VERBOSE"` have the same effect.
This is also true for `CHECK VERBOSE` and `CHECK "VERBOSE"`.
DefIconsCLI refuses `VERBOSE` and `QUIET` for commands that
do not accept them.

### 8.2 Options common to many commands

- `TYPE=<name>`: Specify a recognition type from `LIST`.
  The case does not matter. The maximum length is 255 characters.
- `DATABASE=<path>`: Select a database file instead of the installed
  database. `LIST`, `INFO`, `CHECK`, `EXPORT INI` and `BACKUP`
  accept it. `IMPORT INI`, `DELETE`, `MOVE` and `RENAME`
  accept it with `DRYRUN` or `OUTPUT`.
  For `RESTORE`, it specifies the destination file.
  Without `DATABASE`, the program uses the first database that it
  finds in this order:
  1. `ENV:DefIcons.prefs`
  2. `ENVARC:deficons.prefs`
  3. `SYS:Prefs/Env-Archive/deficons.prefs`
- `UNSAFE`: Skip the Workbench version check for this command only.
  All commands except `HELP` and `TEST` accept it.
  It does not skip other checks.
  **CAUTION:** It can cause a crash or reset on unsupported systems.

The maximum length of a file or path value is 511 characters.

See section 8.10 for return codes.

### 8.3 Help

#### HELP

Purpose: display the built-in command summary.

Syntax:

```
DefIconsCLI HELP
```

- Required arguments: none.
- Optional arguments: none. DefIconsCLI refuses additional words.
- Default behaviour: show one page at a time in a Shell window.
  Press Space or Return for the next page. Press Q or Ctrl-C to stop.
  If you redirect the output to a file, it contains the complete
  text without pauses or formatting codes.
- Changes data: no. `HELP` and the no-argument introduction do not
  read the database or check the Workbench version.

Example:

```
DefIconsCLI HELP >RAM:help.txt
```

Enter `DefIconsCLI` without a command to see a short introduction.

### 8.4 Inspect and diagnose

#### LIST

Purpose: show the recognised types.

Syntax:

```
DefIconsCLI LIST [FLAT|VERBOSE|ICONS|INHERITED] [DATABASE=<path>]
```

- Required arguments: none.
- Optional arguments: one display mode, and `DATABASE`.
- Default behaviour: show the type tree and the total number of types.
  Each child appears below and to the right of its parent.
- Display modes:
  - `FLAT`: List only the type names, one name on each line.
    There is no heading. You can redirect this list to a file.
  - `VERBOSE`: Also show each type's parent, generation (depth in
    the tree) and whether it has children.
  - `ICONS`: Show the default icon and Default Tool for each type
    in the persistent configuration (`ENVARC:Sys`). Show if the
    icon is dedicated or inherited.
  - `INHERITED`: List only types without a dedicated persistent icon.
- Changes data: no.

Examples:

```
DefIconsCLI LIST
DefIconsCLI LIST FLAT >RAM:types.txt
DefIconsCLI LIST VERBOSE
DefIconsCLI LIST ICONS DATABASE=RAM:copy.prefs
```

Notes: `ICONS` and `INHERITED` examine only persistent icons.
Use `INFO` to examine the active icon for a type.

Related: `INFO`, `CHECK`.

#### INFO

Purpose: Show the details of one type.

Syntax:

```
DefIconsCLI INFO TYPE=<name> [DATABASE=<path>]
```

- Required arguments: `TYPE`.
- Optional arguments: `DATABASE`.
- Default behaviour: show the type's parent, generation and children.
  Report the active (`ENV:Sys`) and persistent (`ENVARC:Sys`) icons
  separately. For each scope, the report shows:
  - Icon status: dedicated, inherited, generic default or missing.
  - Source type and file.
  - Icon type.
  - Default Tool.
  - Application Tool Types.
  The report does not include image data.
- Changes data: no.

Example:

```
DefIconsCLI INFO TYPE=wav
```

Related: `LIST`, `TEST`, `CHECK`.

#### TEST

Purpose: Ask the running DefIcons system to identify a file.

Syntax:

```
DefIconsCLI TEST <filename> [EXPECT <type>]
```

- Required arguments: the file name.
- Optional arguments: `EXPECT` followed by a type name.
  You can also use `EXPECT=<type>`.
- Default behaviour: identify the file with the running DefIcons
  system. Report its type, parent and whether it has its own
  `.info` file. Report the icon and Default Tool that Workbench
  would use. With `EXPECT`, the last line is `Result: PASS` or
  `Result: FAIL`.
- Changes data: no.
- Requirements: DefIcons must run. `TEST` uses only the active
  configuration. It does not accept `DATABASE` or `UNSAFE`.
- Return codes:
  - 0: identification successful (and a match if you use `EXPECT`).
  - 5: the type does not match, or the command could not get an icon.
  - 10: error.
  - 20: the running system has no necessary identification service.

Examples:

```
DefIconsCLI TEST Work:Music/Tune.mod
DefIconsCLI TEST "Work:My Files/Notes.txt" EXPECT ascii
```

Notes: `TEST` reports what the running DefIcons system does.
Use it to check if a change has an effect.
DefIconsCLI does not evaluate the recognition rules itself.

Related: `INFO`, `IMPORT INI`.

#### CHECK

Purpose: check one database, and the icons and programs it refers to.

Syntax:

```
DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]
```

- Required arguments: none.
- Optional arguments: `VERBOSE`, `TYPE` to check only one type,
  and `DATABASE`.
- Default behaviour: check the database structure and the tree of
  types. For each type, check its effective default icon, Tool Types
  and Default Tool. Show only problems, then a summary.
- `VERBOSE`: Also show successful checks.
- Changes data: no.
- Return codes: 0 for no findings, 5 for warnings or unverified items,
  10 for errors.

Examples:

```
DefIconsCLI CHECK
DefIconsCLI CHECK VERBOSE TYPE=mod
DefIconsCLI CHECK DATABASE=RAM:copy.prefs
```

Notes:

- The icon and Default Tool checks use the installed icons.
  This is also true if `DATABASE` specifies a different database.
- `CHECK` also gives a warning for recognition operands that exceed
  the editor compatibility safeguard.
- A Default Tool can contain only a name, for example `MultiView`.
  DefIconsCLI cannot locate this program without the Shell command
  path. It reports the program as unverified, not missing.

Related: `CHECK ALL`, `INFO`.

#### CHECK ALL

Purpose: check the complete installed configuration.

Syntax:

```
DefIconsCLI CHECK ALL [VERBOSE|QUIET]
```

- Required arguments: none.
- Optional arguments: `VERBOSE` for more detail, or `QUIET` for
  only problems and the summary.
- Default behaviour:
  - Read and check the active and persistent databases separately.
    Report if they are identical, equivalent, different or not
    comparable.
  - Check their default icons and Default Tools. Include icons that
    exist only in the current session.
  - Report remaining files from interrupted DefIconsCLI operations
    (section 9.6).
- Changes data: no. The command does not repair or delete anything.
- The command does not accept `TYPE` or `DATABASE`.
- Return codes: the same as `CHECK`. Return code 5 or 10 can mean
  that the check completed and found a problem. It does not
  necessarily mean that the command failed.

Example:

```
DefIconsCLI CHECK ALL QUIET
```

Notes: `CHECK ALL` does not look for unused `def_` icons that have
no type. It does not check icon pictures or start programs.

Related: `CHECK`, `BACKUP`.

### 8.5 Back up and restore the database

#### BACKUP

Purpose: save a copy of a recognition database.

Syntax:

```
DefIconsCLI BACKUP FILE=<backup-file> [DATABASE=<path>]
```

- Required arguments: `FILE`, the new backup file.
- Optional arguments: `DATABASE`, the database to copy.
  Without `DATABASE`, the command copies the first database that
  it finds in the usual order (normally `ENV:DefIcons.prefs`).
- Default behaviour: check the database, make an exact copy and
  compare the copy with the original.
- Changes data: only creates the backup file.
- Limits: maximum database size of 64 KB.
- Restrictions: select a new file name in a drawer that exists.
  The backup must not be in `ENV:`, in `ENVARC:` or at the system's
  own `deficons.prefs` location. This protects the installed database.

Examples:

```
DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-2026-12-04.prefs
DefIconsCLI BACKUP FILE=RAM:saved.prefs DATABASE=ENVARC:deficons.prefs
```

Related: `RESTORE`, `EXPORT INI`, `BACKUPICON`.

#### RESTORE

Purpose: Restore a database from a backup.

Syntax:

```
DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>] [DRYRUN|APPLY|SAVE]
```

- Required arguments: `FILE`, the backup to restore.
- Optional arguments: `DATABASE` and one mode.
- Default behaviour (no mode, no `DATABASE`):
  **Replace the persistent database, then replace the active database
  immediately.** This is not a preview.
- Modes without `DATABASE`:
  - `DRYRUN`: Check the backup and both destinations. Do not write
    the restored databases.
  - `APPLY`: Restore only the active database (`ENV:DefIcons.prefs`).
  - `SAVE`: Restore `ENVARC:deficons.prefs` first.
    Then restore `ENV:DefIcons.prefs`.
- With `DATABASE`: All modes use only this file as the destination.
  `DRYRUN` makes no configuration change.
  If the destination is the installed active database, DefIconsCLI
  uses the on-demand ENV: transaction procedure. It uses the
  standard file transaction procedure for a normal offline copy.
- Changes data: yes, except in `DRYRUN` mode.
- Safety: DefIconsCLI checks the backup before it writes.
  It writes each destination to a temporary file and checks the file.
  Then it puts the file in its final location.
  If the operation fails, it tries to restore the original file.
- Restrictions: The backup file and destination must be different files.

Examples:

```
DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs DRYRUN
DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs SAVE
DefIconsCLI RESTORE FILE=RAM:saved.prefs DATABASE=RAM:test.prefs
```

**CAUTION:** `RESTORE` intentionally replaces existing files.
Make a new `BACKUP` of the current database before you restore it
if you may need it again. `RESTORE` changes only the recognition
database. It does not change the default icons.

Related: `BACKUP`, `IMPORT INI`.

### 8.6 Import, export and edit recognition types

The four editing commands `IMPORT INI`, `DELETE`, `MOVE` and
`RENAME` use the same modes:

- No mode, or `DRYRUN`: Preview only. Without `DATABASE`, the
  command uses the active database for the preview.
- `OUTPUT=<file>`: Create a new database from the selected source.
  Do not change the installed database. Use a new output file name
  outside `ENV:` and `ENVARC:`.
- `APPLY`: Change the active database.
- `SAVE`: Change the persistent database, then the active database.
  See section 6.6.
- Use `DATABASE` with `DRYRUN` or `OUTPUT` only.
  Do not use it with `APPLY` or `SAVE`.

All four commands check the complete new database before writing it.
None of them changes a default icon. If the result is already present,
the command does not rewrite it.

#### EXPORT INI

Purpose: write recognition types as DefIcons INI text.

Syntax:

```
DefIconsCLI EXPORT INI [TYPE=<name>] [DATABASE=<path>]
```

- Required arguments: the word `INI`.
- Optional arguments: `TYPE` to export one type, and `DATABASE`.
- Default behaviour: write the complete database in its current
  order to the Shell window. Redirect the output with `>` to save it.
- Changes data: no.

Examples:

```
DefIconsCLI EXPORT INI >Work:DefIconsBackup/all-types.ini
DefIconsCLI EXPORT INI TYPE=mod >RAM:mod.ini
```

Notes: The export contains no headings or reports.
On the tested AmigaOS 3.2 Shell, `>` also captures error messages.
Use `*>` to redirect error messages to a separate file.
See section 8.10 for an example.
An export of one type contains its name, parent and rules.
It does not contain its children or icon.

The INI format in brief:

- `[DefIcons]` contains `Version=1` and one scope:
  - `Scope=Type`: one type.
  - `Scope=Database`: all types.
- `[Type]` contains `Name=` and `Parent=`.
  An empty `Parent=` identifies a top-level type.
  A complete database uses `Index=` to number each type.
- `[Rules]` contains `Rule1=`, `Rule2=` and other rules.
  The last rule is `END`.
- A line that starts with `;` or `#` is a comment.

The available rule actions are `NAMEPATTERN`, `MATCH`, `SEARCH`,
`SEARCHSKIPSPACES`, `FILESIZE`, `PROTECTION`, `ISASCII`,
`MACROCLASS`, `OR` and `END`.
Export existing types to see examples of these actions.

Related: `IMPORT INI`.

#### IMPORT INI

Purpose: Add a type, replace the rules of a type or replace the
complete database with data from an INI file.

Syntax:

```
DefIconsCLI IMPORT INI FILE=<ini-file> [DATABASE=<path>]
  [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

The syntax uses three lines. Enter the command on one line.

- Required arguments: the word `INI`, and `FILE`.
- Optional arguments: one position or `REPLACE`, `DATABASE`,
  and one mode.
- Default behaviour: preview (`DRYRUN`).
- For a `Scope=Type` file:
  - No position: Add the type as the last child of the parent
    specified in the file.
  - `FIRST` or `LAST`: Add the type as the first or last child.
  - `BEFORE=<type>` or `AFTER=<type>`: Put the type next to another
    child of the same parent. `AFTER` puts the type after all the
    children of the specified sibling.
  - `REPLACE`: Replace only the recognition rules of an existing
    type with the same name. Keep its spelling, position, parent
    and children. The parent in the file must match.
- For a `Scope=Database` file: Specify `REPLACE`. Do not specify
  a position. DefIconsCLI rebuilds the complete database from the file.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.
- Refused: a new type with an existing name (in any letter case),
  an unknown parent, an invalid file, or a position with `REPLACE`.
- Limits: maximum INI file size of 64 KB.

Examples:

```
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini DRYRUN
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini AFTER=iff SAVE
DefIconsCLI IMPORT INI FILE=RAM:dictest.ini REPLACE APPLY
DefIconsCLI IMPORT INI FILE=RAM:all-types.ini REPLACE DATABASE=RAM:copy.prefs OUTPUT=RAM:new.prefs
```

**CAUTION:** The position and parent of a type control which files
DefIcons checks against its rules (section 4.3). A correct rule
under an incorrect parent may never match.

Related: `EXPORT INI`, `DELETE`, `MOVE`.

#### DELETE

Purpose: remove a type, or a type and all its children.

Syntax:

```
DefIconsCLI DELETE TYPE=<name> [RECURSIVE] [DATABASE=<path>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`.
- Optional arguments: `RECURSIVE`, `DATABASE`, and one mode.
- Default behaviour: preview. If the type has children, the command
  requires `RECURSIVE`.
- `RECURSIVE`: Delete the type and all types below it.
  The preview lists all these types.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.
- Restrictions: You cannot delete the last type in the database.

Examples:

```
DefIconsCLI DELETE TYPE=dictest DRYRUN
DefIconsCLI DELETE TYPE=dictest SAVE
DefIconsCLI DELETE TYPE=basic RECURSIVE DATABASE=RAM:copy.prefs OUTPUT=RAM:nobasic.prefs
```

**CAUTION:** `DELETE` does not remove the `def_` icons of deleted types.
If you import a deleted type again without a position, it becomes
the last child of its parent. This can change which files it identifies.

Related: `DELETEICON`, `IMPORT INI`, `BACKUP`.

#### MOVE

Purpose: change a type's position or parent.

Syntax:

```
DefIconsCLI MOVE TYPE=<name> [PARENT=<parent>]
  [FIRST|LAST|BEFORE=<type>|AFTER=<type>] [DATABASE=<path>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`, and at least `PARENT` or a position.
- Optional arguments: `PARENT`, one position, `DATABASE`, and one mode.
- Default behaviour: preview.
  - With `PARENT` and no position, the type becomes the last child
    of the new parent.
  - With a position and no `PARENT`, the type stays under its parent.
- All children of the type move with it.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.
- Restrictions: You cannot move a type below its own children.
  You cannot move a type to the top level unless it is already a
  top-level type. You can change the order of top-level types.

Examples:

```
DefIconsCLI MOVE TYPE=dictest FIRST DRYRUN
DefIconsCLI MOVE TYPE=dictest PARENT=archive SAVE
DefIconsCLI MOVE TYPE=mod BEFORE=med DATABASE=RAM:copy.prefs OUTPUT=RAM:moved.prefs
```

**CAUTION:** A new position or parent can change the files that
the type identifies. It can also change the inherited icon and
Default Tool. DefIconsCLI reports this information.

Related: `RENAME`, `IMPORT INI`.

#### RENAME

Purpose: change a type's name.

Syntax:

```
DefIconsCLI RENAME TYPE=<name> NEWNAME=<new-name> [DATABASE=<path>]
  [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE` and `NEWNAME`.
- Optional arguments: `DATABASE` and one mode.
- Default behaviour: preview. The type keeps its recognition rules,
  position, parent and children.
- Valid names: Use only printable characters, with a maximum length
  of 255 characters. Do not use `/` or `:`. Do not use a name that
  belongs to another type, regardless of letter case.
  You can change only the letter case, for example `wav` to `WAV`.
- Changes data: only with `OUTPUT`, `APPLY` or `SAVE`.

Examples:

```
DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest DRYRUN
DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest SAVE
```

**CAUTION:** `RENAME` does not rename the `def_` icon.
The renamed type uses the icon with its new name, if it exists.
If it does not exist, the type inherits an icon from its parent.
Rename or create a dedicated icon if necessary.

Related: `MOVE`, `CLONEICON`, `SETICON`.

### 8.7 Manage default icons

These commands use `def_<type>.info` files in `ENV:Sys` and
`ENVARC:Sys`. `BACKUPICON` makes a copy and has no mode.
The other commands use these rules:

- No mode, or `DRYRUN`: Preview only.
- `APPLY`: Change only `ENV:Sys`. `SAVE`: Change `ENVARC:Sys`
  first, then `ENV:Sys`.
- These commands do not accept `DATABASE`. They use the installed
  database to find parent types for inheritance.
- Add `REPLACE` when you use `SETICON`, `SETTOOL`, `SETTOOLTYPE`
  or `DELETETOOLTYPE` on a type with an existing dedicated icon.
  This rule also applies to a `DRYRUN` preview.
  `RESTOREICON` can preview without `REPLACE`. Use `REPLACE` with
  `APPLY` or `SAVE` to replace an existing selected icon.
  `CLONEICON` never replaces an icon.
  `DELETEICON` does not accept `REPLACE`.
- If a type has no dedicated icon, the commands that install or edit
  icons can create one. Settings that an editing command does not
  change come from the inherited icon. The parent's icon does not
  change.
- DefIconsCLI refuses type names that contain `/`, `\`, `:`, `*`,
  `?` or `#`. These characters cannot form a safe icon file name.

#### CLONEICON

Purpose: Make an exact, dedicated copy of the icon that a type inherits.

Syntax:

```
DefIconsCLI CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`.
- Default behaviour: preview.
- Behaviour: Make a byte-for-byte copy of the nearest ancestor's icon,
  or of a generic icon (`def_project.info` or `def_tool.info`).
- Restrictions: DefIconsCLI refuses the operation if the type has
  a dedicated icon. It never replaces an existing icon.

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

- Required arguments: `TYPE` and `ICON`. Specify the full name of an
  existing `.info` file.
- Optional arguments: one mode, `REPLACE`, and `USESOURCE`.
- Default behaviour: preview. The new icon uses the normal and selected
  images and icon type from the supplied icon. This includes NewIcons
  and colour icon images. It keeps the existing Default Tool and
  Tool Types for the type.
- `USESOURCE`: Also use the Default Tool and Tool Types from the
  supplied icon.
- Requirements: `icon.library` V44 or later.

Examples:

```
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info DRYRUN
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info SAVE REPLACE
DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info SAVE USESOURCE
```

**CAUTION:** Make your own backup with `BACKUPICON` before you
replace a dedicated icon. DefIconsCLI also keeps a backup copy and
reports its location.

Related: `BACKUPICON`, `RESTOREICON`, `SETTOOL`.

#### DELETEICON

Purpose: Remove the dedicated icon of a type so that the type
inherits an icon again.

Syntax:

```
DefIconsCLI DELETEICON TYPE=<name> [DRYRUN|APPLY|SAVE]
```

- Required arguments: `TYPE`.
- Default behaviour: preview. The report identifies the icon that
  the type will inherit.
- `APPLY`: Remove only the active icon. DefIconsCLI refuses this mode
  if a persistent dedicated icon exists (section 6.7).
- `SAVE`: Remove the persistent and active dedicated icons.
- The command does not accept `REPLACE`.
- If the type has no dedicated icon, the report says that a change
  is not necessary.
- Changes data: yes, with `APPLY` or `SAVE`.
  The command does not change recognition rules.

Example:

```
DefIconsCLI DELETEICON TYPE=wav SAVE
```

**CAUTION:** There is no Undo operation. Use `BACKUPICON` first.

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
  - `SCOPE=ACTIVE`: Copy the icon for the current session.
  - `SCOPE=PERSISTENT`: Copy the icon from the permanent configuration.
  - `SCOPE=EFFECTIVE`: Use the active icon if it is available.
    Otherwise use the persistent icon. This is the default.
  - `REPLACE`: Permit replacement of an existing backup file.
- Default behaviour: Copy the icon immediately. If the type inherits
  the icon, the report identifies its source type.
- Changes data: only creates or replaces the backup file.

Examples:

```
DefIconsCLI BACKUPICON TYPE=mod FILE=Work:DefIconsBackup/def_mod.info
DefIconsCLI BACKUPICON TYPE=wav FILE=RAM:wav.info SCOPE=PERSISTENT
```

Related: `RESTOREICON`, `BACKUP`.

#### RESTOREICON

Purpose: Restore an icon backup as the dedicated icon for a type.

Syntax:

```
DefIconsCLI RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN|APPLY|SAVE]
  [REPLACE]
```

- Required arguments: `TYPE` and `FILE`.
- Default behaviour: preview. DefIconsCLI checks that the backup
  contains a valid icon.
- Behaviour: Install an exact byte-for-byte copy of the backup.
  This includes the picture, Default Tool, Tool Types and other
  icon settings.
- With `APPLY` or `SAVE`, specify `REPLACE` if the selected target
  has a dedicated icon. A `DRYRUN` preview does not need `REPLACE`.
  If you will use `REPLACE` to restore the icon, also include it
  in the preview.

Example:

```
DefIconsCLI RESTOREICON TYPE=mod FILE=Work:DefIconsBackup/def_mod.info SAVE REPLACE
```

Notes: The restored icon is always dedicated to the specified type.
This is also true if the backup contains an inherited icon.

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
- `TOOL=<path>`: Set the program that opens files of this type.
- `CLEAR`: Remove the Default Tool. Workbench then has no Default
  Tool to open these files when you double-click them.
- Default behaviour: preview. The command keeps all other icon data.
- If the program is missing, DefIconsCLI gives a warning.
  It does not stop the change.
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
  - `VALUE=<value>`: Set `KEY=value`. Replace the existing entry
    for that key if it exists.
  - `FLAG`: Set `KEY` without a value.
  - `DISABLE`: Put parentheses around an existing entry, for example
    `(KEY=value)`. Programs ignore the disabled entry.
  - `ENABLE`: Remove the parentheses.
- Default behaviour: preview. The command keeps other Tool Types,
  their order and all other icon data.
- Keys: The letter case does not matter. Use a maximum of 127
  printable characters. Do not use spaces, `=`, `(` or `)`.
- Values: Use a maximum of 1023 characters. Put quotation marks
  around values that contain spaces.
- Refused:
  - Keys `IM1` to `IM8` because they contain NewIcons image data.
  - `ENABLE` or `DISABLE` for a key that does not exist.
  - A key that occurs more than once in the icon.

Examples:

```
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench SAVE REPLACE
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET FLAG DRYRUN REPLACE
DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET DISABLE SAVE REPLACE
```

Notes: `REPLACE` permits replacement of the existing dedicated icon
file, not replacement of a Tool Type. Add it if the type has a
dedicated icon.

Related: `DELETETOOLTYPE`, `INFO`.

#### DELETETOOLTYPE

Purpose: remove one Tool Type.

Syntax:

```
DefIconsCLI DELETETOOLTYPE TYPE=<name> KEY=<key> [DRYRUN|APPLY|SAVE]
  [REPLACE]
```

- Required arguments: `TYPE` and `KEY`.
- Default behaviour: preview. The command removes the entry whether
  it is enabled or disabled. If the key is absent, the command makes
  no change and returns success.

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

DefIconsCLI sets the standard AmigaDOS return code.
Scripts can check this code with `If WARN` or `If ERROR`.

- 0: Successful operation, successful preview or no change necessary.
- 5 (WARN): The command completed but found a condition to report.
  For example, a `CHECK` warning, a `TEST` mismatch, an empty
  database or a successful change with a temporary file that remains.
- 10 (ERROR): Incorrect arguments, unsupported Workbench, file or
  data error, refused or failed change, or `CHECK` errors.
- 20 (FAIL): Not enough memory, or the running system does not
  supply the identification service for `TEST`.

DefIconsCLI sends messages to the Shell error output if AmigaOS
supplies it. On the tested AmigaOS 3.2 Shell, `>` captures both
normal output and messages. Use `*>` to send error messages to
a separate file and keep them out of the export file:

```
DefIconsCLI EXPORT INI >RAM:all.ini *>RAM:errors.txt
```

## 9. Safety, backups and recovery

### 9.1 Built-in protection

DefIconsCLI uses these safeguards to protect the configuration:

- Most editing commands preview changes by default.
  `RESTORE` is an exception (section 6.4).
- DefIconsCLI checks each database before use.
  It checks the complete new database before it writes the result.
- It writes new files with temporary names, reads them again and
  compares the data. Then it gives the files their final names.
- If a change fails, it tries to restore the original files.
  It reports the result.
- Do not use existing backup or output files, except with
  `BACKUPICON REPLACE`. DefIconsCLI refuses these output locations
  in `ENV:` or `ENVARC:`.
- Use `REPLACE` to replace a dedicated icon with `SETICON`,
  `SETTOOL`, `SETTOOLTYPE`, `DELETETOOLTYPE` or `RESTOREICON`.
  `CLONEICON` never replaces an icon.
  `DELETEICON` does not accept `REPLACE`.
  See section 8.7 for the rules for previews.

Tests verified these safeguards. But the safeguards cannot prevent
all data loss. For example, a power failure or file system fault
can occur during writing. **CAUTION:** Keep your own backups.

### 9.2 What to back up

Before you change the configuration, make these backups:

1. The recognition database:

   ```
   DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-original.prefs
   ```

2. The default icon of each type you intend to change:

   ```
   DefIconsCLI BACKUPICON TYPE=wav FILE=Work:DefIconsBackup/wav.info
   ```

3. If necessary, copy all saved default icons with the standard
   AmigaDOS `Copy` command:

   ```
   Copy ENVARC:Sys Work:DefIconsBackup/Sys ALL CLONE
   ```

Save backups on a disk other than the RAM Disk.
A restart of the Amiga removes the files in the RAM Disk.

### 9.3 Restoring

- Database: `RESTORE FILE=<backup> SAVE` (section 8.5).
- One icon: `RESTOREICON TYPE=<name> FILE=<backup> SAVE REPLACE`
  (section 8.7).
- A type that previously had no dedicated icon:
  `DELETEICON TYPE=<name> SAVE`, so that it inherits again.

Use `SAVE` for an explicit permanent restore.
After the restore, use `CHECK ALL` to verify the result.
Refresh the Workbench windows or restart the Amiga if necessary
(see section 6.8).

### 9.4 Operations that need extra care

- `RESTORE` without a mode writes immediately.
  It replaces both installed databases unless you specify a single
  destination with `DATABASE`.
- `IMPORT INI` with a complete database file and `REPLACE` replaces
  all types.
- `DELETE ... RECURSIVE` deletes a type and all types below it.
- `DELETEICON` deletes icon files. There is no Undo operation.
- `MOVE`, `RENAME` and `DELETE` of a parent can change the icons
  and Default Tools that its children inherit. They can also change
  which files DefIcons identifies. A moved or renamed type keeps its
  rules but can use a different icon.
- `SAVE` of a database change also makes earlier `APPLY` database
  changes permanent (section 6.6).

Always read the `DRYRUN` preview first.

### 9.5 Copies kept by icon commands

Before an icon command replaces a dedicated icon, DefIconsCLI makes
a copy of the original and checks the copy. If the command keeps the
copy, the report shows its location as `Active backup` or
`Persistent backup`. DefIconsCLI does not automatically remove these
copies. Use them for recovery, but also keep your own backups.

### 9.6 Recovery files after a failure

If an operation fails and DefIconsCLI cannot fully restore the original,
it stops with return code 10. It lists the recovery files that it keeps.
Database recovery file names start with `DBK`.
Icon transaction drawer names start with `DIC`.
These files and drawers are in the same directory as the target file.
For example:

```
ENVARC:Sys/DIC45ca000350063300
```

`CHECK ALL` reports these files as possible recovery artefacts.
Do not delete them until you verify the configuration with commands
such as `CHECK ALL` and `INFO`. If you cannot verify the configuration,
restore your own backup first.

A successful change can occasionally leave an empty temporary drawer.
It can be necessary to restart the Amiga before you can remove it.
DefIconsCLI reports return code 5. The change itself is complete.

### 9.7 Incompatible database files

DefIconsCLI refuses databases that it cannot fully interpret.
This reduces the risk of damage if the database comes from another
system. See section 10.4.

## 10. Troubleshooting

### 10.1 "Unsupported installed Workbench"

DefIconsCLI found a Workbench version below V47, or could not open
the required library. It refused the command before it read or
changed the configuration. Use AmigaOS 3.2 with Workbench V47.
Later versions pass the check, but tests have not verified them.
Do not use `UNSAFE` to skip the check on an older system.

### 10.2 The database cannot be found

Without `DATABASE`, DefIconsCLI looks for the database in this order:
1. `ENV:DefIcons.prefs`
2. `ENVARC:deficons.prefs`
3. `SYS:Prefs/Env-Archive/deficons.prefs`

If none of these files exists, the DefIcons preferences may have
no saved copy. Alternatively, the `ENV:` or `ENVARC:` assign may
be absent. To check the assigns, enter:

```
Assign
```

If you have a backup, restore it with `RESTORE ... SAVE`.
Commands that change the installed database need
`ENV:DefIcons.prefs` to exist.

### 10.3 A file is not recognised, or is recognised as the wrong type

1. Enter `DefIconsCLI TEST <file>` to see the current result.
2. Use `EXPORT INI TYPE=<type>` to examine the rules of the expected type.
3. Use `INFO` to check the parent type. DefIcons checks a child
   only if the parent's rules match. For example, DefIcons checks
   children of `ascii` only for text files.
4. Check the order of types and the more specific child types.
   An earlier sibling with a general rule can match first.
   A child type can also identify the file. For example, on
   a standard installation, DefIcons identifies a text file
   named `Readme` as `doc` (a child of `ascii`), not as `ascii`.
   Use `MOVE` to change the order if necessary.
5. Check for a separate `.info` file. A file with its own icon
   uses that icon, not a default icon. `TEST` reports this as
   `Real .info file: Yes`.

### 10.4 The database is reported as invalid or incompatible

DefIconsCLI supports the AmigaOS 3.2 database layout.
It can refuse a file from a different DefIcons version or operating
system. For example, the file can contain duplicate type names or
unsupported rule actions.
Even a structurally valid file can be incompatible with the
native Default Icons Preferences editor.

Do not use this file as the installed database.
Use a backup from your system. Alternatively, rebuild the
configuration with the Default Icons Preferences editor.

**CAUTION: AmigaOS 4.x databases and the AmigaOS 3.2 editor.**

A test report describes a Guru Meditation in the AmigaOS 3.2
Default Icons Preferences editor. The error occurred when the user
selected the `country` type from an AmigaOS 4.1 database.
Later controlled tests identified a problem in the Advanced Settings
view of the editor. Do not load an unfamiliar database into the
native editor only because DefIconsCLI can read its structure.

The `country` rule contains 42 raw data bytes.
These bytes become 132 characters when the editor shows escape
sequences. This expansion is a possible cause of the problem.
Tests have not identified the exact internal fault.

DefIconsCLI uses a conservative limit of 80 escaped characters for
each variable recognition operand when it makes an edited database.
This limit is not a general limit of the DefIcons database format.
`CHECK` can report an operand that exceeds the limit.

You can examine or export a structurally valid database without
changing it. You can use `DELETE` on a specific leaf type or
`IMPORT INI ... REPLACE` to correct an incompatible rule or type.
The complete new database must satisfy the safeguard.
It must not contain other incompatible records.

Make a separate backup. Use `CHECK DATABASE=<path>` to examine an
independent copy before you open it in the native editor.
For the test details and calculation of the limit, see sections 8.4
and 14.6 of the [DefIcons Technical Reference](DefIcons_Technical_Reference.md).

### 10.5 Changes disappear after a restart

`APPLY` changes the current session only. To make a permanent
change, repeat the command with `SAVE`.
Use `CHECK ALL` to compare the active and persistent databases.

### 10.6 A saved change does not appear in Workbench

The files can contain the new settings while Workbench still shows
older icons. Select Update from the Window menu in the drawer.
Alternatively, close the drawer and open it again.
Use `TEST` to verify the active recognition result.
If necessary, restart the Amiga. See section 6.8.

### 10.7 ENV: and ENVARC: show different contents

Different contents can be normal:

- The AmigaOS 3.2 on-demand environment can show only the icons that
  AmigaOS has loaded into `ENV:Sys` (section 6.2).
- `APPLY` deliberately changes the active copy until the next restart.

`INFO TYPE=<name>` shows the active and persistent copies.
`CHECK ALL` compares the two databases.
It lists icons that exist only in the current session.

### 10.8 A default icon is missing

`INFO` and `CHECK` report `MISSING` if none of these icons exists:
- The dedicated icon for the type.
- An icon for an ancestor of the type.
- The generic icons `def_project.info` and `def_tool.info`.

Restore a backup or install an icon with `SETICON`.

### 10.9 Common CHECK findings

- `Default Tool: <unset>; associated project files may not open`:
  Workbench has no Default Tool to open the files when you double-click
  them. Use `SETTOOL` if you want a Default Tool. On a standard
  installation, several types have no Default Tool.
- "Default Tool location could not be accessed":
  The volume is not available or the path is incorrect.
  The report identifies the path as unverified, not missing.
- "DiskObject contains malformed application ToolTypes":
  DefIconsCLI cannot safely interpret some Tool Types in the icon.
  Icon commands can refuse to change this icon.
  Use `INFO` to examine it. Alternatively, replace it with
  `SETICON ... USESOURCE` or `RESTOREICON`.
- "DefIconsCLI transaction directory": See section 9.6.

### 10.10 A command is refused

- "requires TYPE and its matching ICON or TOOL argument":
  Possible causes: A required argument is absent. You supplied two
  alternatives. You used a keyword that the command does not accept.
- "SETTOOL refused: Type 'wav' already has a dedicated icon. Specify
  REPLACE to modify the existing icon." (or the same message for
  another icon command):
  Repeat with `REPLACE` if you want to change the dedicated icon.
  For `SETICON`, `SETTOOL`, `SETTOOLTYPE` and `DELETETOOLTYPE`,
  also use `REPLACE` in a `DRYRUN` preview.
  The refused command did not change the icon.
  A `Reason:` line can repeat the cause.
- "RESTOREICON refused: ... Specify REPLACE to restore over the existing
  icon.":
  Add `REPLACE` if you want to replace the existing icon with the backup.
- "BACKUPICON refused: the backup destination already exists.":
  Use a new file name or add `REPLACE` to replace the backup.
  Version 1.0.0 then shows `Reason: A dedicated icon
  already exists.`. This message refers to the backup file, not
  the icon for the type.
- "A dedicated icon already exists":
  `CLONEICON` does not replace an existing icon.
- "The output file already exists" or "The backup file already exists":
  Use a new file name.
- "The backup destination is protected":
  Select a location outside `ENV:` and `ENVARC:`.
- "DATABASE cannot be combined with APPLY or SAVE":
  Use `OUTPUT` to write a separate file. Alternatively, omit
  `DATABASE` to change the installed database.
- "CHECK accepts VERBOSE, ...":
  Use a supported `CHECK` or `CHECK ALL` syntax.
- "TEST does not support UNSAFE.":
  Remove `UNSAFE`. In version 1.0.0, the same message occurs if you
  use `UNSAFE` with an unknown or incorrectly spelled command name.
  Check the spelling of the command.

### 10.11 Protected files and drawers

If a database or icon has write or delete protection, the change
can fail with a DOS error. A write-protected disk can also cause
this error. DefIconsCLI tries to restore the original.
Use `List` to check the protection bits. Use `Protect` to change
them only if the change is appropriate. Then try the operation again.

If a volume is not mounted, DefIconsCLI reports an error.
It does not open a "Please insert volume" requester.

## 11. Known limitations

The following apply to version 1.0.0.

Compatibility:

- AmigaOS 3.2 with Workbench V47 is the supported platform.
  Later Workbench versions pass the minimum-version check, but
  tests have not verified them. DefIconsCLI refuses operational
  commands on older Workbench versions. Tests with `UNSAFE`
  caused crashes and resets on older systems.
- The supported database layout is the AmigaOS 3.2 layout.
  DefIconsCLI can refuse databases from other systems.
  Structurally valid databases can also be unsafe to open in the
  native editor (section 10.4).
- Tests used examples of icons, file systems and configurations.
  Tests did not include all unusual handlers, link types or
  alternative assign configurations.

Behaviour:

- DefIconsCLI does not send a reload command to DefIcons or Workbench.
  Tests showed immediate changes, but other systems can behave
  differently (section 6.8).
- You cannot move a type to the top level if it is not already
  at the top level.
- If you rename, move or delete a type, its `def_` icon stays
  in its original location with its original name.
- `CLONEICON` copies the icon contents. It does not copy the file date,
  comment or protection bits.
- `SETICON` and `SETTOOL` save icons with `icon.library`.
  They keep the applicable icon settings, but the file bytes can
  be different. Use `RESTOREICON` to restore an exact copy.
- `LIST ICONS` and `LIST INHERITED` show only persistent icons.
- `CHECK` and `CHECK ALL` do not repair the configuration, delete
  recovery files, find unused icons or check icon pictures.
- `TEST` reports what the running DefIcons system does.
  DefIconsCLI does not evaluate recognition rules itself.
  The meaning of some uncommon rule settings is not fully known.
  DefIconsCLI keeps those rule settings exactly.
- DefIconsCLI cannot check Default Tools without a full path.
- DefIconsCLI cannot fully protect a change against a power failure
  or system failure.

Not yet verified for this release:

- Tests on an emulated Amiga checked Workbench window refresh
  and double-click launching after changes.
  Tests on real hardware did not repeat these checks.
- Tests of the final program did not verify script execution with
  `Execute` from a Shell with a very small stack.
  Tests verified direct Shell commands (section 2.2).

## 12. Glossary

- Active: Settings that the current session uses in `ENV:`.
  They do not remain after a restart unless you save them.
- APPLY: DefIconsCLI mode for changes to active settings only.
- Assign: A logical name for a directory, for example `ENV:` or `C:`.
- Child type: A type below another type in the DefIcons type tree.
- Dedicated icon: A default icon for one type, for example
  `def_wav.info` for `wav`.
- Default icon: An icon that DefIcons supplies for files without
  their own `.info` file.
- Default Tool: A program specified in a Project icon. This program
  opens the file when you double-click it.
- DefIcons: The AmigaOS program (`C:DefIcons`) that identifies files
  and supplies default icons.
- DRYRUN: DefIconsCLI mode that previews a change without making it.
- `ENV:`: The active environment directory, usually `RAM:ENV`.
- `ENVARC:`: The persistent environment directory, usually
  `SYS:Prefs/Env-Archive`.
- Inherited icon: An icon that a type uses from a parent or other
  ancestor because the type has no dedicated icon.
- INI file: A text file in the format that DefIconsCLI uses to export
  and import recognition types.
- Parent type: The type directly above another type in the type tree.
- Persistent: Settings in `ENVARC:` that remain after a restart.
- Project icon: An icon for a document or data file.
- Protection bits: File attributes for access, such as read, write,
  execute and delete. Use `List` to see them and `Protect` to change them.
- Recognition database: The DefIcons preference file that contains
  all types and their rules.
- Recognition rule: A test that identifies a file type. For example,
  a file name pattern or bytes at a specific position.
- Root type: A type at the top of the type tree, usually `project`.
- SAVE: DefIconsCLI mode that changes the persistent and active settings.
- Startup-Sequence: A script in `S:` that AmigaOS runs at startup.
- Tool icon: An icon for a program.
- Tool Types: Lines of text in an icon that give settings to a program.
- Type: A named file type in DefIcons, for example `ilbm` or `mod`.

## 13. Credits, licence and support

Copyright (c) 2026 Kerry Thompson.

Project website:

```
https://github.com/Kwezza/DefIconsCLI
```

Report problems on the project website. Include this information:
- DefIconsCLI version from `Version C:DefIconsCLI`.
- AmigaOS version.
- The exact command.
- The complete output.

DefIconsCLI uses the MIT License. The `LICENSE` file is supplied
with DefIconsCLI and is in the project repository.
The complete licence text follows:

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

DefIconsCLI is an independent utility. The distribution does not
include DefIcons, the Default Icons Preferences editor, Workbench
or AmigaOS.

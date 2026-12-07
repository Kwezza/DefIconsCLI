DefIconsCLI User Guide
======================

Version 1.0.0 for AmigaOS 3.2

By Kerry Thompson

This guide explains how to install DefIconsCLI and use it to manage the way
Workbench recognises and opens files. It includes examples for the most
common tasks.

If you need the complete command syntax, more detailed explanations of how
the program works or information about unusual configurations, see the full
reference manual at
github.com/Kwezza/DefIconsCLI/blob/main/docs/DefIconsCli_Manual.md

Contents
========

1.  Introduction
2.  System requirements
3.  Installation
4.  Understanding DefIcons
5.  Getting started
6.  Making changes safely
7.  Managing default icons
8.  Managing recognition rules and file types
9.  Backups and recovery
10. Command summary
11. Troubleshooting
12. Further information

1. Introduction
===============

DefIconsCLI is a Shell utility for managing the DefIcons configuration on
your Amiga.

DefIcons is the part of AmigaOS that helps Workbench recognise files that do
not have their own icons. It allows Workbench to display a suitable default
icon and open a file using the appropriate program when you double-click it.

AmigaOS already includes the Default Icons Preferences editor. DefIconsCLI
works alongside that editor and gives you another way to manage the same
configuration, directly from the Shell.

Why you might find it useful
----------------------------

You can use DefIconsCLI to:

- Find out why a file opens in the wrong program or displays the wrong icon.
- Choose which programs open particular types of files, such as pictures,
  music or documents.
- Give recognised file types their own icons without changing the icons used
  by other types.
- Add recognition rules for new file types or change existing rules.
- Check your DefIcons configuration for missing icons, missing programs and
  other problems.
- Back up, restore and share recognition rules and default icons.
- Try changes for the current session before deciding whether to keep them.
- Automate configuration changes from a script instead of making them
  individually in the Preferences editor.
- Include DefIcons configuration as part of a software installer. For
  example, an installer for a word processor could add recognition rules for
  its own document format, install a default icon and set the Default Tool
  so that documents open in the word processor when double-clicked in
  Workbench.

You do not need to understand the internal format of the DefIcons
preferences file to use the program.

2. System requirements
======================

DefIconsCLI requires:

- AmigaOS 3.2 with workbench.library V47.
- A Motorola 68000 processor or better.
- The standard AmigaOS libraries, including icon.library.

DefIcons itself must be installed and running if you want to identify files
or see the effects of your changes in Workbench.

The program has been tested on an emulated 68000 Amiga with 2 MB of Chip RAM
and 8 MB of Fast RAM. Earlier builds were also tested on a real Amiga 600
with a 68040 accelerator. It needs at least 300KB free to work.

Earlier versions of AmigaOS are not supported. Later Workbench versions pass
the version check but have not been verified.

See section 2 of the full reference manual for detailed compatibility and
testing information.

3. Installation
===============

DefIconsCLI is a single executable file. There is no installer to run, and
you do not need to change your Startup-Sequence or assigns.

You can keep the program in any directory, but copying it to C: lets you run
it from any Shell without typing the full path.

For example, if you have unpacked the program to the RAM Disk, open a Shell
and type:

    Copy RAM:DefIconsCLI C:

To run the program, type:

    DefIconsCLI

You should see a short introduction. To see the built-in command reference,
type:

    DefIconsCLI HELP

Press Space or Return to move through the help, or Q to stop.

If you prefer to keep the program in a separate drawer, you can run it using
its full path. For example:

    Work:Tools/DefIconsCLI LIST

The remaining examples assume DefIconsCLI is in C: or another directory on
your Shell command path. Command names and keywords are not case-sensitive.

To remove DefIconsCLI, delete the executable. Any configuration changes you
have made will remain in place.

4. Understanding DefIcons
=========================

Before making changes, it helps to understand the difference between
recognising a file and deciding how to display and open it.

Recognition rules
-----------------

DefIcons uses a database of file types and recognition rules to identify
files.

A rule might look at the file name, examine the contents of a file or check
whether it contains readable text. For example, a rule might recognise music
files ending in .mod.

Types are arranged in a family tree. A simplified example looks like this:

    project
      sound
        8svx
        mp3
        wav
      ascii
        c
        rexx

The types beneath sound are its child types. DefIcons only considers a child
type if its parent's rules match the file.

The order matters, too. Among types that share a parent, DefIcons tries the
rules from top to bottom and uses the first match. This means a broad rule
near the top of the list can prevent a more specific one from being reached.

Default icons
-------------

On the Amiga, a file's own icon is usually stored in a separate .info file.
If no such file exists, Workbench can use a default icon instead.

DefIcons default icons have names such as:

- def_wav.info for WAV files.
- def_mod.info for MOD music files.

Each default icon can contain its own picture, Default Tool and Tool Types.

The Default Tool is the program Workbench uses to open a Project icon. Tool
Types are settings passed to a program through its icon.

If a file type does not have a dedicated default icon, it can inherit one
from a parent type. For instance, a WAV file might use the default icon for
sound.

If you change the sound icon, every type that inherits that icon will be
affected. Give wav its own dedicated icon if you only want to change WAV
files.

Recognition rules and default icons are separate. Changing an icon does not
change which files DefIcons recognises. Changing the name or position of a
type does not rename or move its icon file.

Workbench uses a file's own .info file in preference to a default icon. To
see files without their own icons, select Show All Files in the Workbench
drawer.

5. Getting started
==================

The commands in this section only read information. They do not change your
configuration.

See the recognised file types
-----------------------------

    DefIconsCLI LIST

This displays the family tree of recognised types, with child types indented
beneath their parents.

For a plain list containing only the type names:

    DefIconsCLI LIST FLAT

To see which default icon and Default Tool each type uses in the saved
configuration:

    DefIconsCLI LIST ICONS

Look at a particular type
-------------------------

    DefIconsCLI INFO TYPE=mod

This shows where mod sits in the tree, which default icon it uses, its
Default Tool and its Tool Types.

The report shows the active and persistent settings separately.

If the icon is marked Own, the type has a dedicated icon. If it is marked
Inherited, the report tells you which type supplies the icon.

Use the name shown by LIST when selecting a type.

Find out how DefIcons recognises a file
---------------------------------------

Suppose a music file opens in a program you were not expecting:

    DefIconsCLI TEST Work:Music/Tune.mod

Replace the example path with a file on your Amiga.

The report shows the type identified by the running DefIcons system and the
icon and Default Tool that would be used. It also tells you if the file
already has its own .info file.

If the type is correct but the program is wrong, you probably need to change
the Default Tool. If the type is wrong, look at the recognition rules
instead.

To check whether a file is recognised as a particular type, add EXPECT:

    DefIconsCLI TEST Work:Music/Tune.mod EXPECT mod

This gives a PASS or FAIL result, which is particularly useful when testing
new rules or writing scripts.

Check the configuration
-----------------------

    DefIconsCLI CHECK ALL QUIET

This checks both the active and saved recognition databases, their default
icons and Default Tools. It also reports possible recovery files left behind
by interrupted operations.

For a closer look at a particular type:

    DefIconsCLI CHECK TYPE=mod

A warning does not always mean there is a problem to fix. For example, some
types on a standard AmigaOS installation do not have a Default Tool.

The check does not repair or delete anything. See section 11 for help with
common findings.

6. Making changes safely
========================

Temporary and permanent changes
-------------------------------

AmigaOS keeps its working settings in ENV: and its saved settings in
ENVARC:.

Think of the Use and Save buttons in an AmigaOS Preferences editor. Use
changes the current session, while Save also keeps the changes for the next
time you start the Amiga.

DefIconsCLI follows the same idea:

  Mode     What it does
  -------- -----------------------------------------------------------------------
  DRYRUN   Shows what would happen without changing the configuration.
  APPLY    Changes the current session only. The change is lost after a restart.
  SAVE     Changes the saved settings and the current session.

Most editing commands show a preview if you leave out the mode.

Important: RESTORE is an exception. It writes immediately unless you use
DRYRUN. BACKUP and BACKUPICON also create their backup files immediately.

Always make a backup and read the preview before making a change. See
section 9 for backup instructions.

A note about saving temporary changes
-------------------------------------

When you save a recognition database change, any earlier changes made to
that database with APPLY become permanent as well.

Icon commands work differently. They use the persistent icon configuration
when building a saved icon, so unrelated temporary icon changes are not
automatically saved.

Some system arrangements prevent a change from being safely made for the
current session only. If DefIconsCLI refuses an APPLY operation, read its
explanation and use SAVE only if you really want the change to be permanent.

Seeing your changes in Workbench
--------------------------------

On tested AmigaOS 3.2 systems, recognition changes took effect immediately,
although this is not guaranteed on every installation.

If you have a drawer open in Workbench, choose Update from the Window menu,
or close and reopen the drawer.

Use TEST to check how the running DefIcons system recognises a file. If
necessary, restart the Amiga to load the saved configuration. Remember that
changes made only with APPLY will be lost.

7. Managing default icons
=========================

The following examples use WAV files and paths to illustrate common tasks.
Choose a type and files that exist on your own Amiga.

Before you change an existing dedicated icon, back it up. If the active and
saved icons differ, back up both (see section 9).

For commands that change an existing dedicated icon, you normally need to
add REPLACE. This confirms that you intend to replace the icon file. For
SETICON, SETTOOL, SETTOOLTYPE and DELETETOOLTYPE, this also applies to
previews.

Open files with a different program
-----------------------------------

Suppose you want WAV files to open with a player called Work:Audio/Player.

First, use INFO to check which icon and Default Tool the wav type currently
uses:

    DefIconsCLI INFO TYPE=wav

If the type already has a dedicated icon in either the active or persistent
configuration, make a backup and add REPLACE to both of the following
commands.

Preview the change:

    DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player DRYRUN

Try it for the current session:

    DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player APPLY

Open a WAV file from Workbench to try the change.

If wav inherited its icon before, DefIconsCLI creates a dedicated icon for
it rather than changing the parent icon. Other sound file types are not
affected.

If you are happy with the result, preview and save the permanent change:

    DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player DRYRUN REPLACE
    DefIconsCLI SETTOOL TYPE=wav TOOL=Work:Audio/Player SAVE REPLACE

You can use CLEAR instead of TOOL=<path> to remove the Default Tool. Be
aware that Workbench will then have no Default Tool to open files using that
default icon.

Give a file type a different icon
---------------------------------

To use your own icon for WAV files, prepare an existing icon file, for
example Work:Icons/MyWave.info.

If there is already a dedicated WAV icon in either configuration, back it up
and add REPLACE to both commands below.

Preview and save:

    DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info DRYRUN
    DefIconsCLI SETICON TYPE=wav ICON=Work:Icons/MyWave.info SAVE

DefIconsCLI uses the picture (including the normal and selected images) and
icon type from the supplied icon, while keeping the Default Tool and Tool
Types that the type already uses.

Add USESOURCE if you also want to take the Default Tool and Tool Types from
your supplied icon.

Give a type its own copy of an inherited icon
---------------------------------------------

If a type inherits its icon, you can give it an exact copy of that icon
before making your own changes:

    DefIconsCLI CLONEICON TYPE=wav DRYRUN
    DefIconsCLI CLONEICON TYPE=wav SAVE

The icon should look the same, but WAV files now have their own dedicated
default icon.

CLONEICON refuses to replace an existing dedicated icon in either
configuration.

Add or change Tool Types
------------------------

For example, add the Tool Type PUBSCREEN=Workbench to the dedicated MOD
icon:

    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench DRYRUN REPLACE
    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=PUBSCREEN VALUE=Workbench SAVE REPLACE

You can change the value later by repeating the command with a new value.

To add a Tool Type without a value, use FLAG:

    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET FLAG DRYRUN REPLACE
    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET FLAG SAVE REPLACE

To disable it without removing it, use DISABLE. To turn it back on, use
ENABLE:

    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET DISABLE DRYRUN REPLACE
    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET DISABLE SAVE REPLACE
    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET ENABLE DRYRUN REPLACE
    DefIconsCLI SETTOOLTYPE TYPE=mod KEY=QUIET ENABLE SAVE REPLACE

To remove the Tool Type:

    DefIconsCLI DELETETOOLTYPE TYPE=mod KEY=QUIET DRYRUN REPLACE
    DefIconsCLI DELETETOOLTYPE TYPE=mod KEY=QUIET SAVE REPLACE

Preview each change first, particularly when changing a Tool Type you are
unfamiliar with. Quote values that contain spaces or an equals sign.

Use DefIconsCLI INFO TYPE=mod to check the result.

Remove a dedicated default icon
-------------------------------

If you want WAV files to use their inherited icon again, back up the
dedicated icon first. There is no undo.

    DefIconsCLI DELETEICON TYPE=wav DRYRUN
    DefIconsCLI DELETEICON TYPE=wav SAVE

The preview shows which icon the type will inherit afterwards. The
recognition rules are not changed.

DELETEICON ... APPLY cannot remove an active icon when a persistent
dedicated icon still exists. AmigaOS could load it from the archive again.

8. Managing recognition rules and file types
============================================

You can also use DefIconsCLI to change the recognition database itself. Make
a database backup before following any of these examples.

See the rules for an existing type
----------------------------------

    DefIconsCLI EXPORT INI TYPE=mod

This displays a readable text version of the type, including its parent and
recognition rules. You can save the definition by redirecting the output to
a file:

    DefIconsCLI EXPORT INI TYPE=mod >RAM:mod.ini

This is a useful way to learn how existing rules work before creating your
own.

Add a new type
--------------

As an example, let's teach DefIcons to recognise files ending in .dictest.
Use a new type name that does not already exist on your Amiga.

Create a text file called RAM:dictest.ini with an editor, such as Ed, and
enter:

    [DefIcons]
    Version=1
    Scope=Type

    [Type]
    Name=dictest
    Parent=project

    [Rules]
    Rule1=NAMEPATTERN,"#?.dictest"
    Rule2=END

The recognition rule matches a file name ending in .dictest.

The type sits under project. Placing it under ascii would restrict it to
files already recognised as text.

Check the hierarchy with LIST. Assuming ascii is a child of project on your
installation, import the new type before ascii so the general text rule does
not recognise the example file first:

    DefIconsCLI IMPORT INI FILE=RAM:dictest.ini BEFORE=ascii DRYRUN
    DefIconsCLI IMPORT INI FILE=RAM:dictest.ini BEFORE=ascii SAVE

Without a position, a new type is added as the last child of its parent. You
can choose its position using FIRST, LAST, BEFORE=<type> or AFTER=<type>.

Now create a sample file and test it:

    Echo "test" >RAM:sample.dictest
    DefIconsCLI TEST RAM:sample.dictest EXPECT dictest

The new type inherits the project icon until you give it a dedicated icon.

This type of INI file is also useful to software authors. For example, a
word processor installer could import a definition for its document format,
use SETICON to install its default icon and use SETTOOL to associate the
installed program with the new type.

An installer should preserve the user's existing configuration, back up
anything it replaces and check the result of each command before proceeding.
See the full reference manual for details of return codes and scripting.

Change an existing recognition rule
-----------------------------------

Export the definition of the type you created above:

    DefIconsCLI EXPORT INI TYPE=dictest >RAM:dictest.ini
    Ed RAM:dictest.ini

To recognise files ending in either .dictest or .dict, change the first rule
to:

    Rule1=NAMEPATTERN,"#?.(dictest|dict)"

Preview and import the updated definition:

    DefIconsCLI IMPORT INI FILE=RAM:dictest.ini REPLACE DRYRUN
    DefIconsCLI IMPORT INI FILE=RAM:dictest.ini REPLACE SAVE

REPLACE changes the rules but keeps the type's name, parent, position and
children. Use MOVE if you need to change the parent or position.

Move or rename a type
---------------------

To move the example type to the start of its parent's list:

    DefIconsCLI MOVE TYPE=dictest FIRST DRYRUN
    DefIconsCLI MOVE TYPE=dictest FIRST SAVE

To rename it:

    DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest DRYRUN
    DefIconsCLI RENAME TYPE=dictest NEWNAME=dicttest SAVE

Moving a type also moves its children and may change which files DefIcons
recognises. It may also change the icon it inherits.

Renaming a type does not rename its dedicated default icon. If the type has
one, you will need to manage that icon separately.

Delete a type
-------------

You can now remove the example type:

    DefIconsCLI DELETE TYPE=dicttest DRYRUN
    DefIconsCLI DELETE TYPE=dicttest SAVE

If a type has children, you must use RECURSIVE to remove the type and all
its descendants. The preview lists every type that would be deleted.

Deleting a type does not remove its default icon. If you no longer need a
dedicated icon, remove it with DELETEICON before deleting the type.

Share recognition rules with another Amiga
------------------------------------------

You can export the whole database:

    DefIconsCLI EXPORT INI >Work:DefIconsBackup/all-types.ini

On another Amiga running AmigaOS 3.2, back up its database, then preview and
import the file:

    DefIconsCLI IMPORT INI FILE=Work:DefIconsBackup/all-types.ini REPLACE DRYRUN
    DefIconsCLI IMPORT INI FILE=Work:DefIconsBackup/all-types.ini REPLACE SAVE

This replaces the entire recognition database. Default icons are not
included in the export and must be copied separately.

If you want to experiment with a database without changing the installed
configuration, use DATABASE to select a source copy and OUTPUT to create a
new database file. See the full reference manual for examples.

9. Backups and recovery
=======================

Make a backup
-------------

Create a backup directory on your hard disk or other permanent storage:

    MakeDir Work:DefIconsBackup

Back up the recognition database:

    DefIconsCLI BACKUP FILE=Work:DefIconsBackup/DefIcons-original.prefs

Back up the default icon used by a type:

    DefIconsCLI BACKUPICON TYPE=wav FILE=Work:DefIconsBackup/wav-original.info

Keep track of whether the type originally had its own dedicated icon or
inherited an icon from another type.

If the active and saved configurations differ, use
DATABASE=ENV:DefIcons.prefs and DATABASE=ENVARC:deficons.prefs with BACKUP
to keep separate copies. For icons, use SCOPE=ACTIVE and SCOPE=PERSISTENT
with BACKUPICON.

Choose new backup file names for each operation. Do not rely on backups
stored in the RAM Disk, as they will be lost when you restart the Amiga.

Restore a database
------------------

To restore a backup to the active and saved configuration:

    DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs DRYRUN
    DefIconsCLI RESTORE FILE=Work:DefIconsBackup/DefIcons-original.prefs SAVE

This restores the recognition database, not the default icons.

Use APPLY instead of SAVE to restore only the active database.

Restore an icon
---------------

To restore an earlier dedicated WAV icon:

    DefIconsCLI RESTOREICON TYPE=wav FILE=Work:DefIconsBackup/wav-original.info DRYRUN REPLACE
    DefIconsCLI RESTOREICON TYPE=wav FILE=Work:DefIconsBackup/wav-original.info SAVE REPLACE

If the type originally inherited its icon in both configurations, use
DELETEICON ... SAVE instead to remove the dedicated icon and return it to
inheritance.

If you had separate active and saved database backups before a change,
restore the saved database first using SAVE, then restore the active
database using APPLY. Icon inheritance can also differ between the two
configurations; see the recovery examples in the full manual before
restoring such a setup.

After restoring, run CHECK ALL and check the result in Workbench.

DefIconsCLI includes safeguards against interrupted or failed changes, but
these cannot protect against everything, such as a power cut during a write.
Keep your own backups.

10. Command summary
===================

  Command          Purpose
  ---------------- -----------------------------------------------------------------------
  HELP             Display the built-in command reference.
  LIST             List recognised file types, with several display options.
  INFO             Show information about a particular type and its icons.
  TEST             Ask the running DefIcons system to identify a file.
  CHECK            Check a recognition database and the icons and Default Tools it uses.
  CHECK ALL        Check the active and saved configuration together.
  BACKUP           Save an exact copy of a recognition database.
  RESTORE          Restore a recognition database backup.
  EXPORT INI       Export recognition rules as text.
  IMPORT INI       Add a type, replace its rules or replace the whole database.
  DELETE           Remove a recognition type, optionally with its children.
  MOVE             Change a type's parent or position.
  RENAME           Change a type's name.
  CLONEICON        Give a type its own copy of an inherited icon.
  SETICON          Change a type's default icon picture, with options for its settings.
  DELETEICON       Remove a dedicated default icon.
  BACKUPICON       Back up the icon used by a type.
  RESTOREICON      Restore a backup as a dedicated default icon.
  SETTOOL          Set or clear the Default Tool.
  SETTOOLTYPE      Add, change, enable or disable a Tool Type.
  DELETETOOLTYPE   Remove a Tool Type.

For full syntax and options, see the Command List or use DefIconsCLI HELP.

11. Troubleshooting
===================

A file opens in the wrong program
---------------------------------

Use TEST to find out how the file is recognised and which Default Tool it
uses. If the type is correct, use SETTOOL to change the Default Tool.

If the file has its own .info file, its own icon takes precedence over the
default icon.

A file is recognised as the wrong type
--------------------------------------

Check the recognition rules using EXPORT INI TYPE=<name>. Check the type's
parent and its position in the tree with INFO and LIST.

An earlier type with a broader recognition rule may match the file first.
Adjust the position with MOVE if necessary.

A change disappears after restarting
------------------------------------

Changes made with APPLY last only for the current session. Use SAVE to make
a change permanent, adding REPLACE where required.

A saved change does not appear in Workbench
-------------------------------------------

Choose Update from the Window menu or reopen the drawer. Use TEST to see
what the running DefIcons system reports.

If necessary, restart the Amiga.

There are fewer icons in ENV: than ENVARC:
------------------------------------------

This can be normal on a standard AmigaOS 3.2 installation. AmigaOS loads
archived files into the RAM Disk as they are needed.

Even a read-only DefIconsCLI command can cause AmigaOS to load an existing
saved icon into ENV:. This does not mean DefIconsCLI has edited your
settings.

You do not need to copy all the saved icons into ENV: or change your
Startup-Sequence.

An icon command asks for REPLACE
--------------------------------

The type already has a dedicated icon in the scope being changed. Check the
type with INFO and make a backup before repeating the command with REPLACE.

CLONEICON and DELETEICON do not accept REPLACE.

CHECK reports a missing icon or Default Tool
--------------------------------------------

A missing default icon may need to be restored or installed using SETICON.

If the Default Tool is unset, files using that default icon may not open
when double-clicked. This may be intentional. Use SETTOOL if you want to
associate a program with the type.

If the report cannot verify the location of a Default Tool, check the path
and whether the relevant volume is available. An unverified result is not
necessarily a missing program.

The database is invalid or incompatible
---------------------------------------

Do not attempt to use a database from another operating system or DefIcons
version simply because its format appears similar.

In particular, AmigaOS 4 databases can cause problems in the AmigaOS 3.2
Default Icons Preferences editor. Use a compatible backup and read the full
reference manual for more information.

Unsupported Workbench version
-----------------------------

DefIconsCLI requires Workbench V47. Do not bypass the version check on an
older system with the UNSAFE switch. Doing so has caused crashes or resets
during testing.

12. Further information
=======================

The following documents are available from the DefIconsCLI project website:

- Full reference manual: detailed command syntax, worked examples, safety
  information, compatibility testing and known limitations.
- Command List: a compact reference to all supported commands and options.
- DefIcons Technical Reference: an independent technical resource covering
  the recognition database format, default icons and AmigaOS behaviour.

If you are reading a copy of this guide on your Amiga, these documents are
also available online in the project's docs directory.

If you find a problem, please report it through the project website. Include
your AmigaOS version, the exact command you typed, the full output and the
DefIconsCLI version shown by:

    Version C:DefIconsCLI

DefIconsCLI is released under the MIT License. See the supplied licence file
for details.

Copyright (c) 2026 Kerry Thompson.

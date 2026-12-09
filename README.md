# DefIconsCLI

DefIconsCLI is an Amiga Shell utility that complements the Default Icons Preferences editor in AmigaOS 3.2.

It lets you manage the DefIcons recognition database from the Shell. You can import new file types, update recognition rules, and move, rename or delete existing types. You can also install, clone or remove default icons and change the program that opens a file by setting its Default Tool.

I originally built DefIconsCLI to make it easier to add new recognition types from scripts. It now supports all of the following.

- Listing all recognition types and showing how they’re organised.
- Testing a file to see which type, default icon and Default Tool DefIcons selects.
- Importing and exporting individual recognition types or the entire database in INI format.
- Updating recognition rules and moving, renaming or deleting existing types.
- Installing, cloning and removing default icons.
- Setting or clearing an icon’s Default Tool and editing its Tool Types.
- Checking the configuration for problems such as missing icons or Default Tools that point to missing programs.
- Backing up and restoring the recognition database and individual default icons.
- Previewing changes, applying them for the current session or saving them across restarts.

## Commands at a glance

### See what DefIcons is doing

- `LIST` shows all recognition types as a tree. Use `LIST FLAT` for one name per line or `LIST VERBOSE` for more detail about the hierarchy.
- `LIST ICONS` shows the saved default icon and Default Tool each type uses. `LIST INHERITED` shows which types get their icons from another type.
- `INFO` takes a closer look at one type, including where it sits in the tree and which icon, Default Tool and Tool Types it uses.
- `TEST` tries a file against the running DefIcons setup and shows what it recognises the file as.
- `CHECK` looks for problems such as missing icons or programs. `CHECK ALL` checks both the active and saved setups and reports differences.

### Edit recognition types

- `EXPORT INI` exports one type or the whole database as editable text.
- `IMPORT INI` adds a new type, updates an existing type's rules or imports a complete database.
- `MOVE` changes where a type and its children sit in the tree.
- `RENAME` gives a recognition type a new name.
- `DELETE` removes a recognition type. Add `RECURSIVE` to remove its children too.

### Manage default icons

- `CLONEICON` gives a type its own copy of the default icon it inherits.
- `SETICON` installs artwork from an existing `.info` file as a type's default icon.
- `DELETEICON` removes a type's dedicated default icon so it can fall back to an inherited one.
- `SETTOOL` sets or clears the Default Tool, which is the program Workbench uses to open the file.
- `SETTOOLTYPE` adds, edits, enables or disables an icon's Tool Types. `DELETETOOLTYPE` removes an entry.

### Back up and restore

- `BACKUP` and `RESTORE` back up and restore the recognition database.
- `BACKUPICON` and `RESTOREICON` do the same for an individual default icon, including its artwork and settings.

Many editing commands let you preview a change with `DRYRUN`, try it for the current session with `APPLY`, or keep it across restarts with `SAVE`. Run `DefIconsCLI HELP` for the syntax and options, or see the [full Command List](docs/CommandList.md).

## AI Usage

DefIconsCLI was created and documented with AI assistance.

## License

DefIconsCLI is licensed under the [MIT License](LICENSE).

## Documentation

- [User Manual](https://github.com/Kwezza/DefIconsCLI/blob/main/docs/DefIconsCli_Manual.md): start here for installation, supported systems, step-by-step examples, the complete command reference, safety and troubleshooting.
- [Command List](https://github.com/Kwezza/DefIconsCLI/blob/main/docs/CommandList.md): compact syntax and mode reference for experienced users and script authors.
- [DefIcons Technical Reference](https://github.com/Kwezza/DefIconsCLI/blob/main/docs/DefIcons_Technical_Reference.md): reverse-engineered database format, recognition, icon and runtime behaviour.

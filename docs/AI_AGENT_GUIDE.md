# DefIconsCLI AI agent guide

This guide is for an agent that has DefIconsCLI and an existing, offline
DefIcons preferences database but has not read the C implementation. The
authoritative byte-level format is
`DEFICONS_INI_SPECIFICATION.md`.

## Safety boundary

- Workbench `workbench.library` V47 or newer is required. `UNSAFE` is a
  deliberate crash-risk override, not a compatibility mode.
- `IMPORT INI`, `REPLACE`, and `DELETE` retain separately named, create-only
  offline OUTPUT. Omitting an output mode now means DRYRUN.
- Direct database APPLY/SAVE are available for IMPORT/DELETE, but are explicit
  installed-preference mutations. Use BACKUP first when an installed database
  recovery copy is required.
- Do not modify startup files or installed icons as part of recognition
  database editing. A successful preference write does not prove runtime
  activation.
- `CLONEICON`, `SETICON`, and `SETTOOL` default to `DRYRUN`. `APPLY` and
  `SAVE` are the explicit mutation modes.
- A structurally valid recognition definition is not proof that it classifies
  the intended files correctly. Recognition behavior must be tested with
  representative real files.

## Supported recognition format

Single-definition files use:

```ini
[DefIcons]
Version=1
Scope=Type

[Type]
Name=flac
Parent=sound

[Rules]
Rule1=MATCH,0,4,664C6143
Rule2=OR
Rule3=NAMEPATTERN,"#?.flac"
Rule4=END
```

`Parent=` denotes a root. Rule numbers start at 1 and are contiguous. `END`
must be last. The currently representable opcodes are:

| Action | INI form | Bounds or encoding |
|---|---|---|
| `MATCH` | `MATCH,<offset>,<length>,<hex>` | offset 0..65535; length -128..127; hex has `abs(length)` bytes |
| `SEARCH` | `SEARCH,<length>,<hex>` | length -128..127; exact byte count |
| `SEARCHSKIPSPACES` | `SEARCHSKIPSPACES,<length>,<hex>` | length -128..127; exact byte count |
| `FILESIZE` | `FILESIZE,<value>` | raw unsigned 32-bit operand |
| `NAMEPATTERN` | `NAMEPATTERN,"<pattern>"` | quoted byte string plus reconstructed NUL |
| `PROTECTION` | `PROTECTION,<mask>,<value>` | unsigned 32-bit values |
| `OR` | `OR` | cannot lead, repeat, or immediately precede `END` |
| `ISASCII` | `ISASCII` | no operand |
| `MACROCLASS` | `MACROCLASS` | no operand |
| `END` | `END` | final action |

Use hex for binary operands. Exact negative length signs are preserved.
Quoted strings use `\\`, `\"`, and `\xHH`; embedded NUL is not permitted in a
filename pattern. See the specification before inventing a new operand.

## Practical inspection and import workflow

1. Inspect the existing hierarchy:

   ```text
   DefIconsCLI LIST VERBOSE DATABASE=RAM:DefIconsSetting
   ```

2. Inspect one existing recognition definition:

   ```text
   DefIconsCLI EXPORT INI TYPE=mp3 DATABASE=RAM:DefIconsSetting >RAM:mp3.ini
   ```

   A parent name is emitted, not an index. Recognition actions include an
   explicit final `END`.

3. Inspect a candidate file:

   ```text
   List RAM:sample.flac ALL
   Hex RAM:sample.flac
   ```

   Confirm the candidate signature, offset, file size, or AmigaDOS filename
   pattern before writing a rule. Do not infer recognition semantics only from
   the file extension.

4. Create a definition:

   ```ini
   [DefIcons]
   Version=1
   Scope=Type

   [Type]
   Name=flac
   Parent=sound

   [Rules]
   Rule1=MATCH,0,4,664C6143
   Rule2=OR
   Rule3=NAMEPATTERN,"#?.flac"
   Rule4=END
   ```

5. Import it into a disposable output:

   ```text
   DefIconsCLI IMPORT INI FILE=RAM:flac.ini DATABASE=RAM:DefIconsSetting OUTPUT=RAM:new-deficons.prefs
   ```

   Add `FIRST`, `LAST`, `BEFORE=<type>`, or `AFTER=<type>` to control sibling
   precedence. Use `REPLACE` instead of a positioning option to substitute an
   existing definition without moving it.

6. Inspect the resulting definition:

   ```text
   DefIconsCLI EXPORT INI TYPE=flac DATABASE=RAM:new-deficons.prefs
   DefIconsCLI LIST VERBOSE DATABASE=RAM:new-deficons.prefs
   ```

7. Validate the resulting database and environment:

   ```text
   DefIconsCLI CHECK DATABASE=RAM:new-deficons.prefs
   ```

   `CHECK` also inspects persistent icons and Default Tools. Missing icons in
   an otherwise valid disposable database are environmental findings, not
   proof that the recognition record is malformed.

8. Preview icon and Default Tool associations:

   ```text
   DefIconsCLI CLONEICON TYPE=flac DRYRUN
   DefIconsCLI SETICON TYPE=flac ICON=Work:MyApp/def_flac.info DRYRUN
   DefIconsCLI SETTOOL TYPE=flac TOOL=Work:MyApp/Player DRYRUN
   ```

Import success only proves that the bytes reconstruct, the hierarchy is valid,
and the existing production guards passed. It does not prove real DefIcons
classification. Test the resulting rule with true matches, near matches,
wrong names, wrong offsets, empty files, and binary variants.

## Replacing a rule

Export first, edit the recognition actions, and replace into a different
output:

```text
DefIconsCLI EXPORT INI TYPE=flac DATABASE=RAM:with-flac.prefs >RAM:flac.ini
DefIconsCLI IMPORT INI FILE=RAM:flac.ini DATABASE=RAM:with-flac.prefs REPLACE OUTPUT=RAM:corrected.prefs
```

The existing type spelling, position, generation, parent, and descendants
are authoritative. `REPLACE` cannot move a type to another parent and cannot
be combined with `FIRST`, `LAST`, `BEFORE`, or `AFTER`.

## Developer distribution model

1. In the official DefIcons preferences editor, create and test the
   recognition definition against representative files.
2. Copy the preferences database to a disposable offline path.
3. Export the tested type:

   ```text
   DefIconsCLI EXPORT INI TYPE=myformat DATABASE=RAM:source.prefs >RAM:myformat.ini
   ```

4. Package `myformat.ini` with the application and its default icon.
5. On the destination, the installer or administrator can import the
   definition into an explicitly named offline copy:

   ```text
   DefIconsCLI IMPORT INI FILE=Work:MyApp/myformat.ini DATABASE=RAM:user.prefs OUTPUT=RAM:user-with-myformat.prefs
   ```

6. Use the existing `CLONEICON`, `SETICON`, and `SETTOOL` commands in
   `DRYRUN`, then an explicitly chosen `APPLY` or `SAVE` mode, to preview and
   configure the associated icon and Default Tool.

DefIconsCLI does not automatically install, activate, or merge that offline
preferences file into the running DefIcons installation. A separate,
authorized deployment step remains necessary.

## Return and failure behavior

- Success is return 0. Warnings use 5 and controlled errors generally use 10;
  insufficient memory uses the configured AmigaDOS failure code.
- A parse, merge, compatibility, alias, path-protection, or verification error
  creates no final output.
- `EXPORT INI` keeps stdout as document bytes. Diagnostics, fallback selection,
  and errors are written to stderr, so normal AmigaDOS redirection remains
  usable.

# Amiga DefIcons: A Technical Reference

## Database Format, Recognition Rules, Default Icons and Runtime Behaviour

**Edition:** 1.1  
**Author:** Kerry Thompson  
**Status:** Independent, reverse-engineered technical reference  
**Date:** 4 December 2026

This document describes the DefIcons database family and its integration with
Amiga Workbench. It is not an official AmigaOS specification. It was assembled
by inspecting binary fixtures, compatible source code, host tests, native
AmigaOS 3.2 tests and historical acceptance reports. DefIcons implementations
can differ, particularly in evaluator details, reload behaviour and supported
extensions.

The reference is independent of DefIconsCLI. A developer can implement a
DefIcons-compatible reader, editor or recogniser without installing that tool.
Where the accompanying research uses DefIconsCLI, the text says so explicitly.

## Table of contents

1. [Scope and evidence model](#1-scope-and-evidence-model)
2. [The recognition-to-icon pipeline](#2-the-recognition-to-icon-pipeline)
3. [Database container](#3-database-container)
4. [Type records and hierarchy](#4-type-records-and-hierarchy)
5. [Recognition actions](#5-recognition-actions)
6. [Rule evaluation](#6-rule-evaluation)
7. [Worked binary examples](#7-worked-binary-examples)
8. [Historical database compatibility](#8-historical-database-compatibility)
9. [Native identification and database activation](#9-native-identification-and-database-activation)
10. [Default icons and inheritance](#10-default-icons-and-inheritance)
11. [Default Tools and ToolTypes](#11-default-tools-and-tooltypes)
12. [ENV: and ENVARC:](#12-env-and-envarc)
13. [Workbench refresh and icon caching](#13-workbench-refresh-and-icon-caching)
14. [Safe database and icon operations](#14-safe-database-and-icon-operations)
15. [DOS requesters and unavailable volumes](#15-dos-requesters-and-unavailable-volumes)
16. [Known limitations and unresolved questions](#16-known-limitations-and-unresolved-questions)
17. [Implementation checklist](#17-implementation-checklist)
18. [Revision history](#18-revision-history)
19. [References and attribution](#19-references-and-attribution)
20. [Acknowledgements](#20-acknowledgements)

## 1. Scope and evidence model

No single source establishes every part of DefIcons behaviour. This reference
therefore labels claims by the strongest evidence available:

| Label | Meaning |
|---|---|
| **Documented** | Stated by official AmigaOS or AmigaDOS documentation. |
| **Source verified** | Verified in an identified compatible implementation. This does not automatically make it an AmigaOS guarantee. |
| **Binary verified** | Derived from bytes in a named fixture. |
| **Host tested** | Exercised by reproducible tests on the host. |
| **WinUAE tested** | Exercised on the identified WinUAE AmigaOS target. |
| **Physical tested** | Exercised on the identified physical Amiga used by the project. |
| **Inferred** | The most consistent explanation of several observations, but not directly established. |
| **Unresolved** | Contradictory, incomplete or not tested. |

A byte-level parser result is not evidence that a live recogniser interprets the
same rule successfully. Likewise, a test of one AmigaOS or DefIcons version
must not be generalised to all versions or Workbench replacements.

The companion
[research and evidence index](research/DefIcons_Technical_Reference_Evidence_Index.md)
maps this document's principal claims to source files, fixtures, tests, native
reports and external references.

## 2. The recognition-to-icon pipeline

DefIcons sits between a filesystem object and a Workbench default icon:

```text
Filesystem object
      |
      | existing file.info?
      |
      +-- yes --> load the explicit icon
      |
      +-- no --> identify the object
                    |
                    | DefIcons type tree and rule actions
                    v
             recognised type name
                    |
                    | own def_<type>.info?
                    | otherwise parent type, then ancestor
                    v
             selected default DiskObject
                    |
                    v
             Workbench image and launch metadata
```

Disks, drawers and other Workbench object classes do not all pass through the
same project-file evaluator. They have built-in Workbench object types and,
in some compatible implementations, separate `disk` recognition actions.

The important conceptual separation is:

1. **Recognition** chooses a type name.
2. **Default icon resolution** chooses a `.info` file for that type, possibly
   inherited from a parent.
3. **Workbench presentation** renders and caches an icon.
4. **Launching** uses the selected icon's Default Tool and metadata.

Editing a default icon does not add a recognition rule. Editing a recognition
rule does not create or update the corresponding `def_<type>.info`.

## 3. Database container

### 3.1 It is a Hunk file, not an IFF preferences file

**Binary verified:** the examined database is an Amiga loadable Hunk container.
Its outer signature is `HUNK_HEADER`, `00 00 03 F3`. It is not an IFF `FORM`
file. The byte sequence `FORM`, when present, belongs to recognition operands.

The common one-hunk profile is:

```text
HUNK_HEADER
resident-name list terminated by a zero longword
number of hunks = 1
first hunk number = 0
last hunk number = 0
hunk payload length, in 32-bit longwords
HUNK_DATA or HUNK_CODE
payload length, in longwords
packed DefIcons payload
HUNK_END
```

All 32-bit Hunk values observed are big-endian.

### 3.2 Header fields and alignment

The tested AmigaOS 3.2 fixture has 124 types and 2,752 bytes:

| Relative offset | Bytes | Meaning |
|---:|---|---|
| `0x0000` | `00 00 03 F3` | `HUNK_HEADER` |
| `0x0004` | `00 00 00 00` | No resident names |
| `0x0008` | `00 00 00 01` | One hunk |
| `0x000C` | `00 00 00 00` | First hunk number |
| `0x0010` | `00 00 00 00` | Last hunk number |
| `0x0014` | `00 00 02 A7` | Hunk length: 679 longwords |
| `0x0018` | `00 00 03 EA` | `HUNK_DATA` |
| `0x001C` | `00 00 02 A7` | Hunk length repeated |
| `0x0020` | packed bytes | DefIcons records begin |
| end minus 4 | `00 00 03 F2` | `HUNK_END` |

The calculation is:

```text
32-byte prefix + 679 x 4 payload bytes + 4-byte trailer = 2,752 bytes
```

The payload itself has no longword alignment between records. Only the complete
hunk is padded with zero bytes to a multiple of four bytes. A robust reader
must therefore not assume that names, actions or hierarchy controls start on
even or longword boundaries.

The pinned 2,752-byte DefIconsCLI baseline ends as follows:

```text
0x0AB7  00       ACT_END for the final record
0x0AB8  02       TYPE_UP_LEVEL
0x0AB9  00       TYPE_END
0x0ABA  00 00    alignment padding
```

The apparent historical "non-zero padding byte" is therefore not padding. The
parser is still inside hierarchy-transition processing at `0x0AB8` and accepts
the `02` as an ascent. The following zero ends the type stream. Only bytes
after that terminator are padding. A retained full-INI reconstruction omitted
the redundant final ascent and emitted `TYPE_END` one byte earlier, extending
the canonical zero padding. The retained report's reference to a changed byte
at `0x0AB9` is an off-by-one description; the historical `02` is at file
offset `0x0AB8`.

Resident names are part of the Hunk format. The compatible profile starts with
zero or more `u32` word-counts, each followed by that many longwords of name
data, and terminates with a zero longword. Implementations that retain an input
file for byte-preserving edits should copy this prefix rather than reconstruct
it.

### 3.3 No explicit DefIcons version field

**Binary verified:** no explicit DefIcons format-version field was found in the
examined fixtures. Differences in the Hunk length field are payload-size
differences, not version numbers. Source operating system names used for
fixtures are external provenance labels.

### 3.4 Bounds and corruption checks

A safe reader should:

1. Reject a size shorter than the minimum Hunk framing.
2. Read every multi-byte field without assuming host endianness or alignment.
3. Check arithmetic before multiplication, addition and allocation.
4. Verify both hunk-length fields.
5. Require exactly one understood hunk or implement additional-hunk support
   explicitly.
6. Validate the `HUNK_END` trailer and the intended file end.
7. Bound names, types, hierarchy depth and overall memory.
8. Validate every action operand before advancing.
9. Reject impossible hierarchy transitions.
10. Require the complete payload to be consumed or classify the remainder as
    padding and verify every padding byte.

The DefIconsCLI host suite applied these checks to generated corruptions, but
those limits are implementation policy, not properties of every DefIcons file.

## 4. Type records and hierarchy

### 4.1 Record grammar

The packed tree can be described as:

```abnf
database       = type-record* type-end zero-padding
type-record    = type-name nul actions action-end transition*
type-name      = 1*printable-byte
actions        = action*
action-end     = %x00
transition     = down-level / up-level
down-level     = %x01
up-level       = %x02
type-end       = %x00
zero-padding   = *%x00
```

The practical distinction is that zero terminates:

- a type name;
- an action list (`ACT_END`);
- the complete type list (`TYPE_END`);
- fixed strings for string-valued actions; and
- hunk padding.

Context determines the role of a zero byte.

Names in all binary examples are printable C strings. The DefIconsCLI parser
restricts them to `0x20..0x7E` and 255 non-NUL bytes, but those are conservative
implementation limits. No name-length field is stored.

### 4.2 Tree transitions

Hierarchy controls occur **between** complete records:

| Byte | Mnemonic | Meaning |
|---:|---|---|
| `01` | `TYPE_DOWN_LEVEL` | The following records enter the children of the preceding type. |
| `02` | `TYPE_UP_LEVEL` | Close one level, then continue at the parent's sibling level. |
| `00` | `TYPE_END` | End the complete type list when it occurs between records. |

For example:

```text
project
TYPE_DOWN_LEVEL
    sound
    TYPE_DOWN_LEVEL
        8svx
        mp3
    TYPE_UP_LEVEL
    picture
TYPE_UP_LEVEL
project's next root sibling
TYPE_END
```

There are no stored parent names, indexes or pointers. A reader reconstructs
the tree while processing source order. A `TYPE_DOWN_LEVEL` applies to the
preceding completed record. One or more `TYPE_UP_LEVEL` controls may follow a
record.

**Source verified:** the pinned Scalos parser recursively reads these controls,
and its writer serialises children by `TYPE_DOWN_LEVEL`, recursion and
`TYPE_UP_LEVEL`.

### 4.3 Parentage is behavioural

Hierarchy is not only a display or icon-inheritance feature. Native testing
established that a child rule is not reached when its parent's predicate
fails.

An opaque 14-byte fixture was correctly classified as `project` after a
filename-only child was inserted below `ascii`. The parent `ascii` action
failed, so the child pattern was never evaluated. Moving the same child below
`project` activated its filename rule immediately on WinUAE and physically
on the tested A600 build. Database presence and structural reachability were
not enough: the sample had to reach the parent.

### 4.4 Repeated names

Several historical databases contain the same type name in different
branches. This is a valid observation about those binary streams; a strict
tree evaluator must therefore not assume global name uniqueness unless that
is its own policy.

A global-name editor or lookup API has two choices:

- reject ambiguous databases clearly; or
- address nodes by hierarchy path, stable record identity or disambiguated
  source index.

DefIconsCLI uses the first policy. That is not evidence that repeated names
are a corruption in the file format.

## 5. Recognition actions

### 5.1 Action encoding

Each action begins with a one-byte opcode. Operand bytes are unaligned and use
the layout below. All multi-byte integers observed are big-endian.

Lengths written as `s8` are signed eight-bit values:

- the absolute magnitude determines the stored data length;
- for the search operations, corroborating source uses a negative value to
  request case-insensitive matching;
- `ACT_MATCH` also has a signed length field, but no negative `ACT_MATCH`
  example from the AmigaOS fixture was executed natively.

### 5.2 Core opcode table

| Value | Mnemonic | Operand after opcode | Corroborated meaning and confidence |
|---:|---|---|---|
| `0x00` | `ACT_END` | none | Ends this record's actions. **Binary verified.** |
| `0x01` | `ACT_MATCH` | `u16be offset`, `s8 length`, `abs(length)` bytes | Fixed-position byte match. **Binary and source verified; native MATCH tested.** |
| `0x02` | `ACT_SEARCH` | `s8 length`, `abs(length)` bytes | Search for bytes. Negative length is case-insensitive in compatible source. **Source verified.** |
| `0x03` | `ACT_SEARCHSKIPSPACES` | `s8 length`, `abs(length)` bytes | Search while allowing leading spaces. Stops when a non-space disqualifies the remaining scan in compatible source. **Source verified.** |
| `0x04` | `ACT_FILESIZE` | `u32be value` | Exact file-size comparison in compatible source. The historical `0xFFFFFFE8` sample remains suspicious. **Structure binary verified; exact semantics not fully established.** |
| `0x05` | `ACT_NAMEPATTERN` | NUL-terminated pattern | Case-insensitive AmigaDOS pattern match in compatible source. **Binary, source and natively tested.** |
| `0x06` | `ACT_PROTECTION` | `u32be mask`, `u32be expected` | Test `(protection & mask) == expected`. **Source verified and binary verified.** |
| `0x07` | `ACT_OR` | none | Ends an alternative group; if that group succeeded, the node matches; otherwise reset for the next group. **Source verified and binary verified.** |
| `0x08` | `ACT_ISASCII` | none | Tests a non-empty input buffer against an ASCII validity table in compatible source. **Source verified; parent-gating natively tested.** |
| `0x14` | `ACT_MACROCLASS` | none | Marks a category used for child recognition and parent-icon fallback rather than a final classification. **Source corroborated; sample and limitations below.** |

An opcode with no operand still consumes one byte.

### 5.3 Extension opcodes found in AROS and Scalos fixtures

The AROS and Scalos fixtures are byte-identical and add these encodings:

| Value | Mnemonic | Operand after opcode | Compatible-source semantics |
|---:|---|---|---|
| `0x0A` | `ACT_DOSDEVICE` | NUL-terminated pattern | Match the DOS device name case-insensitively. |
| `0x0B` | `ACT_DEVICENAME` | NUL-terminated pattern | Match the backing device name. |
| `0x0C` | `ACT_CONTENTS` | NUL-terminated path pattern | Match content or a child entry pattern. |
| `0x0D` | `ACT_MINFILESIZE` or `ACT_MINSIZEMB` | `u32be value` | In compatible source, minimum device size in megabytes. Local names differ. |
| `0x0E` | `ACT_DOSTYPE` | `s8 length`, `abs(length)` bytes | Compare the DOS type string. |

These opcodes are absent from the core AmigaOS 3.2 fixture. Their byte layouts
and compatible-source meanings are corroborated, but native AmigaOS 3.2
support was not established.

### 5.4 Case and pattern behaviour

Compatible Scalos source uses `ParsePatternNoCase()` and `MatchPatternNoCase()`
for filename and device patterns. AmigaDOS pattern syntax therefore remains in
the operand, for example `#?.mp3`; the database does not contain a converted
regular expression.

For `ACT_SEARCH` and `ACT_SEARCHSKIPSPACES`, a negative signed length selects
case-insensitive comparison in the compatible evaluator. The action still
stores `abs(length)` comparison bytes. A parser must preserve the original
signed byte even if a decoded representation displays only magnitude.

### 5.5 `ACT_MACROCLASS`

The compatible source comment says `ACT_MACROCLASS` should be the only action
apart from `ACT_END`. It describes a node as:

- an organisational parent;
- not a valid result by itself when no child matches; and
- still useful for choosing an ancestor icon.

However, the OS 3.2 sample includes records with `ISASCII`, `MACROCLASS` and
then `END`, so a structurally strict reader should not blindly enforce that
comment as a file-validity rule.

Native evidence confirms useful parent gating: `ascii` can prevent access to
its child rules, while its macroclass role supports the parent/child category
model. Exact handling when other actions accompany `MACROCLASS` is unresolved
for implementations outside the tested variants.

## 6. Rule evaluation

### 6.1 Boolean grouping

Within a record:

- adjacent conditions belong to the current alternative and are conjunctive;
- `ACT_OR` separates alternatives;
- a successful alternative selects the node;
- if an alternative fails, evaluation resets before the next alternative;
- `ACT_END` completes the record.

For example:

```text
NAMEPATTERN "#?.mp3"
OR
MATCH offset 0, bytes FF FB
END
```

means:

```text
filename matches "#?.mp3"
    OR
file bytes 0..1 equal FF FB
```

By contrast:

```text
MATCH offset 0, "FORM"
SEARCH "GRAB"
END
```

means:

```text
bytes at offset 0 equal "FORM"
    AND
"GRAB" occurs in the searched data
```

### 6.2 Traversal

The compatible evaluator uses depth-first, first-match-oriented traversal:

1. Begin from the relevant root, such as `project` for a regular file.
2. Test its children in stored sibling order.
3. If a child matches, descend and test that child's children.
4. If no descendant is a valid result, use the matched node subject to
   macroclass behaviour.
5. If no child matches, retain the applicable fallback type.

This explains why sibling order is semantically meaningful. Do not sort rules
or "normalise" records during a round trip.

### 6.3 Parent gating

A child is not evaluated merely because its own condition would match. Every
ancestor used to reach that branch must match. A practical editor should
display both the child's rule and its effective parent path.

### 6.4 Input data limits

Compatible Scalos source reads 480 bytes for project identification. That
limit is an implementation detail, not part of the binary database format and
not a universal AmigaOS buffer-size guarantee.

`ACT_ISASCII` is applied to data actually read. `ACT_FILESIZE` and
`ACT_PROTECTION` require filesystem metadata. `ACT_NAMEPATTERN` uses the base
object name in the compatible evaluator.

## 7. Worked binary examples

### 7.1 Payload beginning: `project`, `sound`, `8svx`

From the 124-type fixture at payload offset 0, file offset `0x0020`:

```text
0020  70 72 6F 6A 65 63 74 00 00 01
      p  r  o  j  e  c  t  00 00 01
      "project"             NUL ACT_END DOWN

002A  73 6F 75 6E 64 00 14 00 01
      s  o  u  n  d  00 14 00 01
      "sound"           NUL MACROCLASS END DOWN

0033  38 73 76 78 00 01 00 18 04 38 53 56 58 00
      "8svx" NUL MATCH offset 24 len 4 "8SVX" END
```

The first `01` after `project` enters the project children. The second `01`
after `sound` enters the sound children. The bytes decode to the familiar
initial path `project -> sound -> 8svx`.

### 7.2 MP3: filename alternative or signature alternative

The complete MP3 record starts at file offset `0x0041`:

```text
0041  6D 70 33 00 05 23 3F 2E 6D 70 33 00 07 01 00 00
0051  02 FF FB 00
```

Annotated:

```text
6D 70 33 00       name "mp3", NUL
05                ACT_NAMEPATTERN
23 3F 2E 6D 70 33 "#?.mp3"
00                pattern terminator
07                ACT_OR
01                ACT_MATCH
00 00             offset 0
02                signed length +2
FF FB             comparison bytes
00                ACT_END
```

No tree-control byte follows because the next record is an unindented sibling
under `sound`.

### 7.3 Implicit AND: BRUSH

Representative logical bytes:

```text
MATCH 0, 4, "FORM"
SEARCH 4, "GRAB"
END
```

Both actions precede `ACT_OR` or `ACT_END`, so the node requires both
conditions in the same alternative.

### 7.4 Multiple OR alternatives: GIF

```text
MATCH 0, 6, "GIF87a"
OR
MATCH 0, 6, "GIF89a"
END
```

Each successful signature reaches the same type.

### 7.5 Protection mask

The `script` record contains:

```text
06 00 00 00 40 00 00 00 40
```

Annotated:

```text
06                ACT_PROTECTION
00 00 00 40       mask
00 00 00 40       expected masked value
```

Compatible semantics are `(protection & 0x40) == 0x40`.

### 7.6 A filename-only test rule

This 33-byte type record was natively exercised:

```text
70 68 61 73 65 32 64 70 72 6F 62 65 00
05 70 68 61 73 65 32 64 2D 70 72 6F 62 65 2E 62 69 6E 00 00
```

It decodes as:

```text
name:        phase2dprobe
action:      NAMEPATTERN
pattern:     phase2d-probe.bin
terminator:  00
ACT_END:     00
```

Placed below `ascii`, the rule failed to run for a high-bit binary sample
because the parent failed `ISASCII`. Placed below `project`, the exact filename
matched immediately and persisted after reboot on the tested OS 3.2 systems.

## 8. Historical database compatibility

### 8.1 Shared family

Eight available fixtures share:

- a single `HUNK_DATA` framing profile;
- the same packed C-string record grammar;
- the same hierarchy controls;
- the same core action operand boundaries; and
- a final padded payload followed by `HUNK_END`.

This is strong evidence for a DefIcons format family. It is not proof of shared
source ancestry between particular products.

### 8.2 Compatibility matrix

Hashes below identify the fixtures, not universal release builds.

| Fixture label | Size | SHA-256 prefix | Types observed by tolerant walk | Result |
|---|---:|---|---:|---|
| AmigaOS 3.2 | 2,752 | `F9167DE6...` | 124 | Core profile, unique names, byte-preserving parser success |
| AmigaOS 3.2 DefIconsCLI baseline | 2,752 | `3CE79C99...` | 124 | Also core profile; differs by history from the adjacent OS 3.2 fixture |
| OS 3.9 | 3,164 | `492A204E...` | 155 | Core opcodes; repeated names |
| OS 4.0 | 2,256 | `52D32441...` | 111 | Core opcodes; repeated names |
| OS 4.1 | 4,932 | `226777B6...` | 383 | Core opcodes; repeated names |
| DefIcons 4.4 | 3,132 | `B63715C2...` | 153 | Core opcodes; repeated names |
| NewIcons V4 | 2,264 | `FCF8636B...` | 117 | Core opcodes; repeated names |
| AROS / Scalos | 3,944 | `39D9DE9D...` | 171 | Byte-identical fixtures; repeated names and opcodes 10-14 |

The two 2,752-byte AmigaOS 3.2 files must not be called identical merely from
size. Their different hashes and 1,971 differing byte positions demonstrate
different historical samples. A separate full-INI reconstruction of the
DefIconsCLI baseline was semantically complete but omitted a redundant final
hierarchy ascent at `0x0AB8`, moving `TYPE_END` earlier and extending zero
padding. That reconstruction is a third, canonicalisation outcome, not the
explanation for all differences between the two OS 3.2 fixtures.

### 8.3 Structural validity is not editor compatibility

The OS 3.9, OS 4.x, DefIcons 4.4 and NewIcons V4 fixtures were walked
structurally to completion by tolerant offline code. DefIconsCLI's stricter
parser rejected them on duplicate type names. That rejection reflects a
global-name lookup policy, not malformed Hunk framing or unsupported core
opcodes.

The AROS and Scalos instance has the same tree grammar plus opcodes 10-14. A
reader that treats those bytes as opaque may preserve them, but preservation
is not proof that its evaluator implements their disk and device semantics.

### 8.4 OS 3.2 editor compatibility investigation

An AmigaOS 4.1 fixture was structurally loaded by the AmigaOS 3.2 DefIcons
preferences environment. A recovered development observation reported that
selecting `country` after `catalog` produced Guru Meditation `8100 0005`.
The retained binary investigation verifies the relevant bytes but does not
retain the original SnoopDos transcript or an independent reproduction record
for that initial whole-database crash. The final trigger was localised in
later controlled fixtures to selecting or refreshing a type while the
Advanced Settings view was active.

The OS 4.1 `country` action is a normal `ACT_MATCH`:

```text
MATCH, offset 8, raw length 42
```

Its raw operand contains 27 embedded NUL bytes and 30 bytes requiring escaping.
Three lengths must be distinguished:

| Measurement | Meaning | `country` |
|---|---|---:|
| Raw operand length | Operand bytes after the opcode's offset/length prefix; excludes the action terminator and prefix | 42 |
| Escaped operand length | Displayed operand after `"` and `\` become two characters, and control/high-bit bytes become four-character `\xHH` sequences | 132 |
| Formatted rule length | Escaped operand plus the investigation's action label, quotes and displayed offset text | 156 |

The largest corresponding values in the examined OS 3.2 fixture were 40 raw
bytes, 40 escaped characters and 64 formatted characters. The evidence makes
escaped-display expansion a plausible compatibility problem, especially for
the OS 3.2 editor's Advanced Settings representation. It does **not**
establish a buffer overflow, a particular internal allocation size or the
exact faulty function. Raw length, the sequence of earlier selections, icon
preview ownership and other editor state remain alternative or contributing
factors.

Controlled work established that an exact escaped length of 80 could be
displayed and saved by Default Icons editor 47.21. It did not justify opening
the deliberately unsafe 128-character database in that editor.

## 9. Native identification and database activation

### 9.1 AmigaOS 3.2 icon.library interface

**Native API and WinUAE tested:** AmigaOS 3.2 `icon.library` V47 provides the
identification path used by DefIconsCLI:

1. Query the global identification hook with
   `ICONCTRLA_GetGlobalIdentifyHook`.
2. Call `GetIconTagList()` with:
   - `ICONGETA_IdentifyBuffer`;
   - `ICONGETA_IdentifyOnly=TRUE`; and
   - `ICONA_ErrorCode`.
3. On a successful identify-only request, read the raw type name from the
   supplied buffer and free any unexpectedly returned DiskObject.

The documented provider requirement in the project's implementation report is
`icon.library` V47 and DefIcons 47.8 or newer. A provider that ignores
`IdentifyOnly` and returns an icon may be an older implementation and must not
be mistaken for a successful identify-only result.

The hook is global state owned by the running provider. It is not a request to
the caller to parse a database itself. In particular, an alternative
`DATABASE=` path cannot be supplied to this identification call.

### 9.2 Separating identification from disk-default selection

A second `GetIconTagList()` request can retrieve the generated file icon and
report whether it is a default. A named-default request with
`ICONGETA_GetDefaultName` retrieves a type's default metadata separately.

These calls can verify:

- the identified type;
- the DiskObject Workbench type;
- dimensions;
- Default Tool;
- stack size; and
- returned ToolTypes.

They do **not** expose which physical `ENV:` or `ENVARC:` file supplied a cached
Workbench icon. Source-path attribution still requires independent filesystem
evidence or instrumentation.

### 9.3 Runtime database loading and activation

**WinUAE and physical tested, implementation unresolved:** On the tested
AmigaOS 3.2 installations, corrected database changes were observed by the
running identification provider immediately after a direct save. A content
rule and a filename rule both changed native identification without a
documented restart step, and persisted after reboot.

Earlier 25 November target evidence reported a broader controlled sequence:
external replacement of `ENV:DefIcons.prefs`, an observed DefIcons load of that
path, reload activity after a byte-identical replacement, ARexx identification
of `pc:amigent.lha` as `lharc`, a change to `project` after deleting the
`lharc` rule and a return to `lharc` after restoring the database. This
supports the distinction between an on-disk file change and the provider's
live recognition state.

The original `DEFICONS_INTEGRATION_INVESTIGATION.md`, the SnoopDos log and the
original ARexx script were not present in the current worktree or retained
Git history. The sequence is therefore retained as a historical reported
observation, not reproduced first-hand in this edition. Separately retained
WinUAE and physical direct-edit evidence independently verifies immediate
activation for controlled filename and content rules on the tested OS 3.2
installations.

Compatible Scalos source explicitly reloads its tree when it detects a
changed `ENV:deficons.prefs`, unloading the old Hunk segment and loading the
new one. The native AmigaOS 3.2 mechanism might use file notification, editor
messaging, a hook refresh path or another facility. The evidence does not
identify its exact mechanism.

Safe product behaviour is therefore:

- update the active file through the documented or tested transaction path;
- verify bytes and structure;
- query the native identification provider;
- state an observation about immediate activation only for the tested
  version and update method; and
- advise reopen, refresh or reboot when activation is not verified.

Do not claim that a file write itself reloads an arbitrary provider.

### 9.4 ARexx

Older investigations identified a `DEFICONS` ARexx port and an `IDENTIFY`
command as a possible comparison route. The later retained DefIconsCLI
comparison attempt was abandoned after a malformed reference left an `rx`
process waiting and blocked the port. No current retained script establishes
the command syntax sufficiently for publication, so this reference does not
define an ARexx command contract.

## 10. Default icons and inheritance

### 10.1 Storage convention

Default icons normally use:

```text
ENV:Sys/def_<type>.info
ENVARC:Sys/def_<type>.info
```

For example, recognised `mod` files use `def_mod.info` when a dedicated icon
exists. `ilbm` can use its dedicated icon or inherit the `picture` icon.

The filename is conventional association data. The recognition database and
the icon file are separate objects.

### 10.2 Selection order

For a file without a real adjacent `.info`, the established practical model is:

1. Recognise the file's type.
2. Look for `def_<type>.info`.
3. If absent, walk the recognition-tree ancestors and look for each parent's
   `def_<parent>.info`.
4. If no dedicated or inherited type icon resolves, use the applicable generic
   default, commonly `def_project.info` for regular files.

Disks and drawers have their corresponding generic object icons and should not
be forced through a regular-file rule.

Source-verified compatible code explicitly walks from the recognised node
toward its parents. Native fixture tests verified `ilbm` and `jpeg` inheriting
`picture`, and a `loadmodule` fixture inheriting `tool`-class imagery.

### 10.3 Explicit icons

An adjacent `<filename>.info` is different from a generated default:

- it is an explicit DiskObject owned by that object;
- it takes priority for that object;
- its Default Tool and ToolTypes apply directly;
- hiding or removing it can allow generated default behaviour to appear.

A native identify-only test can classify the underlying file while a separate
icon request returns either a real icon or generated default. A tool should
report these outcomes separately.

### 10.4 Native validation

The recognition fixture suite natively verified:

| Sample | Recognised type | Effective default |
|---|---|---|
| `music.mod`, `mod.music`, `signal-flags.mod` | `mod` | dedicated `mod` |
| `sunrise.jpg` | `jpeg` | inherited `picture` |
| `sunrise.ilbm` | `ilbm` | inherited `picture` |
| `notes.txt` | `ascii` | `ascii` |
| `notes.lha` | `lharc` | `lharc` |
| `music`, `music.txt`, `unknown.bin`, `empty` | `project` | generic project |

Two byte-identical MOD payloads named `music` and `music.txt` were **not**
recognised as `mod`; the tested MOD rule depended on the filename condition
used for that database. Byte equality alone did not determine the type.

## 11. Default Tools and ToolTypes

### 11.1 DiskObject metadata

Amiga Workbench icons are DiskObjects. Official icon.library documentation
describes these fields:

| Field | Relevance |
|---|---|
| `do_Type` | Workbench object class, such as project, tool, disk or drawer. |
| `do_DefaultTool` | Program Workbench launches for a project or relevant disk operation. |
| `do_ToolTypes` | NULL-terminated array of application metadata strings. |
| `do_StackSize` | Stack used when launching a tool through the project icon mechanism. |
| `do_Gadget` / images | Active and selected icon imagery. |
| `do_CurrentX`, `do_CurrentY` | Placement metadata. |
| Drawer data | Window position and state for drawer-type icons. |

The official docs state that a project icon supplies the stack size when the
project is launched through its Default Tool.

### 11.2 ToolType conventions

The common forms are:

```text
KEY=VALUE
FLAG
(KEY=DISABLED)
```

Workbench does not enforce a universal application schema. Names and values
are interpreted by applications, while several reserved ToolTypes have
Workbench meaning.

Disabled entries are conventionally enclosed in parentheses. Tools that edit
DiskObjects must preserve unknown entries instead of treating the array as a
fully owned key/value database.

NewIcons stores graphical payload in special `IM1` to `IM8` entries. Colour or
GlowIcon imagery can exist in extended icon-format payloads. A generic ToolType
editor must preserve these entries byte-for-byte and avoid mutating graphical
payload as ordinary application metadata.

### 11.3 Editing policy is not OS semantics

The following are DefIconsCLI policies, not requirements of the DefIcons
format:

- preserve the effective target Default Tool unless an explicit override is
  requested;
- preserve unrelated application ToolTypes by default;
- refuse duplicate logical keys when a command requires an unambiguous key;
- treat NewIcons graphical keys as protected;
- compare complete icon bytes for backup and exact restoration;
- distinguish active-only and persistent changes.

An independent application may choose different semantics, but it should make
those semantics visible and avoid silently overwriting graphical or unknown
payload.

### 11.4 Practical launch caveats

A Default Tool is a stored path, not evidence that the program exists on the
current installation. An unavailable assign can cause a DOS volume requester
when probed. Bare relative tool names also require command-path resolution
and may not be safely verifiable without invoking broader AmigaDOS search
behaviour.

## 12. ENV: and ENVARC:

### 12.1 General roles

**Documented:** Preferences in current use are normally read from `ENV:`.
Permanent saved copies are stored under `ENVARC:`. The standard Preferences
gadget model distinguishes temporary **Use** changes in `ENV:` from **Save**
changes in both locations.

For DefIcons:

| Path | Meaning |
|---|---|
| `ENV:DefIcons.prefs` | Active recognition database |
| `ENVARC:DefIcons.prefs` | Persistent recognition database |
| `ENV:Sys/def_<type>.info` | Active default icon |
| `ENVARC:Sys/def_<type>.info` | Persistent default icon |

Use logical assigns rather than hardcoded physical volume names.

### 12.2 Older eager-copy setups

Older startup configurations commonly copied the archive into `RAM:ENV` during
boot:

```amigados
Copy >NIL: ENVARC: RAM:ENV ALL NOREQ
```

Such a setup is an independent RAM copy. Absence in `ENV:` can mean the file
was not copied or was removed.

### 12.3 AmigaOS 3.2 external hardlinks

**Documented:** AmigaOS 3.2 FAQ 13.4 states that the RAM disk supports external
hardlinks and gives:

```amigados
MakeLink RAM:ENV to ENVARC: FORCE
```

An access through the linked `RAM:ENV` retrieves the corresponding external
file on demand. The FAQ calls this copy on demand and says the standard startup
uses it to avoid copying unused files to RAM.

A typical assignment then is:

```amigados
If EXISTS ENVARC:
   MakeLink RAM:ENV to ENVARC: FORCE
Else
   MakeDir RAM:ENV
EndIf
Assign ENV: RAM:ENV
```

This means a `Lock`, `Open`, icon load or ordinary read through `ENV:` may
materialise an archived file. A logical file becoming visible in `ENV:` does
not prove that it was physically resident in RAM beforehand.

### 12.4 External hardlink versus soft link

The common `ENV:` line above is an external hardlink from `RAM:ENV` to the
archive root. It is distinct from:

```amigados
MakeLink RAM:Disk.info TO ENVARC:Sys/def_RAM.info SOFT
```

The latter gives the RAM Disk its Workbench icon. It should not be described
as the environment lazy-loading mechanism.

### 12.5 State model

An application may encounter:

| Persistent entry | Logical active entry | Interpretation |
|---|---|---|
| Present | Not inspected | Saved entry exists; active access may retrieve it on demand. |
| Present | Reads identical | Active view matches the saved source. Physical residency is not implied. |
| Present | Reads different | Active session has an override or stale materialised copy. |
| Absent | Present | Session-only active entry. |
| Absent | Absent | No entry in either logical scope. |

Do not label a lazy file as "only in ENVARC" after opening it through `ENV:`;
that read may have changed physical cache state.

### 12.6 Persistence and invalidation

**WinUAE and physical tested:**

- active-only icon and database edits disappeared after reboot;
- saved edits to both scopes survived reboot;
- removing a persistent default icon prevented later retrieval of that
  dedicated icon;
- recognition or icon access could materialise an active copy;
- an already materialised active copy could differ from an archived update.

Therefore a conservative Save design writes and verifies the persistent and
active destinations independently. The exact cache invalidation contract is
not documented broadly enough to assume that changing only `ENVARC:` updates
an already materialised active file.

### 12.7 Write strategy

A robust editor should:

1. Resolve and verify both logical destinations.
2. Stage complete replacement bytes outside protected live paths.
3. Back up the original persistent and active states.
4. Install persistently first where that is the transaction contract.
5. Handle lazy `ENV:` races, where a persistent creation may become visible
   through `ENV:` before the active stage.
   `CLONEICON SAVE` must verify complete icon semantics before suppressing the
   active copy; a different or corrupt lazy-visible icon is not success.
   Explicit `RESTORE DATABASE=ENV:DefIcons.prefs` destinations select the active
   lazy-ENV transaction according to logical or physical active identity,
   while ordinary explicit file destinations keep normal staged replacement.
6. Verify bytes and structure after each stage.
7. Report persistent and active outcomes separately.
8. Roll back what can be proven safe and retain named recovery material when
   automatic rollback is incomplete.

Do not use a blind rename over an external-hardlink name. Native testing found
DOS 203 cases where the linked active object appeared or conflicted during a
rename. A direct verified active-shadow write is one implementation technique;
it is not a required format property.

## 13. Workbench refresh and icon caching

### 13.1 Identification and appearance are separate observations

Native identification can succeed while an open Workbench drawer still
shows stale imagery. Conversely, a visible icon does not prove that the
running recogniser used the currently expected database bytes.

Measure these independently:

1. recognised type;
2. selected DiskObject and metadata;
3. displayed normal artwork;
4. displayed selected artwork; and
5. persistence after reboot.

### 13.2 Refresh behaviour

**WinUAE tested:** selecting `Window/Update` immediately refreshed generated
Workbench icons after controlled default-icon replacements. Classic, NewIcons
and Colour imagery, as well as normal/selected states, were visually verified.

This is a tested Workbench refresh method, not a statement that every mutation
requires or automatically triggers `Window/Update`.

The physical A600 acceptance did not complete a comparable visual capture.
An earlier blank drawer and screenshot failure did not prove a Workbench,
DefIcons or cache defect and remains unclassified.

### 13.3 Cache provenance

Workbench or a Workbench replacement can cache a DiskObject. The native
`icon.library` API can tell a caller that it supplied a default icon, but it
does not report the original active or persistent file path.

After a change:

- close and reopen a drawer to discard window-local state where practical;
- use `Window/Update` for a tested manual refresh;
- verify the native type and icon metadata independently; and
- reboot only when necessary for a controlled persistence test.

## 14. Safe database and icon operations

### 14.1 Reading

- Inspect the full container before exposing records.
- Use bounded reads and close every file.
- Preserve raw bytes for exact round trips where feasible.
- Treat file names and rule operands as byte strings until their specific
  encoding is known.
- Avoid materialising all `ENV:` defaults merely to count persistent icons.

### 14.2 Defining exactness

Four different outcomes must not be conflated:

| Term | Meaning |
|---|---|
| **Byte-identical** | Every input and output byte, including padding, is equal. |
| **Semantically equivalent** | Same ordered records, hierarchy and operands, but non-significant padding or prefix details can differ. |
| **Structurally valid** | Framing and lengths parse, without proving live evaluator acceptance. |
| **Natively recognised** | The running provider classifies a real or disposable file as expected. |

A canonical writer can be structurally and semantically correct without being
byte-identical. Conversely, a byte-identical edit can be semantically wrong if
the intended hierarchy or parent rule is wrong.

### 14.3 Writing

For a replacement:

1. Validate the complete proposed tree before opening the destination.
2. Recalculate both hunk-length fields and padding.
3. Preserve ordered records, action bytes and hierarchy controls unless the
   operation intentionally changes them.
4. Write to a unique staging file on the destination volume.
5. Flush and close, then reparse and hash.
6. Keep or verify a recoverable original.
7. Install by the transaction mechanism appropriate to the filesystem and
   lazy-environment topology.
8. Verify the destination again.
9. Test native recognition where the update contract promises activation.

Do not edit installed `ENV:`, `ENVARC:`, startup files or system assignments
without explicit permission and a restoration plan.

### 14.4 Icon editing

Use icon.library for semantic DiskObject operations when compatibility with
classic, NewIcons and Colour icon forms is required. A complete backup or
restoration should copy the full `.info` bytes without passing them through a
rewriter that may not preserve extensions.

If an editor clones an icon and changes metadata, verify:

- Workbench type;
- imagery and masks;
- extended NewIcons or Colour payload;
- Default Tool;
- stack size;
- complete ordered application ToolTypes;
- disabled state; and
- hash or byte equivalence for fields intended to remain unchanged.

### 14.5 Atomicity

Same-volume rename, staging, verification and rollback improve recovery, but
they do not guarantee power-loss atomicity. Held directory locks, handler
limitations and custom filesystems can also prevent cleanup after a successful
commit. Report committed-with-recovery-warning states accurately; do not turn
them into silent success or an unqualified failure.

### 14.6 Conservative 80-character editor safeguard

DefIconsCLI applies an output compatibility policy of at most 80 escaped
characters for each variable recognition operand. It exists because of the
OS 3.2 editor compatibility investigation above, particularly the 42-byte
`country` operand expanding to 132 display characters. It is a conservative
DefIconsCLI policy, not a confirmed native database-format limit, and should
not be generalised as an operating-system rule.

The scanner applies the escaped-length test to data-bearing operands used by:

- core `ACT_MATCH`, `ACT_SEARCH`, `ACT_SEARCHSKIPSPACES` and
  `ACT_NAMEPATTERN`; and
- structurally recognised AROS/Scalos extension opcodes `ACT_DOSDEVICE`,
  `ACT_DEVICENAME`, `ACT_CONTENTS` and `ACT_DOSTYPE`.

No aggregate rule or complete database total is compared. Two valid
80-character alternatives separated by `OR` are assessed independently.
The fixed operand bytes for filesize, minimum-size and protection actions are
not display-escaped by this policy.

The escaped length is calculated allocation-free as:

- printable ASCII other than `"` and `\`: one character;
- `"` or `\`: two characters;
- bytes below `0x20` or at/above `0x7F`: four characters;
- opcode, offset field, length byte, NUL terminators, surrounding quotes and
  action labels: excluded from this compatibility measurement.

Therefore exactly 80 is accepted and 81 is rejected. Examples verified by
tests include:

- 80 printable bytes: accepted;
- 40 quotes or backslashes: accepted at 80;
- 41 quotes or backslashes: rejected at 82;
- 20 NUL bytes: accepted at 80;
- 20 NUL bytes plus one printable byte: rejected at 81; and
- a 132-character `country` operand: rejected for editor-compatible output.

Read-only parsing, hierarchy inspection and portable export remain available
for structurally valid databases containing longer operands. Read-only CHECK
reports the editor compatibility finding without corrupting or reserialising
the source.

Write operations apply the rule as follows:

1. Ordinary insertion requires both the source database and imported rule to
   pass the compatibility check.
2. A targeted leaf DELETE or REPLACE may begin with a structurally valid source
   that contains an incompatible operand, so that the incompatible record can
   be repaired.
3. Every replacement rule and every rule in the resulting serialised database
   must pass.
4. The generated output is serialised, reparsed and checked for type count,
   hierarchy, ordered records and retained operands before it is installed.
5. If an unrelated incompatible record remains, or replacement leaves another
   violation, the write is refused.

This makes the safeguard a validation boundary around edits and editor
compatibility, while retaining read-only access to the unusual historical
database.

## 15. DOS requesters and unavailable volumes

### 15.1 Requester cause

**Physical and WinUAE tested:** probing an icon Default Tool of
`System:Prefs/Pointer` while `System:` was unavailable triggered a volume
requester before `Open()` returned error 218. The path came from icon
metadata; it was not an invalid recognition record.

### 15.2 Process-local suppression

Official AmigaDOS process-structure documentation describes
`struct Process.pr_WindowPtr`:

- a positive value is a window for DOS error requesters;
- zero allows the normal requester on the default public screen;
- `-1` returns the initiating DOS error to the caller.

A non-interactive program can save the current process value, set it to
`(APTR)-1` around its own DOS calls, and restore the exact prior value.
Nested callers must preserve the previous state rather than blindly set zero.

This is process-local. It is not a global timeout and does not prevent another
application from opening a requester.

### 15.3 Diagnostics

An unavailable volume remains an error or an unverified object. Requester
suppression changes only how the error reaches the caller. A diagnostic must
still report the DOS error and the path or, for sensitive publication,
sanitise the machine-specific path.

## 16. Known limitations and unresolved questions

### 16.1 Format and evaluator

- No explicit database version field has been found.
- `ACT_FILESIZE` has a confirmed four-byte operand, but all signed, negative
  and special-value cases are not reconciled.
- Negative `ACT_MATCH` lengths are structurally representable but not
  comprehensively natively tested.
- `ACT_SEARCHSKIPSPACES` detail comes from compatible source, not an
  AmigaOS 3.2 evaluator trace.
- The exact ASCII validity table can vary in implementation.
- Opcodes 10-14 are source and binary corroborated in AROS/Scalos, not proven
  as an AmigaOS 3.2 extension set.
- Repeated names are valid observations in historical streams, but scoped
  identity and precedence across duplicate branches are unresolved.
- The checked fixtures do not prove every possible Hunk or relocation form.
- The 480-byte Scalos read buffer is not a format limit.
- The 80-character escaped-operand threshold is a conservative editor policy;
  the exact OS 3.2 editor failure mechanism and capacity are unresolved.

### 16.2 Native integration

- The exact AmigaOS 3.2 DefIcons reload and notification mechanism is
  unresolved.
- ARexx `DEFICONS/IDENTIFY` syntax is not established by the retained
  script evidence. The reported 25 November reload sequence lacks its
  original SnoopDos log and script in the retained repository history.
- Immediate database activation was observed for tested operations, not every
  editor, filesystem or OS version.
- Native icon API source-path provenance is unavailable: generated icons can
  hide whether the active or persistent physical file supplied a cache.
- Workbench cache invalidation after only an `ENVARC:` update is not fully
  specified.

### 16.3 Workbench and icon presentation

- WinUAE `Window/Update` visual results do not establish identical physical
  hardware refresh behaviour.
- The blank physical drawer observation has no established root cause.
- Workbench, NewIcons, Scalos and other replacements can differ in icon and
  identification paths.
- Double-click launch availability was not part of every recognition test.

### 16.4 Portability and recovery

- Custom handlers and filesystem links can violate assumptions based on
  conventional ENV/ENVARC topology.
- A transaction is not power-loss atomic unless a storage system specifically
  provides that guarantee.
- Bare and relative Default Tool paths cannot always be resolved without
  command-path side effects.
- Older unsupported OS versions may have different failure behaviour. A
  separate AmigaOS 3.1 native exception remains unresolved and must not be
  generalised from successful parser reads.

## 17. Implementation checklist

A compatible application should, at minimum:

- [ ] Parse and validate the Hunk container safely.
- [ ] Preserve big-endian fields and unaligned packed records.
- [ ] Decode all intended opcodes with bounded operands.
- [ ] Represent duplicate names using scoped identity if those databases are
      supported.
- [ ] Preserve ordered hierarchy and sibling priority.
- [ ] Evaluate parent predicates before child rules.
- [ ] Distinguish a final type from a macroclass/fallback category.
- [ ] Resolve `def_<type>.info` through parent inheritance.
- [ ] Keep an explicit adjacent `.info` separate from generated defaults.
- [ ] Preserve DiskObject metadata and extended icon payloads.
- [ ] Distinguish active ENV and persistent ENVARC effects.
- [ ] Handle lazy external-hardlink materialisation without assuming cache
      identity.
- [ ] Verify native recognition separately from structural parsing.
- [ ] Use process-local requester suppression for unattended DOS probing.
- [ ] Report corruption, unsupported extensions and transaction warnings
      separately.
- [ ] Test round-trip bytes, semantic equality and live recognition as
      separate assertions.

## 18. Revision history

| Edition | Date | Summary |
|---|---|---|
| 1.0 | 4 December 2026 | First public technical consolidation. Covers the Hunk and record grammar, core and extension opcodes, hierarchy, default icons, native APIs, environment topology, refresh, safety and unresolved research. |
| 1.1 | 4 December 2026 | Added the OS 3.2 editor-crash investigation, 80-character compatibility safeguard, historical runtime reload evidence and corrected terminal-transition analysis. Added author attribution. |

## 19. References and attribution

### Primary AmigaOS and AmigaDOS references

1. Hyperion Entertainment, **AmigaOS 3.2 FAQ 47.2**, section 8.6
   (DefIcons), section 13.4 (RAM external hardlinks and copy on demand), and
   related support material:  
   <https://aminet.net/docs/help/AmigaOS_3.2-FAQ.txt>
2. AmigaOS Documentation Wiki, **Preferences**, including ENV/ENVARC and
   Use/Save:  
   <https://wiki.amigaos.net/wiki/Preferences>
3. AmigaOS Documentation Wiki, **Icon Library**, including DiskObject,
   Default Tool and ToolTypes:  
   <https://wiki.amigaos.net/wiki/Icon_Library>
4. AmigaOS Documentation Wiki, **AmigaDOS Data Structures**, including
   `pr_WindowPtr`:  
   <https://wiki.amigaos.net/wiki/AmigaDOS_Data_Structures>
5. AmigaOS Documentation Wiki, **AmigaDOS Additional Directories**, including
   `ENV:` and `ENVARC:`:  
   <https://wiki.amigaos.net/wiki/AmigaOS_Manual%3A_AmigaDOS_Additional_Amiga_Directories>

### Compatible implementation references

1. AROS contrib, pinned Scalos revision
   `142b3ff4764d00ce57c4c9f97daf9d12560036cf`:
   - [`DefIcons.h`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/include/DefIcons.h)
   - [`DefIcons.c` evaluator](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/main/DefIcons.c)
   - [`DefIcons.c` preferences reader and writer](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/Plugins/Prefs/FileTypes/DefIcons.c)

These files are cited for protocol facts and compatible behaviour. This
reference includes no substantial source-code extract. The AROS contrib tree
states that contributed software can carry rights and licences different from
AROS itself; redistribution of source from that tree requires separate review.

### NewIcons historical references

1. **NewIcons 4.6 readme**, Aminet `util/wb/NewIcons46`:  
   <https://aminet.net/util/wb/NewIcons46.readme>
2. **NewIcons 4.6 archive listing**, which notes that the DefIcons source
   was included:  
   <https://aminet.net/package/util/wb/NewIcons46>

The NewIcons readme is used for historical attribution and intended behaviour
only. This reference does not reproduce the archive's code or icon set and
does not assert a redistribution licence beyond the archive's own terms.

### Project evidence

The companion evidence index links the exact fixture, source, test and report
material used for this consolidation. The following reports are especially
important:

- [`DEFICONS_BINARY_FORMAT_INVESTIGATION.md`](DEFICONS_BINARY_FORMAT_INVESTIGATION.md)
- [`DEFICONS_FORMAT_COMPATIBILITY.md`](DEFICONS_FORMAT_COMPATIBILITY.md)
- [`DEFICONS_SERIALIZER_DESIGN.md`](DEFICONS_SERIALIZER_DESIGN.md)
- [`DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md`](DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md)
- [`NATIVE_INI_REGRESSION_REPORT.md`](NATIVE_INI_REGRESSION_REPORT.md)
- [`DefIconsCli_ENV_ENVARC_Design_Notes.md`](DefIconsCli_ENV_ENVARC_Design_Notes.md)
- [`../A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md`](../A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md)
- [`../DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md`](../DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md)
- [`../CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md`](../CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md)

### Licensing note

This text is a reverse-engineered explanation. It avoids copying substantial
third-party source, proprietary AmigaOS implementation material or icon
artwork. Examples are limited to small factual byte sequences and synthetic
data. Future publication should retain the cited attributions and recheck
third-party licence status before adding source or artwork not already
released for redistribution.

## 20. Acknowledgements

This reference consolidates work from the DefIconsCLI research and testing
history, including binary-format investigation, parser and serializer design,
fixture generation, WinUAE acceptance, physical Amiga validation and
environment-topology experiments.

The Amiga development community's historical DefIcons, NewIcons, Scalos and
AROS work made cross-implementation comparison possible. Hyperion's AmigaOS
documentation and FAQ supplied primary context for Preferences storage, RAM
external hardlinks, icon.library concepts and DOS process requester handling.

Corrections and additional primary evidence are welcome. New claims should
state the tested implementation, OS version and evidence category instead of
being presented as universal AmigaOS behaviour.

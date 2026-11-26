# DefIcons binary format investigation

**Historical investigation:** The fixture measurements and confidence
labels record the investigation at the time. Proposed future rule editing
and limitations are not a current implementation inventory; see
[project status](PROJECT_STATUS.md) and production source.

## Scope and confidence

This is a read-only investigation of the supplied preferences database. The
sample was not changed, and no production parser or Amiga settings were
modified. Offsets in this report are absolute file offsets, using the first
byte as `0x0000`.

The statements marked **Verified** are supported by the sample bytes and by
the behaviour of the existing parser. Where an external implementation is
the source of a semantic interpretation, that is stated explicitly. This
report does not assume that AROS/Scalos and AmigaOS are interchangeable.

## A. File overview

### Supplied sample

The requested `tests/DefIconsSetting/` was not present as a directory. The
sample present in the repository is the extensionless file:

```text
Path:   tests\DefIconsSetting
Name:   DefIconsSetting
Size:   2,752 bytes
SHA256: 3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba
```

The actual file is therefore 2,752 bytes, not approximately 2,765 bytes. It
has the same size as the 2,752-byte database documented in
`docs/PROJECT_STATUS.md`, and the current parser accepts it as 124 types:

```text
make test-sample SAMPLE=tests\DefIconsSetting
PASS archived database sample: 124 types (tests\DefIconsSetting)
```

Size and type count do not prove byte-for-byte identity with the previously
tested live database. No checksum for that earlier database is recorded in
the project, so identity cannot be established conclusively. The checksum
above is a baseline for future comparisons.

### Container and endianness

**Verified:** this is an Amiga loadable hunk container, not an IFF `FORM`
preferences file. The format is big-endian for the 32-bit hunk fields and for
multi-byte action operands.

| Offset | Bytes | Interpretation |
| --- | --- | --- |
| `0x0000` | `00 00 03 F3` | `HUNK_HEADER` (`0x000003F3`) |
| `0x0004` | `00 00 00 00` | End of the resident-name list |
| `0x0008` | `00 00 00 01` | One hunk |
| `0x000C` | `00 00 00 00` | First hunk number |
| `0x0010` | `00 00 00 00` | Last hunk number |
| `0x0014` | `00 00 02 A7` | Hunk size: 679 longwords = 2,716 bytes |
| `0x0018` | `00 00 03 EA` | `HUNK_DATA` |
| `0x001C` | `00 00 02 A7` | Data length: 679 longwords |
| `0x0020` | payload begins | Packed DefIcons type stream |
| `0x0AB9` | `00` | Final `TYPE_END` |
| `0x0ABA-0x0ABB` | `00 00` | Padding to the 4-byte hunk boundary |
| `0x0ABC` | `00 00 03 F2` | `HUNK_END` |

The header is 32 bytes, followed by the 2,716-byte hunk payload and the
4-byte trailer:

```text
32 + (679 * 4) + 4 = 2,752 bytes
```

There are no hunk relocations or other segments.

### Overall payload layout

The payload is a packed, depth-first serialisation of a type tree:

```text
type-name NUL
action action-operand... action-operand...
ACT_END
[TYPE_DOWN_LEVEL or TYPE_UP_LEVEL control byte, when needed]
next type-name ...
TYPE_END
zero padding
```

There is no fixed-size record, record count, per-record length, offset table,
or pointer array in the file.

## B. File-type record structure

### Names

Each type starts with a conventional NUL-terminated byte string:

```text
ASCII type name + 00
```

The current parser allows printable bytes `0x20..0x7E` and rejects control
characters. Names in the sample include `project`, `sound`, `mp3`, `PicView`,
and `WordPerfect`.

### Recognition actions

Immediately after the name terminator is zero or more one-byte action codes.
Each action has its own operand layout, followed by the next action. A zero
action (`ACT_END`) terminates this type's action list.

```text
record = C-string(name), action*, 00
```

### Hierarchy controls

Hierarchy is encoded by control bytes *between* complete records:

| Control | Meaning |
| --- | --- |
| `01` | `TYPE_DOWN_LEVEL`: following records are children of the preceding type |
| `02` | `TYPE_UP_LEVEL`: return one level, then continue with a sibling of the preceding type's parent |
| `00` | `TYPE_END`: end of the complete type list |
| any other byte | First byte of the next sibling record, not a hierarchy operand |

Because names are C strings, a name cannot begin with bytes 0, 1, or 2 in
this encoding.

The parent transition around `sound` is visible in the sample:

| Offset | Bytes / meaning |
| --- | --- |
| `0x0020` | `project 00` at the root |
| `0x0028` | `00`, end of `project` actions |
| `0x0029` | `01`, descend; following type is a child of `project` |
| `0x002A` | `sound 00` |
| `0x0030-0x0031` | action `20`, then action terminator `00` |
| `0x0032` | `01`, descend; following type is a child of `sound` |
| `0x0033` | `8svx 00` |

`mp3` begins immediately after the completed `8svx` record. No control byte
appears between them, so `mp3` is a sibling of `8svx` and therefore another
child of `sound`. The children remain at that level until `TYPE_UP_LEVEL`
at `0x00E5`, after the `wav` record.

This matches the existing parser's ordered parent-index algorithm. It is
not a parent offset, parent pointer, or textual hierarchy path.

## C. MP3 example

### Complete record

The complete MP3 record is bytes `0x0041-0x0054`:

```text
0041  6d 70 33 00 05 23 3f 2e 6d 70 33 00 07 01 00 00
0051  02 ff fb 00
```

The decoded fields are:

| Offset(s) | Exact bytes | Verified interpretation |
| --- | --- | --- |
| `0x0041-0x0043` | `6D 70 33` | ASCII name `mp3` |
| `0x0044` | `00` | Name terminator |
| `0x0045` | `05` | `ACT_NAMEPATTERN`; recognition rules begin here |
| `0x0046-0x004B` | `23 3F 2E 6D 70 33` | ASCII `#?.mp3` |
| `0x004C` | `00` | Pattern terminator |
| `0x004D` | `07` | `ACT_OR` |
| `0x004E` | `01` | `ACT_MATCH` |
| `0x004F-0x0050` | `00 00` | Big-endian 16-bit match offset `0` |
| `0x0051` | `02` | Signed 8-bit length `+2` |
| `0x0052-0x0053` | `FF FB` | Two raw comparison bytes |
| `0x0054` | `00` | `ACT_END`; end of MP3 rules |

The next byte, at `0x0055`, is `A`, the first character of the next sibling
type `AIFF`. Thus `0x0054` ends only the action list, not the complete
hierarchy.

### Meaning

Scalos's compatible reader and writer call opcode `1` `ACT_MATCH`, with a
big-endian 16-bit offset, signed 8-bit length, and `abs(length)` raw bytes.
Opcode `5` is `ACT_NAMEPATTERN`, and `7` is `ACT_OR`. The on-disk MP3 entry
therefore represents:

```text
filename matches "#?.mp3"
OR
file bytes at offset 0 match FF FB
```

There is no separate Boolean `AND` action in this sample. Actions adjacent to
one another form one alternative and are evaluated conjunctively. `ACT_OR`
separates alternative condition groups. With this two-action arrangement,
there is one filename condition in the first alternative and one content
condition in the second.

The graphical editor calls the second condition "Contains the byte sequence
at offset 0". The binary does not encode an arbitrary search here. It uses
`ACT_MATCH`, meaning a fixed comparison at an explicit offset. The separate
`ACT_SEARCH` opcode scans for a sequence without a fixed offset.

### Parent

The MP3 definition begins at `0x0041`. Its parent is `sound`, encoded by the
stream state rather than bytes inside the MP3 record:

```text
0x002A sound
0x0032 01          TYPE_DOWN_LEVEL
0x0033 8svx        first sound child
0x0041 mp3         next sibling, still under sound
```

No parent name or parent index is stored in the MP3 record itself.

## D. Recognition opcode catalogue

### Opcodes present in the sample

Counts below cover all 124 records.

| Opcode | Name from corroborating source | Operand format | Count | Confidence / evidence |
| --- | --- | --- | ---: | --- |
| `0` | `ACT_END` | No operand | 124 | **Confirmed by sample and parser**: one per type action list |
| `1` | `ACT_MATCH` | `u16be offset`, `s8 length`, then `abs(length)` raw bytes | 116 | **Confirmed structurally** by many signatures; semantic name corroborated by Scalos |
| `2` | `ACT_SEARCH` | `s8 length`, then `abs(length)` raw bytes | 30 | **Confirmed structurally**; name and evaluator corroborated by Scalos |
| `3` | `ACT_SEARCHSKIPSPACES` | `s8 length`, then `abs(length)` raw bytes | 1 | **Confirmed structure; provisional evaluator wording** |
| `4` | `ACT_FILESIZE` | Four-byte value, interpreted as big-endian `u32` by current parser/Scalos writer | 1 | **Operand length confirmed; signed/comparison meaning unresolved** |
| `5` | `ACT_NAMEPATTERN` | NUL-terminated AmigaDOS pattern string | 48 | **Confirmed** by MP3 and repeated patterns |
| `6` | `ACT_PROTECTION` | `u32be mask`, `u32be expected masked value` | 2 | **Confirmed by Scalos; sample has exact 8-byte payloads** |
| `7` | `ACT_OR` | No operand | 44 | **Confirmed structure; semantics corroborated by Scalos evaluator** |
| `8` | `ACT_ISASCII` | No operand | 3 | **Strong corroboration** from Scalos; sample usage is consistent with text types |
| `20` (`0x14`) | `ACT_MACROCLASS` | No operand | 11 | **Confirmed structure and likely category fallback semantics** from Scalos |

No sample opcode outside `0, 1, 2, 3, 4, 5, 6, 7, 8, 20` was observed.

Scalos also defines file/device opcodes `10-14` (`ACT_DOSDEVICE`,
`ACT_DEVICENAME`, `ACT_CONTENTS`, `ACT_MINSIZEMB`, and `ACT_DOSTYPE`). Their
definitions are external evidence only; the AmigaOS sample does not verify
that a future DefIconsCLI reader should accept them.

### Representative evidence

#### Filename pattern

`mp3`, starting at `0x0045`:

```text
05 "#?.mp3" 00
```

#### Content signature at offset zero

`mp3`, starting at `0x004E`:

```text
01 00 00 02 FF FB
   \____/ ^^ \___/
   offset length  bytes
```

#### Content signature at a nonzero offset

`wav` at `0x00D8` has this action beginning at `0x00DC`:

```text
01 00 08 04 57 41 56 45
   offset=8  len=4  "WAVE"
```

The `01 00 08 04 WAVE` bytes require the four-byte sequence at file offset 8.

#### Implicit AND

`brush` begins at `0x0104`. Its actions are:

```text
010A  01 00 00 04 46 4f 52 4d  ; MATCH offset 0, "FORM"
0112  02 04 47 52 41 42        ; SEARCH length 4, "GRAB"
0118  00                      ; ACT_END
```

The absence of `ACT_OR` means these two conditions belong to one conjunctive
alternative.

`ftxt` similarly combines `FORM` at offset 0 and `FTXT` at offset 8. This is
evidence that the offset in an `ACT_MATCH` is absolute from the evaluator's
buffer origin, not an offset relative to the prior action.

#### Multiple OR alternatives

`gif` begins at `0x0119`:

```text
011D  01 00 00 06 GIF87a
0127  07
0128  01 00 00 06 GIF89a
0132  00
```

This is `MATCH "GIF87a" OR MATCH "GIF89a"` at offset zero.

`powerpacker` at `0x0335` contains six signature alternatives separated by
five `ACT_OR` bytes. The signs are `PP20`, `PP30`, `PP40`, `PX20`, `PX30`,
and `PX40`.

#### Search and case sensitivity

`uuencode` begins at `0x0383` and includes:

```text
02 FA "begin "       ; signed length -6
...
```

The negative signed length uses `abs(length)` for the payload size. Scalos
documents the sign as selecting case-insensitive matching for search actions.
The sample cannot independently prove the case-sensitivity contract, because
there is no file-evaluation result attached to it.

`amigaguide` demonstrates opcode `3`:

```text
03 F7 "@database"    ; signed length -9
```

Scalos calls this `ACT_SEARCHSKIPSPACES`: it scans, permitting leading
spaces, but stops at the first disqualifying non-space. That detailed
meaning is external corroboration, not independently observable in the
binary alone.

#### Protection

`script` has:

```text
06 00 00 00 40 00 00 00 40 00
```

Scalos decodes this as `(protection & 0x00000040) == 0x00000040`.
`loadmodule` uses the same form with mask and value `0x00000002`.

#### File size

`prefs` begins at `0x09BA`. Its file-size action is:

```text
04 FF FF FF E8
```

The four-byte operand is confirmed. It can be displayed as unsigned
`0xFFFFFFE8` or signed `-24`; both are presentationally possible for 32-bit
data. The Scalos writer uses the bytes as a 32-bit action argument and its
evaluator compares file size to that value, but this sample's value makes
that interpretation suspicious or version-dependent. The exact AmigaOS
editor meaning is therefore an open question.

#### ASCII and macroclass

The `ascii` record is:

```text
ascii 00 08 14 00
```

That is `ACT_ISASCII`, `ACT_MACROCLASS`, then `ACT_END`. This contradicts a
strict reading of the Scalos header comment saying `ACT_MACROCLASS` must be
the only action. The compatible evaluator treats macroclass as a node that
falls back to other siblings if no child matches. A read-only decoder should
therefore retain both actions rather than applying that comment as a
structural validity rule.

## E. External implementation findings

The most directly relevant implementation found is the
[AROS contrib Scalos tree](https://github.com/aros-development-team/contrib/tree/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos).
This is a Scalos implementation in an AROS-related repository; it is not
evidence that AROS's main Workbench natively owns or defines the format.

Relevant locations at that pinned revision:

- [`scalos/include/DefIcons.h`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/include/DefIcons.h):
  `ACT_*` numbers, `TYPE_*` values, `Magic`, and `TypeNode`.
- [`scalos/main/DefIcons.c`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/main/DefIcons.c):
  `InitTypeTree`, `AllocTypeNode`, `match`, and
  `DefIconsIdentifyProject`.
- [`scalos/Plugins/Prefs/FileTypes/DefIcons.c`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/Plugins/Prefs/FileTypes/DefIcons.c):
  the compatible hunk reader plus `WriteDefIconsPrefs`,
  `WriteDefIconsNodes`, and `WriteDefIconsActions`.
- [`scalos/Plugins/Prefs/FileTypes/DefaultDefIconsPrefs.c`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/Plugins/Prefs/FileTypes/DefaultDefIconsPrefs.c):
  a built-in payload table. It contains the same MP3 encoding as the
  supplied file (`05 #?.mp3 00 07 01 00 00 02 FF FB 00`), although its
  overall tree is not the same as this sample.

The external reader/writer strongly corroborates:

1. `ENV:deficons.prefs` is loaded with `LoadSeg`.
2. The loaded data payload is a packed type/action stream.
3. `WriteDefIconsPrefs` writes the exact 8-long hunk header observed here.
4. Multi-byte operands are emitted most-significant byte first.
5. Hierarchy uses `TYPE_DOWN_LEVEL` and `TYPE_UP_LEVEL`.
6. `ACT_MATCH` uses a 16-bit offset and signed-byte length.
7. `ACT_OR` ends a currently successful alternative; an unsuccessful
   alternative resets the evaluator for the actions after it.

### ReadFileTypes and WriteFileTypes

The functions `ReadFileTypes` and `WriteFileTypes` found in the Scalos
preferences plugin are **not** the binary DefIcons reader/writer:

- `ReadFileTypes` is in `scalos/Plugins/Prefs/FileTypes/ReadFtPrefs.c`.
- `WriteFileTypes` is in `scalos/Plugins/Prefs/FileTypes/WriteFtPrefs.c`.
- They process Scalos's separate textual file-type description files.
- `WriteDefIconsPrefs` is in the `DefIcons.c` source listed above.

### Differences and limitations

The external implementation and the supplied AmigaOS sample agree on every
opcode encoding observed in the sample. That is strong compatibility
evidence, but it is still not proof for unsupported or newer AmigaOS
versions. In particular:

- The external source is Scalos, not the AmigaOS DefIcons implementation.
- Device-related opcodes `10-14` do not occur in this sample.
- The external header's negative-length case-insensitive rule is not wholly
  reflected in every call site; the shown project evaluator applies
  `abs(length)` to `ACT_MATCH` before comparison.
- Scalos's exact handling of the sample's file-size value `0xFFFFFFE8` is
  questionable.
- The sample uses `ACT_ISASCII` together with `ACT_MACROCLASS`, despite a
  Scalos comment saying the macroclass should be the only action.

## F. Unknowns

1. **Earlier-fixture identity:** the project records an earlier 2,752-byte
   file but not its checksum, so byte identity cannot be proven.
2. **AmigaOS evaluator version:** the binary and Scalos show compatible
   encodings, but the authoritative AmigaOS evaluator was not available.
3. **File-size signedness/semantics:** `0xFFFFFFE8` is not adequately
   explained by an exact unsigned file-size comparison.
4. **Negative `ACT_MATCH` lengths:** the format stores signed length bytes,
   but the supplied sample has no negative `ACT_MATCH` length and the Scalos
   evaluator appears inconsistent with its own comment.
5. **Unsupported opcodes:** `10-14` are defined by Scalos but absent from the
   AmigaOS sample.
6. **Read buffer and bounds:** Scalos reads 480 bytes for project
   identification. That is an implementation detail, not a file-format
   limit.
7. **Filename-pattern parser semantics:** the sample preserves the AmigaDOS
   pattern text (`#?`, parentheses and alternation). A display command could
   show it without first evaluating or normalising it.
8. **Protection bit labels:** the numeric mask/value encoding is clear, but
   mapping it to user-facing Amiga protection labels requires an explicit
   AmigaDOS mapping.
9. **Macroclass details:** the sample contradicts one external structural
   comment; handling `ACT_MACROCLASS` as a retained flag is safer than
   enforcing "only action" during parsing.
10. **Relocation/other hunks:** this file has one data hunk and no
    relocations. The investigation does not generalise that to every prefs
    file.

## G. Recommendations for a read-only rules feature

The binary evidence is sufficient to prototype an informative, read-only
`INFO TYPE=mp3 RULES` display. It is not yet sufficient to claim complete
semantic compatibility with every DefIcons database.

Recommended changes, when explicitly authorised:

1. Extend `DeficonType` to reference or own a bounded list of parsed actions.
2. Define a tagged action structure rather than placing raw pointer arithmetic
   in command-output code.
3. Retain the original action code and operand byte ranges so unsupported
   values can be shown safely.
4. Decode `ACT_MATCH`, `ACT_SEARCH`, `ACT_SEARCHSKIPSPACES`,
   `ACT_NAMEPATTERN`, `ACT_OR`, `ACT_ISASCII`, `ACT_MACROCLASS`, and
   `ACT_PROTECTION` using the confirmed formats above.
5. Decode `ACT_FILESIZE` as a raw 32-bit value first. Do not invent an
   inequality or signed interpretation for user output until that behaviour
   is validated.
6. Keep the rule evaluator separate from the display representation. A
   display command needs to show `A AND B OR C`; it need not execute
   identification logic.
7. Continue rejecting malformed/truncated lengths before every operand read.
8. Add focused tests from the byte-accurate MP3 record, a nonzero-offset
   match, implicit AND, OR, negative search length, protection bits, and the
   final file padding.
9. Treat opcode `10-14` as explicitly unsupported until a sample proves
   their AmigaOS use and expected display text.
10. Preserve 68000 compatibility: fixed-width integers, no hosted runtime or
    external dependency, bounded allocations, and byte-wise parsing.

No rule writing should be inferred from this read-only decoder. A future
writer would need additional validation of ordering, hunk generation, every
action's UI terminology, and semantic round trips through the real
Preferences editor.

## Conclusion

The MP3 rule is now byte-resolved. Type `mp3` starts at file offset `0x0041`;
its name is a NUL-terminated C string; it is a `sound` child because of the
preceding depth-first hierarchy control byte. The rules occupy
`0x0045-0x0054` and encode:

```text
NAMEPATTERN "#?.mp3"
OR
MATCH offset 0, length 2, bytes FF FB
END
```

The binary representation and the external Scalos implementation agree
exactly for this record. The remaining work for a read-only `INFO ... RULES`
feature is chiefly parser-data retention, safe rendering, and resolving the
few semantic ambiguities listed under Unknowns.

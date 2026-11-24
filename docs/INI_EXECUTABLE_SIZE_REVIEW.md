# INI executable size review

Date: 24 November 2026  
Target: Motorola 68000, VBCC 2022-04-28, production `-O2 -size`

## Conclusion

The INI executable is not unexpectedly large because of a JSON-sized
dependency hidden in `deficons_ini.c`. Most of the module is active strict INI
parsing, record construction, and export formatting.

The production exchange reduction is real:

| Linked CODE | JSON | INI | Change |
|---|---:|---:|---:|
| Export + import implementation | 19,924 B | 14,240 B | -5,684 B |
| Complete executable | 116,540 B | 110,732 B | -5,808 B |

INI is 5,684 bytes smaller than the two JSON exchange modules, but the
remaining 14,240-byte module still has two substantial sides:

- strict import, 9,252 B;
- export and status reporting, 4,988 B.

There is some real duplication and avoidable machine data. The best measured
source-level opportunity is consolidation of repeated string literals; the
largest single removable region is the exporter's second database validation
pass, but retaining it is a safety/ownership decision rather than a trivial
compiler cleanup.

## Largest linked contributors

Sizes below are linked address spans from
[`ini-production-v0.8.0.map`](link-maps/ini-production-v0.8.0.map). Spans
include each function's local string literals and alignment where VBCC emits
them beside the function, so they are not additive to the separate string
total.

| Region | Linked size | Comment |
|---|---:|---|
| `parse_rule` | 3,212 B | Largest contributor: ten opcodes, distinct operands, bounds/error paths, and cleanup |
| `deficons_ini_import_type` | 2,548 B | Strict section/property state machine and final record creation |
| `validate_database` | 1,120 B | Complete second walk of an already parsed database |
| `output_rule` | 632 B | Operand-specific export formatting for all ten opcodes |
| `output_type` | 564 B | Section, name/parent, and action iteration |
| `deficons_ini_status_message` | 488 B | Dispatch table plus ten diagnostic strings |
| `append_action` | 480 B | Buffer growth, action ordering, END/OR checks, and record limits |
| `decode_text` | 440 B | Quoted text and `\xNN` decoding |
| `cursor_field` | 404 B | Comma splitting with quote/escape awareness |
| `next_line` | 348 B | LF/CRLF, NUL, line count, and line-length checks |
| `parse_decimal` | 280 B | Signed/unsigned ranges with overflow checks |
| `action_size` | 244 B | Reimplements binary-action walking for export |

## Why the module remains large

### Necessary functionality

Most importer code is justified by the production contract:

- exact section/property order, duplicate detection, and strict `Scope=Type`;
- all existing recognition opcodes and operand widths;
- signed -128 handling without a compiler library conversion;
- 16-bit and 32-bit bounds with overflow rejection;
- lossless hex byte and quoted-text handling;
- NUL rejection and printable type-name enforcement;
- action count, line, operand, and record limits;
- terminal `END`, invalid `OR`, and rule-number checks;
- allocation-failure cleanup and precise status/field reporting.

The merge path reparses the generated record with the existing binary parser,
but that does not make the import grammar redundant. The INI parser must map
human-readable fields to binary operands and report which source field is
wrong. The binary parser cannot recover malformed INI intent after a failed
conversion.

The exporter is also larger than a simple “print fields” loop because it must
walk variable-length binary actions, safely decode signed lengths, quote text,
convert arbitrary 32-bit values without `printf`, and write through a callback
without partial-success reporting bugs.

### Duplicated validation

`validate_database` repeats checks already performed when
`DeficonsDatabase` is created:

- validation cookie and raw/header bounds;
- hunk sizes and terminal hunk;
- record offsets, names, actions, END position, transitions, and payload
  padding.

This is reachable defensive code, not dead code. It costs 1,120 linked bytes
inside the module. In a disposable build that removed the routine and its two
call sites, the final executable fell from 110,732 to 109,556 bytes: a measured
**1,176-byte saving** including call-site code.

That reduction should not be implemented blindly. It is worth only if the
project explicitly establishes the `DefIconsDatabase` parser-ownership
invariant as the export safety guarantee. A smaller cookie/pointer sanity check
could retain a useful defensive boundary while removing most of the repeat
walk.

The exporter-only `action_size` additionally duplicates the binary parser's
action-stream traversal in another form. It is about 244 bytes and is needed
for export; sharing a public action-walker could remove a small amount, but the
API and parser changes are unlikely to pay for themselves at this size.

### Strings and error machinery

VBCC emits 136 separate C string objects in the INI CODE hunk, totaling
1,868 bytes after four-byte alignment. Identical field strings are not merged:
for example, `Rule.NAMEPATTERN` occurs four times and
`Rule.MATCH.bytesHex` occurs three times.

An aggressive disposable experiment that used one constant for every repeated
literal reduced the executable by **696 bytes**, to 110,036 bytes. This is
strong evidence that string deduplication exists, but turning every repeated
comma and field label into a named constant would make the source noisier.
A restrained subset of long diagnostic-field constants is the useful scope.

The distinct statuses and field names remain valuable. They are used by the
command-line diagnostics and the existing tests; removing the status
distinctions would change observable failure categories.

### Compiler, inlining, and dependencies

VBCC inlines `strlen`, `memcpy`, and `memset` loops where it sees a gain.
Generated assembly contains repeated loop epilogues, particularly in
`set_error`, record construction, and output, but the largest regions are
control flow and not a runaway inliner:

- the current `-O2 -size` INI object is the 14,240-byte linked region;
- `-O3 -size` saved only **36 bytes**;
- compiling only `deficons_ini.c` with `-O1 -size` saved **288 bytes**;
- speed-oriented `-O2` cost 120 bytes;
- speed-oriented `-O3` cost 20,604 bytes.

There was no measurable benefit from linker garbage collection.
`-gc-all` produced a byte-identical 110,732-byte executable because VBCC emits
the Amiga HUNK object as whole CODE sections.

No new runtime-library family was introduced by INI. The link still selects
the same allocator, stdio, integer and 64-bit helpers as the JSON build.
`memchr` and `memcmp` were both selected in the JSON baseline; the current
adjacent library members are only 44 and 60 bytes. Removing INI's `memchr` call
is therefore not a useful way to remove a major dependency.

All production INI entry points are used. No unused INI function was found.

## Previously identified 2,044 bytes of unreachable code

The earlier 2,044-byte total does not remain as accurate unreachable-code
classification.

Three unreferenced compatibility wrappers are still present:

| Symbol | Linked span |
|---|---:|
| `deficons_compatibility_status_message` | 264 B |
| `deficons_compatibility_check_record` | 32 B |
| `deficons_compatibility_check_raw` | 28 B |
| **Total still unreachable** | **324 B** |

The previously included 1,720-byte `icon_clone_run_with_roots` span is
**reachable production code**. Generated production assembly has a direct call
from `icon_clone_run` to `icon_clone_run_with_roots`; the executable retains
one body, and tests are not the reason it exists. Therefore it should not be
counted as a 1,720-byte removable duplicate.

The 324-byte wrappers are retained because whole HUNK CODE sections cannot be
garbage-collected. Removing or making the compatibility wrappers test-only
is low risk only if the public header/API use by external consumers is not
considered supported.

## Ranked quick opportunities

| Rank | Opportunity | Measured or bounded saving | Risk / value |
|---:|---|---:|---|
| 1 | Deduplicate only the long repeated diagnostic field literals | Up to 696 B; full aggressive experiment saved 696 B | Low runtime risk, but source-cleanliness tradeoff; implement selectively |
| 2 | Remove export `validate_database` after formally relying on parser-owned database invariants | 1,176 B measured | Largest saving, but weakens defense against corrupted/misconstructed API objects; decide explicitly |
| 3 | Remove production copies of the three unreferenced compatibility wrappers | 324 B linked span | Low risk if no external API guarantee; straightforward |
| 4 | Compile only `deficons_ini.c` with `-O1 -size` | 288 B measured | Pure build change, but a 0.26% executable saving is probably not worth special-casing |
| 5 | Raise optimization of this module to `-O3 -size` | 36 B measured | Not worth the build variation |
| 6 | Add section-level garbage collection or split files into more translation units | 0 B with current HUNK layout | Not worth it without a verified per-function-section toolchain path |

## Assessment

The present 110,732-byte executable is largely justified. The implementation
has already removed 5,684 bytes of exchange CODE compared with JSON while
preserving strict validation and lossless binary behavior. No large hidden
JSON parser, unused INI function, runtime library regression, or 2,044-byte
dead block remains.

The only changes clearly worth considering are:

1. selective deduplication of repeated long diagnostic literals if the
   resulting constants improve consistency as well as size;
2. removal of the three genuinely unused compatibility wrappers;
3. a policy decision on whether the export path needs to distrust a database
   created and validated by the production parser.

The 1,176-byte validation saving is the one potentially material result, but
readability and production safety favor retaining it until ownership of
`DeficonsDatabase` is made explicit. The 36- and 288-byte compiler variants
should not override the consistent, understandable production flags solely
for size.

# DefIcons Technical Reference: Research and Evidence Index

**Companion to:**
[Amiga DefIcons: A Technical Reference](../DefIcons_Technical_Reference.md)  
**Edition:** 1.1  
**Date:** 4 December 2026

This index records where the public reference's claims came from, which
historical statements were superseded and what remains unverified. It is an
index, not an additional operating-system specification.

## 1. Evidence labels

| Label | Meaning in the reference |
|---|---|
| **D** | Officially documented behaviour |
| **S** | Source-code verified in a named compatible implementation |
| **B** | Binary fixture verified |
| **H** | Host regression or offline test |
| **W** | WinUAE native acceptance |
| **P** | Physical Amiga acceptance |
| **I** | Inference from several observations |
| **U** | Unresolved or insufficiently tested |

## 2. Production and reverse-engineering boundary

The public document intentionally separates:

- AmigaOS, AmigaDOS and icon.library behaviour;
- compatible implementation behaviour;
- bytes present in fixtures;
- native observations; and
- DefIconsCLI-specific policy or diagnostics.

DefIconsCLI policy examples that are **not** format rules include global
type-name uniqueness, the 128 KiB database limit, 512-type and 128-generation
limits, printable type-name restrictions, duplicate ToolType refusal,
protected NewIcons graphical keys and APPLY/SAVE transaction semantics.
The 80-character escaped-operand ceiling is also a DefIconsCLI compatibility
policy, not a proven native format limit.

## 3. Claim map

| Claim ID | Public-reference claim | Evidence | Repository evidence |
|---|---|---|---|
| C01 | DefIcons preferences are an Amiga loadable Hunk container, not outer IFF | **B, H** | [`DEFICONS_BINARY_FORMAT_INVESTIGATION.md`](../DEFICONS_BINARY_FORMAT_INVESTIGATION.md), [`src/deficons_parser.c`](../../src/deficons_parser.c), [`tests/test_parser.c`](../../tests/test_parser.c) |
| C02 | Common framing is one `HUNK_DATA` or `HUNK_CODE` payload with `HUNK_HEADER` and `HUNK_END` | **B, S, H** | [`DEFICONS_FORMAT_COMPATIBILITY.md`](../DEFICONS_FORMAT_COMPATIBILITY.md), [`src/deficons_parser.c`](../../src/deficons_parser.c), [`tests/test_format_compatibility.c`](../../tests/test_format_compatibility.c) |
| C03 | Hunk and multi-byte fields are big-endian; records themselves are unaligned | **B, S, H** | [`DEFICONS_BINARY_FORMAT_INVESTIGATION.md`](../DEFICONS_BINARY_FORMAT_INVESTIGATION.md), [`src/deficons_serializer.c`](../../src/deficons_serializer.c), Scalos writer below |
| C04 | A type is a NUL-terminated printable name, action stream, `ACT_END`, optional hierarchy controls | **B, S, H** | [`src/deficons_parser.c`](../../src/deficons_parser.c), [`tests/test_parser.c`](../../tests/test_parser.c), [`tests/test_serializer.c`](../../tests/test_serializer.c) |
| C05 | `TYPE_DOWN_LEVEL` and `TYPE_UP_LEVEL` encode a depth-first tree between records | **B, S, H, W** | [`DEFICONS_BINARY_FORMAT_INVESTIGATION.md`](../DEFICONS_BINARY_FORMAT_INVESTIGATION.md), [`src/deficons_parser.c`](../../src/deficons_parser.c), [`HIERARCHICAL_DATABASE_MANAGEMENT_IMPLEMENTATION_REPORT.md`](../../HIERARCHICAL_DATABASE_MANAGEMENT_IMPLEMENTATION_REPORT.md) |
| C06 | No parent index or parent name is stored in a child record | **B, H** | `C04` sources; 124-type fixture walk |
| C07 | Sibling source order is preserved and semantically significant | **S, B, H** | [`DEFICONS_SERIALIZER_DESIGN.md`](../DEFICONS_SERIALIZER_DESIGN.md), [`tests/test_serializer.c`](../../tests/test_serializer.c), Scalos `DefIconsIdentifyProject` |
| C08 | Adjacent actions are conjunctive; `ACT_OR` separates alternatives | **B, S** | MP3, GIF and BRUSH examples in [`DEFICONS_BINARY_FORMAT_INVESTIGATION.md`](../DEFICONS_BINARY_FORMAT_INVESTIGATION.md); Scalos evaluator |
| C09 | Parent rules gate child rules | **W, P** | [`A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md`](../../A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md), [`PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md`](../../PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md) |
| C10 | Core action operand boundaries | **B, S, H** | [`src/deficons_parser.c`](../../src/deficons_parser.c), [`src/deficons_ini.c`](../../src/deficons_ini.c), [`tests/test_rule_lengths.c`](../../tests/test_rule_lengths.c) |
| C11 | Negative search length means case-insensitive matching in compatible Scalos | **S** | Pinned Scalos [`DefIcons.h`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/include/DefIcons.h) and [`DefIcons.c`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/main/DefIcons.c) |
| C12 | `ACT_FILESIZE` means an exact 32-bit size comparison in compatible Scalos | **S; U for edge values** | Scalos evaluator, suspicious `0xFFFFFFE8` value discussed in [`DEFICONS_BINARY_FORMAT_INVESTIGATION.md`](../DEFICONS_BINARY_FORMAT_INVESTIGATION.md) |
| C13 | `ACT_MACROCLASS` is a category/fallback concept but comments and fixtures conflict on "only action" | **S, B** | Scalos `DefIcons.h`; `ascii ISASCII MACROCLASS END` in OS 3.2 fixture |
| C14 | Opcodes 10-14 exist in AROS/Scalos fixtures | **B, S, H** | [`DEFICONS_FORMAT_COMPATIBILITY.md`](../DEFICONS_FORMAT_COMPATIBILITY.md), [`tests/test_format_compatibility.c`](../../tests/test_format_compatibility.c), Scalos source |
| C15 | Historical core fixtures share framing, core opcodes and tree grammar | **B, H** | Eight fixture matrix in [`DEFICONS_FORMAT_COMPATIBILITY.md`](../DEFICONS_FORMAT_COMPATIBILITY.md) |
| C16 | Repeated names cause DefIconsCLI rejection but are not proven malformed format data | **B, H** | [`DEFICONS_FORMAT_COMPATIBILITY.md`](../DEFICONS_FORMAT_COMPATIBILITY.md), global-uniqueness check in [`src/deficons_parser.c`](../../src/deficons_parser.c) |
| C17 | OS 3.2 and the DefIconsCLI baseline are distinct 2,752-byte samples | **B** | Different fixture hashes in section 5 below |
| C18 | AmigaOS 3.2 can identify through icon.library V47 global hook tags | **D, W** | [`src/deficons_test_amiga.c`](../../src/deficons_test_amiga.c), [`NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md`](../NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md) |
| C19 | Identify-only should not be confused with a provider returning an icon | **W** | `deficons_test_identify_amiga()` in [`src/deficons_test_amiga.c`](../../src/deficons_test_amiga.c) |
| C20 | A native type can be reported independently from generated icon metadata | **W, P** | [`src/deficons_test_amiga.c`](../../src/deficons_test_amiga.c), [`FILE_RECOGNITION_FIXTURES_IMPLEMENTATION_REPORT.md`](../../FILE_RECOGNITION_FIXTURES_IMPLEMENTATION_REPORT.md) |
| C21 | Tested corrected database changes activated immediately | **W, P** | [`A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md`](../../A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md), [`PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md`](../../PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md) |
| C22 | Exact AmigaOS 3.2 reload mechanism remains unresolved | **U** | Same acceptance reports; compatible Scalos source provides a source-verified but non-authoritative comparison |
| C23 | Default icons are selected for the type and then inherited from ancestors | **S, W, P** | Scalos `ReturnDefIconObj`; [`FILE_RECOGNITION_FIXTURES_IMPLEMENTATION_REPORT.md`](../../FILE_RECOGNITION_FIXTURES_IMPLEMENTATION_REPORT.md) |
| C24 | Explicit adjacent icons differ from generated defaults | **D, W** | [Icon Library documentation](https://wiki.amigaos.net/wiki/Icon_Library), [`NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md`](../NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md) |
| C25 | DiskObjects carry Default Tool, ToolTypes, stack, type and imagery | **D, W** | [Icon Library documentation](https://wiki.amigaos.net/wiki/Icon_Library), Phase 2C Information-window acceptance |
| C26 | NewIcons graphical `IM1`-`IM8` data is not ordinary application metadata | **B, W** | [`DEFAULT_ICON_MANAGEMENT_PHASE2_IMPLEMENTATION_REPORT.md`](../../DEFAULT_ICON_MANAGEMENT_PHASE2_IMPLEMENTATION_REPORT.md), [`src/icon_tooltypes.c`](../../src/icon_tooltypes.c), recognition icon fixtures |
| C27 | ENV is current preferences; ENVARC is persistent preferences | **D** | [Preferences documentation](https://wiki.amigaos.net/wiki/Preferences) |
| C28 | AmigaOS 3.2 external hardlink provides copy-on-demand ENV loading | **D, W, P** | [AmigaOS 3.2 FAQ 13.4](https://aminet.net/docs/help/AmigaOS_3.2-FAQ.txt), [`DefIconsCli_ENV_ENVARC_Design_Notes.md`](../DefIconsCli_ENV_ENVARC_Design_Notes.md) |
| C29 | `RAM:Disk.info` soft link is distinct from `ENV:` external hardlink | **B, I** | Startup-sequence evidence indexed in [`DefIconsCli_ENV_ENVARC_Design_Notes.md`](../DefIconsCli_ENV_ENVARC_Design_Notes.md) |
| C30 | Reading through lazy ENV can materialise a file; visible active state is not proof of prior RAM residency | **W, P** | [`DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md`](../../DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md), [`DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md`](../../DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md), [`PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md`](../../PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md) |
| C31 | APPLY may be session-only; SAVE to active and persistent can survive reboot | **W, P** | Phase 2C, Phase 2D, Phase 3A and 3B acceptance reports |
| C32 | Lazy active writes can collide through an external hardlink and yield DOS 203 | **W, P** | Phase 2 and Phase 2D reports; [`CHANGELOG.md`](../../CHANGELOG.md) |
| C33 | `Window/Update` refreshed generated WinUAE icons immediately | **W** | [`DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md`](../../DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md) |
| C34 | Physical blank-drawer result does not establish a Workbench defect | **U** | [`A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md`](../../A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md), [`DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md`](../../DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md) |
| C35 | Workbench Information metadata matched generated icon metadata | **W** | Phase 2C acceptance report, section 18 |
| C36 | `pr_WindowPtr=-1` returns DOS errors instead of opening requesters | **D, W, P** | [AmigaDOS Data Structures](https://wiki.amigaos.net/wiki/AmigaDOS_Data_Structures), [`src/deficons_requester.c`](../../src/deficons_requester.c), [`CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md`](../../CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md) |
| C37 | Requester suppression is process-local and must restore the prior value | **D, W, H** | same as C36; nested native test recorded in requester report |
| C38 | Byte identity, semantic equality, structural validity and native recognition are distinct | **H, W, P** | [`PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md`](../../PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md), parser and native reports |
| C39 | Staging and rollback improve recovery but do not guarantee power-loss atomicity | **H, W, I** | Transaction reports and fault probes; no evidence of hardware-level atomicity |
| C40 | OS 4.1 `country` has 42 raw bytes, 132 escaped characters and a 156-character investigated formatted description | **B, H** | [`DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md`](../DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md), [`DEFICONS_OS32_EDITOR_RULE_INVENTORY.json`](../DEFICONS_OS32_EDITOR_RULE_INVENTORY.json), [`tests/test_compatibility.c`](../../tests/test_compatibility.c), OS 4.1 fixture |
| C41 | The 42-byte `country` rule is structurally ordinary but may expose an OS 3.2 editor display-state compatibility issue | **B, H, I; U for root cause** | Original crash investigation and controlled Advanced Settings observations; no retained native debugger trace or editor source establishes a buffer overflow |
| C42 | DefIconsCLI's 80-character boundary accepts exactly 80 and rejects greater escaped lengths | **H, W** | Limit constant in [`src/deficons_compatibility.h`](../../src/deficons_compatibility.h); calculation in [`src/deficons_compatibility.c`](../../src/deficons_compatibility.c); boundary tests in [`tests/test_compatibility.c`](../../tests/test_compatibility.c); native exact-80 editor pass in [`NATIVE_INI_REGRESSION_REPORT.md`](../NATIVE_INI_REGRESSION_REPORT.md) |
| C43 | The guard applies to each variable data operand, not the complete rule or database total | **H** | `action_details()`, `escaped_length()` and `check_action_stream()` in [`src/deficons_compatibility.c`](../../src/deficons_compatibility.c); independent-OR test in [`tests/test_compatibility.c`](../../tests/test_compatibility.c) |
| C44 | DELETE/REPLACE can repair an unsafe targeted record if the final database passes compatibility validation | **H, W** | [`docs/DEFICONS_MERGE_DESIGN.md`](../DEFICONS_MERGE_DESIGN.md), `validate_destination_structure()` and final parse/compatibility checks in [`src/deficons_merge.c`](../../src/deficons_merge.c), native boundary report |
| C45 | The historical `0x02` terminal byte is a hierarchy ascent at `0x0AB8`, not padding | **B, H** | [`src/deficons_parser.c`](../../src/deficons_parser.c), direct bytes from `tests/DefIconsSetting` and the canonical serializer |
| C46 | Historical external replacement reportedly caused lharc -> project -> lharc recognition and DefIcons reload activity | **Reported historical; U for retained script/log** | [`NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md`](../NATIVE_IDENTIFICATION_IMPLEMENTATION_REPORT.md) references previous target evidence; the handover names a missing `DEFICONS_INTEGRATION_INVESTIGATION.md`; no matching file or Git history was retained |

## 4. Exact source locations

### 4.1 Container parser and serializer

| Concern | Source |
|---|---|
| Hunk constants, `u32be`, resident names, hunk count, action skipping, hierarchy reconstruction | [`src/deficons_parser.c`](../../src/deficons_parser.c) |
| Owned raw data, raw records, payload and hunk offsets | [`src/deficons_parser.h`](../../src/deficons_parser.h) |
| Output sizing, prefix copying, payload serialisation, padding and HUNK_END | [`src/deficons_serializer.c`](../../src/deficons_serializer.c) |
| Independent action and hierarchy design notes | [`docs/DEFICONS_SERIALIZER_DESIGN.md`](../DEFICONS_SERIALIZER_DESIGN.md) |
| Compatibility scanner for core and extension operands | [`src/deficons_compatibility.c`](../../src/deficons_compatibility.c) |
| 80-character editor-policy constant and report fields | [`src/deficons_compatibility.h`](../../src/deficons_compatibility.h) |
| Compatibility repair validation for DELETE/REPLACE | [`src/deficons_merge.c`](../../src/deficons_merge.c) and [`docs/DEFICONS_MERGE_DESIGN.md`](../DEFICONS_MERGE_DESIGN.md) |

### 4.2 Native integration

| Concern | Source |
|---|---|
| Global hook query and identify-only tags | [`src/deficons_test_amiga.c`](../../src/deficons_test_amiga.c) |
| Generated icon metadata and named defaults | [`src/deficons_test_amiga.c`](../../src/deficons_test_amiga.c) |
| ENV/ENVARC icon probing and scope resolution | [`src/icon_resolver_amiga.c`](../../src/icon_resolver_amiga.c) |
| Process-local DOS requester suppression | [`src/deficons_requester.c`](../../src/deficons_requester.c) |
| ToolType classification, including NewIcons payload handling | [`src/icon_tooltypes.c`](../../src/icon_tooltypes.c) |

### 4.3 Host and native tests

| Test | Coverage |
|---|---|
| [`tests/test_parser.c`](../../tests/test_parser.c) | Known actions, header failures, truncation, hierarchy, names and sample count |
| [`tests/test_serializer.c`](../../tests/test_serializer.c) | Byte round trip, names, parents, actions, tree shapes and padding |
| [`tests/test_format_compatibility.c`](../../tests/test_format_compatibility.c) | Eight historical fixture outcomes and generated corruption |
| [`tests/test_rule_lengths.c`](../../tests/test_rule_lengths.c) | Core/extension operand lengths and editor-safe rule data |
| [`tests/test_compatibility.c`](../../tests/test_compatibility.c) | Exact 79/80/81 boundaries, every byte escape weight, OR independence, all historical fixtures and `country` 42/132 evidence |
| [`tests/test_ini.c`](../../tests/test_ini.c) | Supported INI actions, ordering and validation |
| [`tests/native/test_requester_suppression.c`](../../tests/native/test_requester_suppression.c) | Native process-window state |
| [`tests/run_recognition_winuae.py`](../../tests/run_recognition_winuae.py) | Recognition fixture baseline and native checks |

## 5. Binary fixtures

### 5.1 Pinned historical matrix

| Fixture | Size | Full SHA-256 |
|---|---:|---|
| [`OS3.2/deficons.prefs`](../../tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs) | 2,752 | `F9167DE6EE7E54D4677A456FEB7E22DA1E6AC29474A6D17828D6D2EDB1442569` |
| [`OS3.9/deficons.prefs`](../../tests/fixtures/DefIconsVersions/OS3.9/deficons.prefs) | 3,164 | `492A204E2D04233EB50A282D82E32CA448E7F9B4C21D4FE8C396E0454394504D` |
| [`4.0/DefIcons.prefs`](../../tests/fixtures/DefIconsVersions/4.0/DefIcons.prefs) | 2,256 | `52D324410B59F800A5D51DF385434D69D41BB4F2F1DACED66922A4051C0432B8` |
| [`4.1/DefIcons.prefs`](../../tests/fixtures/DefIconsVersions/4.1/DefIcons.prefs) | 4,932 | `226777B68703FF259492DB03C067F5086D0A181B36BDA9DC9DE3CB5A0D3991EC` |
| [`DefIcons44/deficons.prefs`](../../tests/fixtures/DefIconsVersions/DefIcons44/deficons.prefs) | 3,132 | `B63715C265037CCBCA7448CE9A41435366C9C17204D849F0F6C03DF72B405353` |
| [`NewIconsV4/deficons.prefs`](../../tests/fixtures/DefIconsVersions/NewIconsV4/deficons.prefs) | 2,264 | `FCF8636B4030DAD081B50AAAB6CEE5FEC5EB5718D5DB3B8DFFDB0003C6850D1F` |
| [`Aros/deficons.prefs`](../../tests/fixtures/DefIconsVersions/Aros/deficons.prefs) | 3,944 | `39D9DE9D794C520E9BA687F99D2687A67FE38CC843E4602837D300DEBAD0A850` |
| [`scalos/deficons.prefs`](../../tests/fixtures/DefIconsVersions/scalos/deficons.prefs) | 3,944 | `39D9DE9D794C520E9BA687F99D2687A67FE38CC843E4602837D300DEBAD0A850` |

The final two fixtures are byte-identical, not independent variants.

### 5.2 Pinned native recognition baseline

| Fixture | Size | Full SHA-256 |
|---|---:|---|
| [`68000/deficons-124.prefs`](../../tests/fixtures/68000/deficons-124.prefs) | 2,752 | `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA` |

This baseline matched the installed WinUAE active database used by the native
recognition-fixture run. It is distinct from
`DefIconsVersions/OS3.2/deficons.prefs`.

### 5.3 Recognition payloads and icons

- [`tests/fixtures/manifest.csv`](../../tests/fixtures/manifest.csv)
- [`tests/fixtures/README.md`](../../tests/fixtures/README.md)
- [`tests/fixtures/SOURCES.md`](../../tests/fixtures/SOURCES.md)
- [`tests/fixtures/winuae-baseline.json`](../../tests/fixtures/winuae-baseline.json)

The generated media and icon payloads are documented as locally created and
CC0 in `SOURCES.md`. Original project database fixtures and third-party
historical binaries have separate provenance and licence considerations.

## 6. Native and physical acceptance reports

| Report | Main evidence |
|---|---|
| [`FILE_RECOGNITION_FIXTURES_IMPLEMENTATION_REPORT.md`](../../FILE_RECOGNITION_FIXTURES_IMPLEMENTATION_REPORT.md) | Fourteen WinUAE recognition files, generated icons and host checks |
| [`DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md`](../../DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT.md) | Classic/NewIcons/Colour, ToolTypes, lazy ENV, reboot, Workbench visual and Information dialog |
| [`DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md`](../../DEFAULT_ICON_MANAGEMENT_A600_PHASE2D_ACCEPTANCE_REPORT.md) | Physical lazy ENV, DOS 203 discovery and limits of physical visual evidence |
| [`A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md`](../../A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md) | Parent gating, filename/content rules, immediate activation and persistence |
| [`CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md`](../../CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md) | `pr_WindowPtr`, unavailable-volume diagnostics and native task cleanup |
| [`PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md`](../../PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md) | Exact icon backup, semantic database reconstruction and padding |
| [`PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md`](../../PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md) | Corrected physical rule, database restoration and persisted outcomes |
| [`docs/A600_ROLLBACK_REPORT.md`](../A600_ROLLBACK_REPORT.md) | Physical ENV materialisation, backups, hashes and inheritance |
| [`docs/DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md`](../DEFICONS_OS32_EDITOR_CRASH_INVESTIGATION.md) | OS 3.2 editor crash controls, exact `catalog`/`country` bytes, escaped-length inventory, hypotheses and 80-character policy |
| [`docs/DEFICONS_OS32_EDITOR_RULE_INVENTORY.json`](../DEFICONS_OS32_EDITOR_RULE_INVENTORY.json) | Machine-readable raw, escaped and formatted rule lengths for all eight fixtures |
| [`docs/NATIVE_INI_REGRESSION_REPORT.md`](../NATIVE_INI_REGRESSION_REPORT.md) | Exact-80 native editor round trip and targeted repair of a 128-character rule |

## 7. Historical inconsistencies resolved

### 7.1 2,765 bytes versus 2,752 bytes

Early handover notes mention 2,765 bytes and 2,752 bytes as separate historical
samples. The retained 124-type fixture in this repository is exactly 2,752
bytes. No repository evidence supports presenting 2,765 as the current fixture
length.

### 7.2 Same size does not mean same database

Two 2,752-byte OS 3.2 fixtures exist with different SHA-256 hashes:

- the historical compatibility fixture; and
- the pinned DefIconsCLI/WinUAE recognition baseline.

The handover and reports are consistent once these two specimens are kept
separate. An offline byte comparison found 1,971 differing positions, so the
samples are not merely two copies with one padding-byte difference.

### 7.3 Parent/child rule that "did not activate"

The original `phase2dprobe` rule was not blocked by stale runtime state or
invalid serialisation. It was a valid filename rule placed below `ascii`.
The opaque binary payload failed the parent predicate, making the child
unreachable. The corrected `project` parent activated immediately.

### 7.4 Duplicate names are not automatically corruption

The tolerant compatibility walk consumed all bytes in seven historical
fixtures. Production rejected several on duplicate exact names. This is a
lookup/identity restriction, not proof of malformed hierarchy encoding.

### 7.5 ENV absence is not archive absence

On the tested AmigaOS 3.2 external-hardlink topology, an absent physical
`ENV:Sys` entry did not mean the matching `ENVARC:Sys` icon was unavailable.
Opening through `ENV:` could materialise it. This supersedes any model that
required complete eager `ENV:` copying or treated directory listing as a
non-materialising probe.

### 7.6 Native recognition did not equal Workbench appearance

A valid `TEST` result, an open Workbench drawer and a visible icon are separate
evidence. The WinUAE visual matrix established `Window/Update`; the physical
blank-drawer and screenshot problem remained unresolved and was not used to
infer a Workbench bug.

### 7.7 Full INI reconstruction canonicalised final hierarchy ascent

The 124-type DefIconsCLI baseline reconstructed from INI was semantically
complete and natively usable, but not byte-identical to that baseline. Direct
inspection places the historical `02` (`TYPE_UP_LEVEL`) at file offset
`0x0AB8`, followed by the `TYPE_END` zero at `0x0AB9` and zero alignment
padding. Canonical reconstruction omitted the redundant final ascent, moving
the terminator and increasing padding. The retained Phase 3A report's `0xAB9`
location is one byte late. This is semantic equivalence, not byte
preservation, and is separate from the larger differences between the two
historical OS 3.2 fixtures.

### 7.8 The 4.1 country crash did not establish a fixed native buffer size

The retained investigation verifies `country` as 42 raw bytes, 132 escaped
characters and 156 characters in the investigation's complete formatted
description. It also records a 20 November Advanced Settings reproduction with
controlled NUL-heavy operands. It does not retain the original `8100 0005`
trace or official editor implementation, so the public reference treats the
display-expansion explanation as a hypothesis and the 80-character cutoff as
a conservative product policy.

### 7.9 Historical runtime reload evidence was partly retained

Current retained reports preserve the conclusion that earlier external
replacement of `ENV:DefIcons.prefs` changed native recognition without a
Workbench restart, but they do not contain the named integration report,
SnoopDos capture or ARexx script. The exact `lharc -> project -> lharc` sequence
is therefore cited as reported historical evidence. Separate later WinUAE and
physical tests remain direct evidence for immediate activation of controlled
database edits, without identifying the internal notification mechanism.

## 8. External primary and corroborating sources

### 8.1 AmigaOS and AmigaDOS

- [AmigaOS 3.2 FAQ](https://aminet.net/docs/help/AmigaOS_3.2-FAQ.txt):
  DefIcons overview and FAQ 13.4 external hardlink.
- [Preferences](https://wiki.amigaos.net/wiki/Preferences): ENV/ENVARC,
  Use/Save and notification.
- [Icon Library](https://wiki.amigaos.net/wiki/Icon_Library): DiskObject,
  Default Tool, ToolTypes and `.info` functions.
- [AmigaDOS Data Structures](https://wiki.amigaos.net/wiki/AmigaDOS_Data_Structures):
  `pr_WindowPtr`.
- [Additional Amiga Directories](https://wiki.amigaos.net/wiki/AmigaOS_Manual%3A_AmigaDOS_Additional_Amiga_Directories):
  conventional ENV and ENVARC roles.

### 8.2 Compatible DefIcons source

- Pinned Scalos [`DefIcons.h`](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/include/DefIcons.h)
- Pinned Scalos [`DefIcons.c` evaluator](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/main/DefIcons.c)
- Pinned Scalos [`DefIcons.c` preferences reader/writer](https://github.com/aros-development-team/contrib/blob/142b3ff4764d00ce57c4c9f97daf9d12560036cf/scalos/Plugins/Prefs/FileTypes/DefIcons.c)

The AROS contrib repository warns that its contributed components can have
individual rights. These links support facts and should not be treated as a
blanket licence to import implementation code.

### 8.3 NewIcons historical attribution

- [NewIcons 4.6 readme](https://aminet.net/util/wb/NewIcons46.readme)
- [NewIcons 4.6 package](https://aminet.net/package/util/wb/NewIcons46)

The readme states that DefIcons complements NewIcons and that `deficons.prefs`
source was included. It supports historical provenance and intended use, not a
claim that the NewIcons archive and every current icon set have the same
redistribution terms.

## 9. Verification performed for this first edition

The consolidation used:

- the complete historical handover;
- the key binary-format and compatibility reports;
- production parser, serializer and compatibility source;
- native identification, resolver, requester and ToolType source;
- eight historical database fixtures;
- generated recognition media and icon fixtures;
- host parser, serializer, compatibility and rule-length tests;
- WinUAE recognition and visual acceptance reports;
- physical A600 hierarchy, ENV, persistence and requester reports;
- official AmigaOS/AmigaDOS web documentation; and
- pinned Scalos source as a compatible implementation reference.

No installed preference, icon, system assignment, startup file, memory cell or
physical A600 was modified for this documentation exercise. No new native
acceptance run was undertaken. Focused host compatibility, rule-length and
merge tests were run after this refinement; the complete acceptance suite was
not rerun.

## 10. Outstanding research recommendations

1. Capture the AmigaOS 3.2 DefIcons load/reload path, identifying whether DOS
   notification, a message port or provider polling causes immediate
   activation.
2. Test negative `ACT_MATCH` lengths and `ACT_FILESIZE` edge values against a
   running supported provider.
3. Execute `ACT_SEARCHSKIPSPACES`, protection, device and DOS-type rules in a
   controlled matrix.
4. Define scoped identity and deterministic precedence for historical
   databases with repeated names.
5. Determine which exact OS and third-party versions support opcodes 10-14.
6. Establish the maximum data window and filename byte semantics for the
   native AmigaOS 3.2 provider.
7. Investigate ARexx `DEFICONS IDENTIFY` from an authoritative OS or SDK
   source with a disposable target.
8. Measure Workbench cache invalidation after active-only, archive-only and
   dual-scope icon updates.
9. Test independent replacement Workbenches separately from native
   Workbench.
10. Preserve a licence review record before publishing copied third-party
    source, extended icon data or proprietary database material.
11. Recover or independently recreate the missing integration report,
    SnoopDos capture and ARexx script before publishing the reported
    `lharc -> project -> lharc` sequence as first-hand evidence.
12. With a separately approved disposable target, characterise the precise
    OS 3.2 editor failure rather than inferring a buffer size from the
    conservative 80-character product threshold.

## 11. Contribution and correction policy

Additions should include:

- the exact software or fixture version;
- OS, CPU and icon.library/workbench.library versions for native claims;
- the smallest reproducing byte sequence or file;
- a source, fixture, host test or captured native result;
- explicit evidence classification; and
- any licence or redistribution restriction.

Do not replace a verified historical contradiction with a simplified claim.
Record why the earlier report was incomplete, which later evidence supersedes
it and which environment-specific limits still apply.

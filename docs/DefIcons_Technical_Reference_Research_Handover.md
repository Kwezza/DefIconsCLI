# DefIcons technical reference: historical research handover

4 December 2026. Prepared for Kerry Thompson's DefIconsCLI project.

This is a research lead and evidence map, not a finished specification. Recovered historical conversations are secondary evidence. Verify against actual repository sources, fixtures, experiments and primary documentation before publication.

## Earlier file-format investigations

| Date | Findings and leads to verify |
|---|---|
| 5 February 2026 | NewIcons guide reportedly describes hierarchical fallback (JPEG -> picture -> project; IFF subtype -> iff). NewIcons46 reportedly includes relevant source. Attached assembler/header analysis described NUL-terminated type names, action stream terminated by ACT_END, and TYPE_DOWN_LEVEL, TYPE_UP_LEVEL, TYPE_END markers. User successfully parsed types and parentage. Verify names, values and grammar. |
| 19 November 2026 | Early 2,765-byte sample was initially suspected to be IFF. Investigation instead reported a loadable Amiga HUNK container, code/data segment and HUNK_END, big-endian compact depth-first hierarchy. Confirm exact framing, lengths, units, alignment and padding. MP3 record reportedly at offset 0x0041 with actions at 0x0045–0x0054; verify original specimen before using. Scalos functions WriteDefIconsPrefs, WriteDefIconsNodes, WriteDefIconsActions were leads. |
| 19 November 2026 | Eight sample variants reportedly examined: NewIconsV4, DefIcons44, OS3.2, OS3.9, OS4.0, OS4.1, AROS, Scalos. Shared HUNK/tree/core opcode layout; no explicit version field reported. OS3.2 sample round-tripped exactly (2,752 bytes). AROS/Scalos samples reportedly identical, with extra opcodes 10–14 related to device/path/content/size/DOS type. Older variants reportedly hit CLI global name-uniqueness constraints. Reproduce sample matrix with hashes and actual opcode definitions; distinguish parser restrictions from format validity. Similar formats do not prove ancestry. |
| 25 November 2026 | DEFICONS_INTEGRATION_INVESTIGATION.md discussed DEFICONS ARexx port, IDENTIFY, icon.library V47 APIs. External preference replacement reportedly changed native classification lharc -> project -> lharc after restore without restarting. Exact reload mechanism unconfirmed. Existing displayed icons needed Window/Update. Locate original reports/transcripts. |

2,765 and 2,752 bytes refer to different historical samples.

## Environment and default icons

Source: DefIconsCli_ENV_ENVARC_Design_Notes.md (18 November), based on Startup-Sequence_HardDrive 47.25 (10.2.2025). The examined startup uses:

```amigados
If EXISTS ENVARC:
   MakeLink RAM:ENV to ENVARC: FORCE
Else
   MakeDir RAM:ENV
EndIf
MakeDir RAM:T RAM:Clipboards
Resident C:Assign PURE
Assign ENV: RAM:ENV
```

OS3.2 FAQ question 13.4 describes on-demand retrieval via external hardlink. Verify official source. Older eager-copy setups differ.

Separate MakeLink RAM:Disk.info TO ENVARC:Sys/def_RAM.info SOFT has a different purpose. Distinguish external hardlink and soft link. Active logical resolution is not proof of physical cache residency. Ordinary reads may materialise an archived entry; do not assume cache invalidation, permanent write-through or a non-materialising probe. Native Phase 2C and 3B evidence supports lazy retrieval, active overrides, persistent-first dual writes, persistent deletion and reboot semantics.

ENV:DefIcons.prefs and ENVARC:DefIcons.prefs contain recognition data; ENV:Sys/def_*.info and ENVARC:Sys/def_*.info contain default icon artwork/metadata. Changing one does not change the other. Distinguish explicit per-file icons, recognition-derived defaults and unrelated Workbench defaults. APPLY/SAVE are CLI policies, not native database opcodes.

## Proven recognition example

A600_RUNTIME_RECOGNITION_ACTIVATION_INVESTIGATION_REPORT.md, sections 2–9,13–17; PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md sections 20–21.

phase2d-probe.bin contained 14 opaque bytes:
```
F1 EB 9D 00 DB 8C B6 00 93 10 F2 E7 A9 00
```
The 33-byte child type record:
```
70 68 61 73 65 32 64 70 72 6F 62 65 00
05 70 68 61 73 65 32 64 2D 70 72 6F 62 65 2E 62 69 6E 00 00
```
Decoded as phase2dprobe, NAMEPATTERN "phase2d-probe.bin", END. Originally under ascii (ISASCII, MACROCLASS, END); native classification was project because the parent predicate failed. Same rule under project activated immediately on WinUAE, then physical A600; SAVE survived reboot; restoration returned project.

Content rule MATCH,0,4,F1EB9D00 passed on WinUAE. FLAC control MATCH,10,4,664C6143 OR NAMEPATTERN,"#?.flac" exercised filename branch on a synthetic sample, not proof of valid FLAC. A structurally valid child is not necessarily reachable. Explain AND/OR, sibling order, MACROCLASS only as evidence permits.

## Native recognition vs appearance

Final DEFAULT_ICON_MANAGEMENT_PHASE2C_ACCEPTANCE_REPORT(1).md: Classic, NewIcons and Colour/Icon-IFF normal/selected artwork verified after Window/Update. music.mod, mod.music and signal-flags.mod became associated with the dedicated mod icon, then inherited music after persistent deletion. Byte-identical music and music.txt remained project. Verify installed rule predicates before explaining why. No explicit adjacent .info files. Information dialog confirmed Default Tool, stack, priority and ToolTypes; original icon restored by hash.

Corrected rules activated immediately on tested OS3.2 systems without restart; exact notification mechanism unresolved. Physical blank drawer and screenshot failure did not prove a Workbench bug. Separate runtime identification, icon association, byte verification and actual visuals.

## DOS requester discovery

CHECK_UNAVAILABLE_VOLUME_REQUESTER_INVESTIGATION_REPORT.md sections 3–7: System:Prefs/Pointer originated in persistent def_prefs.info Default Tool, not recognition data. Open(tool_path, MODE_OLDFILE) triggered requester on unavailable volume. Process-local struct Process.pr_WindowPtr = (APTR)-1 returned DOS error 218 on tested systems; restore prior value, including nesting. Consult official AmigaDOS Data Structures and NDK. No global change or universal timeout guarantee. Bare/relative tool names can be unverified.

## Editing and recovery

PHASE3A_BACKUP_RESTORATION_PORTABILITY_REPORT.md; PHASE3B_COMPLETION_AND_ACCEPTANCE_REPORT.md; COMMAND_REFERENCE_AUDIT_REPORT.md; CommandList.md.

Distinguish byte identity, semantic equivalence (historical terminal padding excluded; ordered records and operands retained), structural validity and native recognition. INI and global uniqueness rules are CLI policies, not native format. Lazy-ENV RESTORE APPLY required active-shadow writing instead of a rename transaction (reported DOS 203). Check source for details. Database SAVE uses active source; ToolType SAVE uses persistent effective baseline; SETICON may preserve scope-local application metadata. Do not universalise one operation. Backup/rollback and recovery artifacts do not guarantee power-loss atomicity. Orphan inventory, unrelated default icons, automated repair/cleanup and comprehensive static reachability were excluded from version 1.0.

Final tested tool: 0.9.0 stock 68000, 207,200 bytes, SHA-256 B22DEF4F036B6AB3297323BF0CDD262713C3644A3E0E14E465BE9AB1F9384210 (tool identity, not format version).

## Repository agent prompt

Create an independent **DefIcons: File Format, Recognition and Runtime Technical Reference**. Read AGENTS.md and this handover; inventory all relevant docs, C source/headers, parser and serializer tests, binary fixtures, historical investigations and native acceptance evidence. Find original reports named above. Resolve contradictions using primary evidence; do not treat chat summaries as authoritative.

Deliver docs/DefIcons_Technical_Reference.md (canonical public Markdown) and a companion evidence index under docs/research/ or existing conventions. Cover:

1. Recognition -> hierarchy -> default icon -> Workbench appearance pipeline.
2. Byte-accurate container framing, endianness, lengths, alignment/padding, record grammar, names and tree markers.
3. Opcode table: numeric byte, mnemonic, payload encoding, semantics, examples, variant compatibility and uncertainty. Annotated real/synthetic hex examples and tree decoding verified offline.
4. Parent gating, sibling/rule order, boolean grouping, filename and content matching, MACROCLASS and fallback, based on evidence.
5. Compatibility matrix with fixture provenance, hashes and parser outcomes; distinguish actual variant rules from tool restrictions and historical ancestry hypotheses.
6. Native identification API/ARexx, runtime activation and visual refresh, tested OS versions and unresolved reload mechanism.
7. ENV:/ENVARC: eager vs lazy loading, assignments, physical vs logical views, overrides, aliases, deletion, reboot, safe observation, diagrams and state table.
8. Default icon naming and inheritance, explicit vs generated icons, Default Tools/ToolTypes and relevant artwork metadata.
9. Safe parsing, round trips, writing, requester avoidance, cache issues, backup and recovery; distinguish tool design policy from OS requirements.
10. Limitations, unresolved research, references, revision history and contribution guidance.

Use original primary references (NewIcons/DefIcons material, relevant AROS/Scalos source, NDK, official AmigaOS documentation) where available; exact repository file/symbol and test references in the evidence index. Give claims appropriate evidence labels: documented, source/binary-verified, host-tested, WinUAE-tested, physical-tested, inferred or unresolved. Prefer small annotated examples over large third-party excerpts; verify licences and attribution. No private machine/network details or secrets. Write clear British English without em dashes. This is a reverse-engineered reference, not an official OS specification.

Do not change production code, modify installed preferences, contact the physical A600, rerun lengthy native tests, publish, push or package a release. Offline analysis on disposable copies and existing host tests are appropriate. Report what was verified, contradictions resolved, evidence gaps and the two deliverable paths. Aim for a credible first reference, not unlimited new research.

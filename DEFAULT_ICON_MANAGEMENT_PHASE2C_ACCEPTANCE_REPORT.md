# Default Icon Management Phase 2C Acceptance Report

Date: 2 December 2026

## 1. Executive summary

**READY FOR PHYSICAL A600 ACCEPTANCE TESTING**

Product behavior, native transactions, deletion rollback, synchronization,
cross-format replacement, Colour payload preservation, reboot persistence,
real-file recognition and restoration passed on the authorised WinUAE target.
The final 68000 build is 182,272 bytes with SHA-256
`77CE9D9FAF1F5D7DEA2ADEAD268B3C12D10429A189F476F1C412B8038C89CFAD`.

Workbench visual and Workbench Information-dialog verification completed with
the documented Windows-side fallback after Amigent image serialization failed.
Direct Workbench menu actions updated the drawer, selected all items and opened
Information dialogs. Classic, NewIcons and Colour normal/selected states were
captured, as were generated-file metadata and application ToolTypes.

No physical A600 or fleet-wide operation was used.

## 2. Starting worktree and executable identity

The worktree was already dirty and was preserved. HEAD was
`2e586c78307db8a5c553c660f9a1074b09921c4c`.

Starting production executable:

- Version: 0.9.0
- CPU: 68000
- Size: 181,580 bytes
- SHA-256:
  `4D38771CC806E1484221BD54037EFBBEADB4D49021551E0AD01EB8B2521E407A`

Evidence: `test-output/phase2c-host-baseline.log`, initial Git status in
Amigent/assistant execution history.

## 3. Defects discovered and corrected

| Defect | Result |
|---|---|
| CHECK treated legacy binary `0xBB...0xAB` NewIcons attribution ToolTypes as malformed | Fixed and host/native verified |
| Native KEY/VALUE ReadArgs text was used after the ReadArgs storage was reused by database/icon operations | Fixed by bounded stable copies in `main.c` and owned request copies |
| Genuine persistent ToolType SAVE no-op still rewrote an already identical active icon | Fixed by complete semantic verification |
| PRESERVETOOL SETICON active updates used lazy-ENV rename instead of active-shadow writing, causing DOS 203 rollback misclassification | Fixed by routing metadata-preserving SETICON through the active-shadow path |
| Deletion fault injection did not cover deletion-specific transaction boundaries | Added compile-time-only deletion faults and native coverage |

These are genuine production corrections established by native evidence.

## 4. WinUAE identity verification

Every guest test phase was performed only after `amiga_status` identified:

- Name: `WinUAE`
- Address: `127.0.0.1`
- AmigaOS 3.2
- Workbench 47.5
- Kickstart 47.111
- 68030/68882

Evidence level: **NATIVE TESTED**.

## 5. Amigent failures and autonomous recovery history

Amigent transport or daemon failures were recorded separately from DefIconsCLI
results:

- initial pre-mutation data-channel loss;
- file-read channel loss;
- upload timeout;
- long cross-format script/control interruption;
- SAVE command timeout followed by daemon loss;
- post-reboot command/file-read loss.

Each recovery positively reidentified WinUAE at `127.0.0.1` before continuing.
The authorised `scripts\RestartWINUAE.ps1` flow was used. The user also
performed a full WinUAE shutdown/reload after a boot-time volume-mount
problem. No interrupted mutation was repeated until its resulting state was
inspected.

Planned APPLY/SAVE/deletion/database reboot tests succeeded after identity
revalidation. Evidence:
`docs/AMIGENT_RELIABILITY_LOG.md` and Amigent execution history.

## 6. Native DELETEICON SAVE matrix

| Initial state | Actual result | Evidence |
|---|---|---|
| Active icon only | Active removed; archive unchanged | PASS, RC 0 |
| Archived icon only, no physical active entry | Archived removed; ENV access resolved through inheritance; lazy ENV handled correctly | PASS, RC 0 |
| Both identical | Both removed | PASS, RC 0 |
| Both different | Both removed independently | PASS, RC 0 |
| Neither exists | Verified no-op | PASS, RC 0 |
| Inherited icon only | Fallback `music` preserved and no dedicated icon created | PASS, RC 0 |

Additional checks:

- DRYRUN left both files byte-identical.
- APPLY removed a session-only icon.
- APPLY refused while an archived icon existed.
- Recognition databases remained unchanged.
- Explicit `.info` sample files were outside generated-icon drawers.

Evidence levels: **NATIVE TESTED**, **RUNTIME DEFICONS VERIFIED**.

## 7. Deletion-specific failure and rollback matrix

| Fault | Result |
|---|---|
| Recovery backup creation | Original retained; failure reported |
| Archived/active rename | Original retained |
| Post-delete verification | Original restored |
| Transition/active failure after persistent deletion | Archive rolled back through host orchestration |
| Rollback itself fails | Held original and recovery copy retained/reported |
| Held-original cleanup | Commit retained with cleanup error and DOS details |
| Transaction-directory cleanup | Commit retained with cleanup error |
| Originally absent destination | Verified no-op |
| Collision, protected write and read-only style injected failures | Refused/rolled back accurately |

The final native probe passed 23 replacement/deletion fault and collision cases.
Evidence: `test-output/phase2c-delete-fault-final.log`.

Evidence level: **NATIVE TESTED**.

## 8. Executed SAVE no-op synchronisation matrix

| Operation | Divergent state | True no-op |
|---|---|---|
| SET value | PASS; active was synchronized | PASS; zero rewrites |
| SET flag | PASS | PASS |
| ENABLE | PASS | PASS |
| DISABLE | PASS | PASS |
| DELETE | Active absent/archive present and inverse cases synchronized | PASS |

No-op determination in one scope does not bypass the other scope. A genuine
identical active/persistent state now avoids both rewrites after complete
semantic verification. Host regression and native RC 0 evidence passed.

Evidence levels: **HOST TESTED**, **NATIVE TESTED**.

## 9. SAVE baseline and unrelated metadata preservation policy

A Classic active icon with different Default Tool/ToolTypes was paired with a
different persistent icon. SAVE using the persistent source changed the
ToolType and produced:

- persistent artwork unchanged;
- persistent Default Tool unchanged;
- persistent unrelated ToolTypes unchanged;
- active artwork, Default Tool and ToolTypes replaced by the persistent
  effective baseline;
- final active and persistent icons byte-identical.

This confirms the established contract: **persistent effective icon is the
shared SAVE baseline**. No independent merge policy was introduced.

APPLY changed only the active icon; ENVARC remained byte-identical until
rebooted/loaded.

Evidence: `phase2c-metadata-*.info` files.

Evidence levels: **NATIVE TESTED**, **REBOOT VERIFIED** for persistence.

## 10. Nine-combination SETICON cross-format matrix

All source/target combinations below passed:

| Source | Classic target | NewIcons target | Colour target |
|---|---|---|---|
| Classic | PASS | PASS | PASS |
| NewIcons | PASS | PASS | PASS |
| Colour | PASS | PASS | PASS |

All outputs were readable by icon.library during transaction verification and
were independently classified as Classic planar, NewIcons or Colour/Icon-IFF.
Target application metadata was preserved for the normal path, while USESOURCE
representatives took source metadata. Obsolete extended payloads did not
survive the source format change.

Evidence: `test-output/phase2c-format-*-to-*.info`.

Evidence level: **NATIVE TESTED**.

## 11. Repeated Colour artwork preservation

Ten successive edits passed: add value, replace value, add flag, disable,
enable, delete, SETTOOL, another value edit, SETICON artwork replacement, and a
post-SETICON metadata edit.

All ten snapshots were valid Colour/Icon-IFF files and contained the exact
source `FORM ICON` bytes. The payload SHA-256 remained:

`FDB5F744F6C2A5B7D29E1772734F0CE66BF542C1FD6618BB415B9F950EB7748B`

Evidence: `test-output/phase2c-colour-step01.info` through
`phase2c-colour-step10.info`.

Evidence levels: **NATIVE TESTED**, exact-byte host comparison.

## 12. Native command-line ToolType edge cases

PASS:

- quoted values containing spaces;
- values containing `=`;
- values containing spaces and `=`;
- quoted empty values;
- standalone flags;
- disabled entries and re-enabling;
- `MODE` versus `MODE2`;
- case-insensitive key matching;
- conflicting VALUE plus action refusal;
- operations with and without REPLACE according to the contract.

AmigaDOS requires quoting values containing `=` and/or spaces. For example:

`VALUE="A = B C"`

An unquoted value containing `=` was rejected by ReadArgs. No new escaping
convention was introduced.

Evidence levels: **NATIVE TESTED**; exact stored values confirmed by INFO.

## 13. Native CHECK and INFO diagnostics

CHECK and INFO were executed for the restored `mod` type and the complete
fixture diagnostic set. `mod` returned RC 5 for its existing missing Default
Tool warning and no errors. INFO correctly distinguished own/inherited scope,
Default Tool and bounded application ToolTypes.

The fixture runner confirmed all 14 files, three standalone icons, and the
complete diagnostics baseline. It also established that the installed
`officedocs` and `pdf` icons contain two genuinely malformed ToolTypes; the
full CHECK baseline therefore remains RC 10 with exactly two errors.

Legacy NewIcons attribution was corrected from a false positive.

Evidence: `test-output/phase2c-recognition-pass3/results.json`.

Evidence level: **NATIVE TESTED**.

## 14. Lazy ENV acceptance

PASS:

- `ENVARC:Sys/def_mod.info` was available while no physical active entry
  existed;
- reading through ENV resolved the archived icon;
- inspection materialised the active cache without being reported as a CLI
  write;
- APPLY changed the cached active entry only;
- SAVE updated both scopes;
- unmaterialised and cached persistent deletion were exercised;
- after deletion, ENV did not resolve the removed dedicated icon and selected
  the `music` fallback;
- no bulk ENVARC-to-ENV copy or startup edit was used.

Evidence levels: **NATIVE TESTED**, **RUNTIME DEFICONS VERIFIED**.

## 15. APPLY and SAVE reboot persistence

| Case | Result |
|---|---|
| SETICON APPLY | PASS; active Classic reverted to archived Colour after reboot |
| SETTOOLTYPE APPLY | PASS; session-only entry did not persist |
| DELETETOOLTYPE APPLY | PASS; session-only deletion did not persist |
| DELETEICON APPLY | PASS; session-only dedicated deletion did not persist when archive existed |
| SETICON SAVE | PASS; NewIcons artwork survived reboot |
| SETTOOLTYPE SAVE | PASS; standalone and enabled entries survived |
| DISABLE SAVE | PASS; disabled entry survived as `(SAVEDISABLED=YES)` |
| DELETETOOLTYPE SAVE | PASS; deletion survived |

Evidence levels: **REBOOT VERIFIED**, **NATIVE TESTED**.

## 16. Persistent deletion reboot

DELETEICON SAVE removed `def_mod.info` from both scopes. After reboot:

- active dedicated icon absent;
- persistent dedicated icon absent;
- ENV could not retrieve the deleted dedicated icon;
- recognition type still existed;
- all three MOD fixtures resolved through inherited `music`.

Evidence level: **REBOOT VERIFIED** and **RUNTIME DEFICONS VERIFIED**.

## 17. Workbench visual acceptance

**PASS.** `amiga_screenshot` failed with:

`Unable to serialize unknown type: <class 'mcp.server.fastmcp.utilities.types.Image'>`

`amiga_capture` reported no device and ffmpeg unavailable. The Windows named-
pipe fallback `scripts\Save-WinUAEScreenshot.ps1` then succeeded.

`Window/Update` immediately refreshed generated icons after SETICON. Captures
show:

- restored baseline icon state;
- Classic normal and selected artwork;
- NewIcons normal and selected artwork;
- Colour normal and selected artwork;
- all three MOD samples sharing the mutated default while byte-identical
  `music`/`music.txt` retained project artwork;
- final restored state.

Evidence: `test-output/phase2c-workbench-restored-icons.png`,
`phase2c-workbench-classic*.png`, `phase2c-workbench-newicons*.png`,
`phase2c-workbench-colour*.png`, and
`phase2c-workbench-restored-final.png`.

Result status: **PASS**. Evidence level: **WORKBENCH VISUALLY VERIFIED**.

## 18. Workbench Information-dialog verification

**PASS.** The `Icons/Information...` menu opened Workbench Information windows
for generated files. The `music.mod` dialog displayed:

- the selected generated Colour icon;
- Default Tool `SYS:Utilities/MultiView`;
- stack size and priority;
- `Workbench` start mode;
- enabled `MODE=Preview`;
- disabled `(CACHE=Off)`;
- standalone `VERBOSE`;
- standalone `QUIET`;
- disabled `(DEBUG=YES)`.

No Save action was selected. The host-preserved original icon was copied back
after inspection because Workbench rewrote metadata in the guest-held backup
used during the bulk dialog exercise; all final installed bytes were then
verified against the authoritative host backup.

Evidence: `test-output/phase2c-workbench-information-music-mod-colour.png` and
`phase2c-workbench-information-music-mod-tooltypes.png`.

Result status: **PASS**. Evidence level:
**WORKBENCH VISUALLY VERIFIED**.

## 19. Real-file recognition and icon association

PASS for `music.mod`, `mod.music` and `signal-flags.mod`:

- all identified as `mod`;
- each associated with the replaced dedicated NewIcons icon and `ASSOC=YES`;
- after deletion all three associated with inherited `music`;
- byte-identical `music` and `music.txt` remained `project`, not `mod`;
- no explicit `.info` file was added beside those samples.

Workbench-visible artwork was separately verified through the normal/selected
Classic, NewIcons and Colour captures described in section 17.

Evidence levels: **RUNTIME DEFICONS VERIFIED**, **NATIVE TESTED**.

## 20. Outstanding Phase 1 runtime regressions

PASS:

- APPLY import of `flac` was immediately recognised by the running provider;
- the temporary APPLY edit disappeared after reboot;
- SAVE import survived reboot and remained natively recognised;
- `flac` inherited the `sound` icon through the hierarchy;
- DELETE SAVE restored the 124-type database.

Evidence level: **REBOOT VERIFIED** and **RUNTIME DEFICONS VERIFIED**.

## 21. Complete host regression results

PASS. `make -B test` completed after the final source corrections, including:

- fixture integrity;
- ToolType transformation;
- CHECK/INFO;
- mutation orchestration;
- DELETEICON rollback;
- INI/database regressions;
- backup/restore and output protection.

Evidence: `test-output/phase2c-final-validation.log`.

Evidence level: **HOST TESTED**.

## 22. Stock 68000 build results

PASS:

- clean stock 68000 build;
- version remained 0.9.0;
- fault injection is absent from production objects;
- test-only probes were not linked into `DefIconsCLI`;
- fixtures are not release dependencies;
- no CPU target above 68000 was selected.

Final size and identity are in section 25.

## 23. Test environment restoration

PASS. Before and after final reboot:

- active and persistent databases: 2,752 bytes, SHA-256
  `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`;
- active and persistent `def_mod.info`: 498 bytes, SHA-256
  `D276B520C07A454050193C072A8EB63704181AFEFD1DF2FD85464F25FD6D34AF`;
- all Phase 2C DIC/DBK recovery directories removed after verification;
- no test type remained in the recognition database;
- final WinUAE `amiga_status` reported normal, running state;
- Amigent remained reachable.

The disk-backed `Work:DefIconsCLI-Phase2C` drawer was retained as a controlled
evidence bundle; it contains no installed configuration dependency.

## 24. Remaining defects and limitations

- Amigent MCP screenshot serialization remains unavailable; the project
  Windows named-pipe screenshot script is the verified fallback.
- The installed `officedocs` and `pdf` icons contain pre-existing malformed
  `(TAPE=RAW:0/0/100/1` ToolTypes. This is correctly diagnosed and was not
  modified.
- The installed `mod` Default Tool path is missing; CHECK correctly reports
  one expected warning. This is pre-existing configuration.

No known Phase 2C product defect remains open after the corrections above.

## 25. Final executable identity

- Target: stock 68000
- Version: 0.9.0
- Size: 182,272 bytes
- SHA-256:
  `77CE9D9FAF1F5D7DEA2ADEAD268B3C12D10429A189F476F1C412B8038C89CFAD`

Host and final guest readback hashes matched.

## 26. Final readiness assessment

**READY FOR PHYSICAL A600 ACCEPTANCE TESTING**

All native, fault, persistence, format, Colour, recognition, restoration,
Workbench visual, Information-dialog and build criteria passed. The result is
**READY FOR PHYSICAL A600 ACCEPTANCE TESTING**. No physical A600 was contacted
by Phase 2C.


# Phase 3A backup, restoration and portability report

## 1. Executive summary

**PHASE 3A COMPLETE - READY FOR PHASE 3B**

RESTORE now handles active lazy-ENV synchronisation, complete database INI
replacement is implemented, and BACKUPICON/RESTOREICON preserve complete icon
files as opaque bytes. Host regressions, targeted WinUAE transactions, 14 native
recognition fixtures, exact icon round trips and reboot persistence passed.
The original installed database and controlled icon hashes were restored.

No physical A600, fleet-wide command, checkpoint restoration or CHECK ALL work
was performed.

## 2. Build identities

- Starting accepted executable: 182,532 bytes, SHA-256
  `27D1F4C336D0159C1B6DC036D7112D20A14EEB92765DE80CC1BFE50547FDECE5`.
- Final stock 68000 executable: 199,408 bytes, SHA-256
  `1B3405AC738C2AEB5B03A4AD07BE3768055A7E5FF24D80D4C43AC89D460892F7`.
- Version remains 0.9.0.

## 3. Final command syntax

```text
DefIconsCLI RESTORE FILE=<backup> [DATABASE=<path>]
DefIconsCLI IMPORT INI FILE=<ini> REPLACE [OUTPUT=<prefs>|DRYRUN|APPLY|SAVE]
DefIconsCLI BACKUPICON TYPE=<name> FILE=<backup> [SCOPE=ACTIVE|PERSISTENT|EFFECTIVE] [REPLACE]
DefIconsCLI RESTOREICON TYPE=<name> FILE=<backup> [DRYRUN|APPLY|SAVE] [REPLACE]
```

Single-type INI positioning remains valid. Full `Scope=Database` input requires
REPLACE and rejects FIRST/LAST/BEFORE/AFTER.

## 4. RESTORE

PASS - HOST TESTED, NATIVE TESTED.

Source parsing, validation, persistent-first SAVE, active shadow synchronisation,
verification, no-op scopes and rollback reuse the database transaction engine.
RESTORE can now update the active physical shadow without the lazy-ENV DOS 203
collision.

## 5. Complete database INI

PASS - HOST TESTED, NATIVE TESTED.

The existing deterministic version-1 `Scope=Database` export is now importable.
The parser validates TypeCount, contiguous Index values, unique names, forward
parent resolution, cycles, rule operands, limits and complete hierarchy before
staging. Unsupported or malformed documents cannot become partial merges.

## 6. Database round trip

PASS - NATIVE TESTED, RUNTIME DEFICONS VERIFIED, REBOOT VERIFIED.

The 124-type, 2,752-byte pinned database reconstructed with 124 types and valid
hierarchy/rules. All 14 native fixture expectations passed. The reconstructed
database was semantically equivalent and canonically serialized, but not
byte-identical to the historical input: one terminal padding byte at offset
`0xAB9` changed from `02` to zero. The final database hash was therefore
`3E8A30262371BEEE4B737AFA38E35528D07642489186F58C827F928D48EA32EB`, rather
than the original hash. No type or rule byte differed.

## 7. BACKUPICON

PASS - HOST TESTED, NATIVE TESTED.

ACTIVE, PERSISTENT and EFFECTIVE source selection is explicit. EFFECTIVE reports
the actual resolved origin, including inherited source identity. Backup writes
copy the complete original `.info` bytes without an icon.library rewrite and
verify the destination. Existing output requires REPLACE.

## 8. RESTOREICON

PASS - HOST TESTED, NATIVE TESTED.

RESTOREICON restores the complete backup rather than applying SETICON's
metadata-preserving merge policy. DRYRUN, APPLY and SAVE are supported.
Existing active files use a verified exact-byte shadow write; persistent writes
and active synchronisation use the icon transaction and rollback machinery.

## 9. Binary icon preservation

PASS - NATIVE TESTED.

Classic, NewIcons and Colour/Icon-IFF backups and restored targets matched
byte-for-byte. Representative hashes were:

- Classic: `44222771C309E7D164059918CBF43357439B59A2C44CB604CC44C802DBECA13C`
- NewIcons: `888E2D462B71729C472515D845F59E00C6EA1196208D0C5C7E5F5CE24B0DC319`
- Colour: `2CBE6DE4126DF5D7CDE04A52F2C40D11E41CAA968C01135E21E4C7D2D97DB957`

The complete-file comparison independently covers the extended Colour FORM
ICON payload and all supported metadata.

## 10. No-op and synchronisation

PASS - HOST TESTED, NATIVE TESTED.

SAVE verifies persistent and active scopes independently. A lazy-active
materialisation visible after the persistent stage is checked before deciding
whether another active write is needed.

## 11. Transactions and rollback

PASS - HOST TESTED, NATIVE TESTED.

Native database fault probes passed their complete focused matrix; native icon
fault probes passed write, verification, rollback, absent-destination, deletion
and collision cases. Recovery artifacts are retained and named when rollback is
incomplete.

## 12. Recovery directory investigation

PASS - CODE REVIEW, HOST TESTED, NATIVE TESTED.

The recurring empty ENVARC `DBK...` warning was traced to handler-retained
directory locks. Database transaction staging now uses uniquely named sibling
files instead of an owned subdirectory. Same-volume rename is retained, and
rollback recovery files remain explicitly owned. Final full SAVE and two-scope
RESTORE both returned RC 0 without cleanup warnings.

No broad DBK/DIC cleanup was introduced.

## 13. Unavailable paths

PASS - NATIVE TESTED.

Unavailable BACKUPICON destination and RESTORE input volumes returned DOS 218
and RC 10 without a requester or hang. The process-local requester suppression
probe passed, including state restoration.

## 14. Host regression

PASS - HOST TESTED.

The clean `make test` suite passed, including 49 focused backup/restore cases,
database INI round trips and invalid definitions, icon backup/restore policy,
icon rollback and recognition fixtures.

## 15. WinUAE native acceptance

PASS - NATIVE TESTED.

Identity was WinUAE at 127.0.0.1, AmigaOS 3.2, Workbench 47.5, Kickstart 47.111,
68030. Representative RESTORE, complete INI import, BACKUPICON, RESTOREICON,
fault transactions and unavailable paths passed.

## 16. Reboot persistence

PASS - REBOOT VERIFIED, RUNTIME DEFICONS VERIFIED.

Full-database INI SAVE survived a controlled WinUAE reboot; a native `mod`
identification passed after reboot. The saved icon configuration also
remained readable through ENV/ENVARC.

## 17. Workbench visual acceptance

NOT TESTED.

The complete Classic/NewIcons/Colour binary and DiskObject validation was
performed, but no new Workbench screenshot matrix was required for this phase.

## 18. Documentation

PASS - CODE REVIEW.

Command reference, INI specification, README, and project status now describe
complete-database replacement, icon source scopes, exact-byte restoration,
SETICON versus RESTOREICON, and recovery ownership.

## 19. Environment restoration

PASS - NATIVE VERIFIED.

Active and persistent databases both returned to:

- SHA-256 `3CE79C999844EC6DE265C97E050399753A82A2DEB70D142E1C12B07E7D8FDDBA`
- 2,752 bytes and 124 recognition types.

Active and persistent `def_mod.info` both returned to:

- SHA-256 `D276B520C07A454050193C072A8EB63704181AFEFD1DF2FD85464F25FD6D34AF`.

Explicitly identified Phase 3A DBK and DIC recovery artifacts were removed
after a controlled reboot.

## 20. Incidents

Amigent became unreachable during the first upload. WinUAE showed no requester;
the authorised local recovery script rebooted only the confirmed WinUAE target.
Identity was revalidated as WinUAE at 127.0.0.1.

## 21. Remaining limitations

- Full INI reconstruction is semantically lossless but canonicalizes the
  historical terminal padding byte.
- RESTOREICON preserves the stored Default Tool path; it does not relocate it
  when moving backups between systems.
- Workbench visual inspection was not repeated in this phase.
- CHECK ALL and automatic repair remain Phase 3B work.

## 22. Phase 3B prerequisites

Proceed to read-only CHECK ALL/recovery diagnostics only after retaining this
report, the final executable identity, and the ownership model for database
sibling transaction files and icon `DIC...` recovery artifacts.

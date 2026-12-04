# Fixture sources

All 17 media and icon payloads were created for DefIconsCLI by OpenAI Codex.
The original payloads and the Hunk assembly source are made available under
[CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/).
Redistribution and modification are permitted. Every entry below is generated
locally. There are no download URLs, external artwork or third-party sample
licence notices for these payloads.

The Phase 2 test utilities and repository database fixture are reused in place.
Existing Phase 2 icon samples remain available for local cross-checks. Their
artwork redistribution terms could not be established from the project records,
so this collection includes original icon artwork for all three formats.
The new set contains no copies of the installed icons or WinUAE database.

Generation uses `tests/generate_recognition_fixtures.py`. Format references
include the Electronic Arts [ILBM specification](https://wiki.amigaos.net/wiki/ILBM_IFF_Interleaved_Bitmap)
and [8SVX specification](https://wiki.amigaos.net/wiki/8SVX_IFF_8-Bit_Sampled_Voice),
the [LHa level-0 header documentation](https://github.com/jca02266/lha/blob/master/header.doc.md),
and Deark's [Workbench icon decoder](https://github.com/jsummers/deark/blob/master/modules/amigaicon.c).

## files/empty

- Format — Empty
- Size — 0 bytes
- SHA-256 — `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855`
- Generation — Write zero bytes.

## files/hello.script

- Format — AmigaDOS script
- Size — 50 bytes
- SHA-256 — `d107acc3171f8c32e647a8eb974f47faacb4c95c3470cc7021c0054bf5e9f9f6`
- Generation — Write original AmigaDOS `.KEY`, `.DEF`, and `Echo` lines with LF endings. The native runner sets the script protection bit.

## files/mod.music

- Format — ProTracker MOD
- Size — 4156 bytes
- SHA-256 — `390742e25b6058e640d3228c21c325f2c51bfb3df415bba58ef9f33d98c0d3c4`
- Generation — Copy Harbour Lights byte for byte from `music.mod`.

## files/music

- Format — ProTracker MOD
- Size — 4156 bytes
- SHA-256 — `390742e25b6058e640d3228c21c325f2c51bfb3df415bba58ef9f33d98c0d3c4`
- Generation — Copy Harbour Lights byte for byte from `music.mod`.

## files/music.mod

- Format — ProTracker MOD
- Size — 4156 bytes
- SHA-256 — `390742e25b6058e640d3228c21c325f2c51bfb3df415bba58ef9f33d98c0d3c4`
- Generation — Compose Harbour Lights from a 64-row, four-channel pattern and two generated signed 8-bit instruments with distinct lead and bass parts.

## files/music.txt

- Format — ProTracker MOD
- Size — 4156 bytes
- SHA-256 — `390742e25b6058e640d3228c21c325f2c51bfb3df415bba58ef9f33d98c0d3c4`
- Generation — Copy Harbour Lights byte for byte from `music.mod`.

## files/notes.lha

- Format — LHA
- Size — 104 bytes
- SHA-256 — `7c3be86472d89f8ac7d19ada0cc14be42e3acc88430e9626243ec10f953f0845`
- Generation — Store `notes.txt` as one uncompressed `-lh0-` member with a deterministic level-0 header, header checksum, member CRC-16 and end marker.

## files/notes.txt

- Format — ASCII text
- Size — 70 bytes
- SHA-256 — `4c07fcf7c29d08777aba498b0d7a0ddd5aee3be38d49aaaff25ec18d1ec5170e`
- Generation — Write an original two-line English note as ASCII with LF endings.

## files/return-zero

- Format — Amiga Hunk
- Size — 40 bytes
- SHA-256 — `f9c113c2bd42518585eb3841ffbdd96bddc50aee92d6b7b42c272a556cf83220`
- Generation — Assemble `return-zero.s` with vasm 1.9a using `-m68000 -Fhunkexe`. The only instructions are `moveq #0,d0` and `rts`.

## files/signal-flags.mod

- Format — ProTracker MOD
- Size — 4156 bytes
- SHA-256 — `d0e8b8f572ebcf13b47e071199d0bbc4d486ec2722369fbaf436383b3f6248f9`
- Generation — Compose Signal Flags with different lead and bass notes in the same supported ProTracker layout as Harbour Lights.

## files/sunrise.ilbm

- Format — IFF ILBM
- Size — 324 bytes
- SHA-256 — `7c33f504531da61827490e7ec3cc27699ff3456e764732a2805425e07efbdb52`
- Generation — Write the generated four-colour mountain-and-sun scene as two uncompressed interleaved bitplanes with `BMHD`, `CMAP`, and `BODY`.

## files/sunrise.jpg

- Format — JPEG
- Size — 837 bytes
- SHA-256 — `c562f5e73e72b3ea58316e2d9fbe3bc588417e4b2c7fae809fd390afc944931b`
- Generation — Encode the same original scene as baseline JPEG with ImageMagick 7.1.2-36 and libjpeg-turbo 3.2.1.

## files/triangle.8svx

- Format — IFF 8SVX
- Size — 4144 bytes
- SHA-256 — `a3c0633812f7769b580d1d44e1871f0732484d32a967fa0d5c9578b647834543`
- Generation — Write 4,096 signed PCM samples of a decaying triangle wave using `VHDR` and `BODY`. The sample rate is 8,000 Hz.

## files/unknown.bin

- Format — Unknown binary
- Size — 14 bytes
- SHA-256 — `853c7016ed4f80b3da1b6402818cf32c043c7323e5e1547404bf54fac1e5b73d`
- Generation — Write a fixed original sequence containing high-bit bytes and embedded zeroes.

## icons/classic.info

- Format — Classic DiskObject
- Size — 348 bytes
- SHA-256 — `751f12ebf0b4e5cfd5f7a1bfbc0f9fd6a9759e612fd646cf0fe26029193878ce`
- Generation — Generate an original musical-note glyph in two planar frames. Include the application ToolTypes plus the deliberately duplicate `(mode=DuplicateTest)`.

## icons/colour.info

- Format — Colour/Icon-IFF DiskObject
- Size — 921 bytes
- SHA-256 — `b92c8fcb6d2f24f0380a2b3b567ddc52a7b23d7ba78ca102dd23b1530789a0f7`
- Generation — Generate an original diamond glyph in two planar frames and matching palette-indexed normal and selected `FORM ICON` images.

## icons/newicons.info

- Format — NewIcons DiskObject
- Size — 596 bytes
- SHA-256 — `b86467cceade290674ca0d8e152c49ed5b23e1e4251f1457aa6ce0f8582d91c2`
- Generation — Generate an original sailboat glyph in two planar frames and matching normal and selected NewIcons `IM1` and `IM2` ToolTypes.

#!/usr/bin/env python3
"""Verify the fixture inventory, checksums, media structures and native baseline."""

import argparse
import csv
import hashlib
import json
import re
import struct
import subprocess
import tempfile
from pathlib import Path

from inspect_icon_formats import inspect_icon

ROOT = Path(__file__).resolve().parent / "fixtures"
DATABASE = ROOT / "68000" / "deficons-124.prefs"
MOD_VARIANTS = ("music.mod", "mod.music", "music", "music.txt")
REQUIRED = dict.fromkeys((*MOD_VARIANTS, "signal-flags.mod"), "ProTracker MOD") | {
    "sunrise.ilbm": "IFF ILBM", "triangle.8svx": "IFF 8SVX", "sunrise.jpg": "JPEG",
    "notes.txt": "ASCII text", "return-zero": "Amiga Hunk", "hello.script": "AmigaDOS script",
    "notes.lha": "LHA", "unknown.bin": "Unknown binary", "empty": "Empty",
}
ICONS = {"classic": "CLASSIC_PLANAR", "newicons": "NEWICONS", "colour": "GLOWICON_COLORICON"}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def iff(data, subtype):
    require(len(data) >= 12 and data[:4] == b"FORM" and data[8:12] == subtype,
            f"invalid FORM {subtype!r}")
    require(struct.unpack_from(">I", data, 4)[0] == len(data) - 8, "FORM size mismatch")
    chunks = []
    offset = 12
    while offset < len(data):
        name, length = struct.unpack_from(">4sI", data, offset)
        start = offset + 8
        end = start + length
        offset = end + length % 2
        require(offset <= len(data) and data[end:offset] in (b"", b"\0"),
                f"chunk {name!r} overruns form or has bad padding")
        chunks.append((name, data[start:end]))
    return chunks


def mod(data):
    require(len(data) >= 1084 and data[1080:1084] == b"M.K.", "missing 31-sample MOD header")
    order_count = data[950]
    require(1 <= order_count <= 128, "invalid song length")
    orders = data[952:952 + order_count]
    require(max(orders) < 64, "pattern number exceeds ProTracker range")
    pattern_end = 1084 + 1024 * (max(orders) + 1)
    sample_sizes = []
    sample_offset = pattern_end
    for slot in range(31):
        offset = 20 + slot * 30 + 22
        words, finetune, volume, loop_start, loop_size = struct.unpack_from(">HBBHH", data, offset)
        require(finetune < 16 and volume <= 64, "invalid instrument finetune or volume")
        require(loop_size == 1 or loop_start + loop_size <= words, "instrument loop overruns sample")
        size = words * 2
        sample_sizes.append(size)
        if size:
            samples = data[sample_offset:sample_offset + size]
            require(len(samples) == size and len(set(samples)) > 1, "missing or silent instrument")
        sample_offset += size
    require(sample_offset == len(data), "pattern and sample lengths do not fill MOD")
    notes = set()
    for pattern in set(orders):
        start = 1084 + 1024 * pattern
        for offset in range(start, start + 1024, 4):
            first, second, third, _ = data[offset:offset + 4]
            instrument = (first & 0xF0) | (third >> 4)
            period = ((first & 0x0F) << 8) | second
            if period:
                require(113 <= period <= 856, "period outside the standard ProTracker range")
                require(1 <= instrument <= 31 and sample_sizes[instrument - 1],
                        "note references absent instrument")
                notes.add((instrument, period))
    require(len(notes) >= 4 and len({instrument for instrument, _ in notes}) == 2,
            "expected a melody and a bass line")


def ilbm(data):
    chunks = iff(data, b"ILBM")
    require([name for name, _ in chunks] == [b"BMHD", b"CMAP", b"BODY"], "unexpected ILBM chunks")
    header, palette, body = (payload for _, payload in chunks)
    width, height, _, _, planes, mask, compression, *_ = struct.unpack(">HHhhBBBBHBBhh", header)
    require((width, height, planes, mask, compression) == (32, 32, 2, 0, 0),
            "incorrect uncompressed ILBM geometry")
    require(len(palette) == 3 << planes and len(set(body)) > 1
            and len(body) == (width + 15) // 16 * 2 * planes * height,
            "incorrect ILBM palette or BODY")


def voice(data):
    chunks = iff(data, b"8SVX")
    require([name for name, _ in chunks] == [b"VHDR", b"BODY"], "unexpected 8SVX chunks")
    one_shot, repeat, _, rate, octaves, compression, volume = struct.unpack(">IIIHBBI", chunks[0][1])
    samples = chunks[1][1]
    require((repeat, rate, octaves, compression, volume) == (0, 8000, 1, 0, 65536),
            "incorrect 8SVX PCM properties")
    require(one_shot == len(samples) == 4096 and len(set(samples)) > 32, "bad 8SVX BODY")


def jpeg(data):
    require(data.startswith(b"\xff\xd8") and data.endswith(b"\xff\xd9"), "JPEG SOI or EOI missing")
    offset = 2
    markers = set()
    while offset < len(data) - 2:
        marker = data[offset:offset + 2]
        size = struct.unpack_from(">H", data, offset + 2)[0]
        end = offset + 2 + size
        require(marker[0] == 255 and size >= 2 and end <= len(data) - 2, "bad JPEG segment")
        block = data[offset + 4:end]
        markers.add(marker[1])
        if marker == b"\xff\xc0":
            require(len(block) == 15 and block[:6] == b"\x08\x00\x20\x00\x20\x03",
                    "expected a 32x32 three-component baseline JPEG")
        if marker == b"\xff\xda":
            require({0xC0, 0xC4, 0xDB} <= markers and len(block) == 10,
                    "missing frame, quantisation or Huffman tables")
            scan = data[end:-2]
            require(len(scan) > 32 and not re.search(b"\xff[^\x00\xd0-\xd7]", scan)
                    and not scan.endswith(b"\xff"), "malformed JPEG entropy scan")
            return
        offset = end
    raise ValueError("JPEG scan missing")


def lha(data, plain_text):
    size, checksum = data[:2]
    header = data[2:2 + size]
    require(sum(header) % 256 == checksum and header[:5] == b"-lh0-", "bad LHA header")
    packed, unpacked = struct.unpack_from("<II", header, 5)
    name_size = header[19]
    require(header[18] == 0 and size == 22 + name_size
            and header[20:20 + name_size] == b"notes.txt", "unexpected level-0 archive member")
    member = data[2 + size:-1]
    require(member == plain_text and packed == unpacked == len(member) and data[-1] == 0,
            "LHA member or terminator mismatch")
    crc = 0
    for byte in member:
        crc ^= byte
        for _ in range(8):
            carry = crc & 1
            crc >>= 1
            if carry:
                crc ^= 0xA001
    require(crc == struct.unpack_from("<H", header, 20 + name_size)[0], "bad LHA member CRC")


def verify_files(payloads):
    for name in (*MOD_VARIANTS, "signal-flags.mod"):
        mod(payloads[name])
    require(len({payloads[name] for name in MOD_VARIANTS}) == 1, "MOD variants differ")
    require(payloads["music.mod"] != payloads["signal-flags.mod"], "the two MODs are identical")
    ilbm(payloads["sunrise.ilbm"])
    voice(payloads["triangle.8svx"])
    jpeg(payloads["sunrise.jpg"])
    lha(payloads["notes.lha"], payloads["notes.txt"])
    require(struct.unpack(">10I", payloads["return-zero"])
            == (1011, 0, 1, 0, 0, 1, 1001, 1, 0x70004E75, 1010),
            "invalid 68000 moveq/rts Hunk executable")
    require(all(byte == 10 or 32 <= byte <= 126 for byte in payloads["notes.txt"])
            and len(payloads["notes.txt"].splitlines()) >= 2, "notes are not plain ASCII")
    script = payloads["hello.script"].decode("ascii").splitlines()
    require(len(script) == 3 and script[0] == ".KEY NAME" and script[1].startswith(".DEF NAME ")
            and script[2].startswith("Echo ") and "<NAME>" in script[2], "unexpected AmigaDOS script")
    require(0 in payloads["unknown.bin"] and max(payloads["unknown.bin"]) >= 128,
            "unknown binary is no longer an opaque binary payload")
    require(payloads["empty"] == b"", "empty fixture contains bytes")


def icon_metadata(data):
    offset = 78
    for _ in range(2):
        require(struct.unpack_from(">HHH", data, offset + 4) == (16, 16, 2),
                "bad planar image geometry")
        pixels = data[offset + 20:offset + 84]
        require(len(pixels) == 64 and len(set(pixels)) > 5, "missing planar artwork")
        offset += 84

    def read_string(start):
        size = struct.unpack_from(">I", data, start)[0]
        end = start + 4 + size
        value = data[start + 4:end]
        require(len(value) == size and value.endswith(b"\0") and b"\0" not in value[:-1],
                "invalid DiskObject string")
        return value[:-1], end

    tool, offset = read_string(offset)
    require(tool == b"SYS:Utilities/MultiView", "incorrect fixture Default Tool")
    size = struct.unpack_from(">I", data, offset)[0]
    require(size % 4 == 0 and 16 <= size <= 40, "invalid ToolType table size")
    offset += 4
    entries = []
    for _ in range(size // 4 - 1):
        entry, offset = read_string(offset)
        entries.append(entry)
    require(entries[:3] == [b"MODE=Preview", b"(CACHE=Off)", b"VERBOSE"],
            "missing enabled, disabled or standalone ToolTypes")
    return entries[3:], data[offset:]


def verify_icons(provenance):
    directory = ROOT / "icons"
    require({p.name for p in directory.iterdir()} == {name + ".info" for name in ICONS},
            "icon inventory differs")
    for name, kind in ICONS.items():
        path = directory / f"{name}.info"
        data = path.read_bytes()
        require(digest(data) in provenance, f"missing provenance for {path.name}")
        require(inspect_icon(path)["detectedFormat"] == kind, f"{path.name}: wrong icon format")
        entries, tail = icon_metadata(data)
        if name == "classic":
            require(entries == [b"(mode=DuplicateTest)"] and not tail, "missing duplicate key case")
        elif name == "newicons":
            require(not tail and len(entries) == 6, "unexpected NewIcons trailer")
            for prefix, palette, pixels in ((b"IM1=", *entries[2:4]), (b"IM2=", *entries[4:6])):
                require(palette.startswith(prefix + b"B11!%") and len(palette) == 23
                        and pixels.startswith(prefix) and len(pixels) == 78
                        and len(set(pixels[4:])) > 4, "bad NewIcons frame payload")
        else:
            chunks = iff(tail, b"ICON")
            require(not entries and [key for key, _ in chunks] == [b"FACE", b"IMAG", b"IMAG"]
                    and chunks[0][1][:2] == bytes((15, 15)), "bad Colour Icon form")
            for _, frame in chunks[1:]:
                require(len(frame) == 278 and struct.unpack_from(">BBBBBBHH", frame)
                        == (0, 3, 3, 0, 0, 2, 255, 11) and set(frame[10:266]) == {0, 1, 2, 3},
                        "bad Colour Icon frame")
            require(chunks[1][1] != chunks[2][1], "Colour Icon selected frame matches normal frame")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exporter", type=Path, help="existing host INI exporter for database type checks")
    args = parser.parse_args()
    with (ROOT / "manifest.csv").open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    require(len(rows) == len(REQUIRED) and {row["Filename"] for row in rows} == set(REQUIRED),
            "manifest inventory differs from the required fixtures")
    directory = ROOT / "files"
    require(not any(path.suffix.lower() == ".info" for path in directory.iterdir()),
            ".info overrides are forbidden in the recognition drawer")
    require({path.name for path in directory.iterdir()} == set(REQUIRED), "file inventory differs")
    provenance = (ROOT / "SOURCES.md").read_text(encoding="utf-8")
    database_hash = digest(DATABASE.read_bytes())
    baseline = json.loads((ROOT / "winuae-baseline.json").read_text(encoding="utf-8"))
    require(baseline["database_sha256"] == database_hash, "native baseline database checksum differs")
    require(set(baseline["files"]) == set(REQUIRED), "native baseline inventory differs")
    if args.exporter:
        with tempfile.TemporaryDirectory() as temporary:
            output = Path(temporary) / "rules.ini"
            subprocess.run([str(args.exporter.resolve()), str(DATABASE), str(output)], check=True)
            known = set(re.findall(r"^Name=(.*)$", output.read_text(encoding="ascii"), re.MULTILINE))
    else:
        known = None
    payloads = {}
    for row in rows:
        name, expected = row["Filename"], row["ExpectedType"]
        data = (directory / name).read_bytes()
        require(row["Format"] == REQUIRED[name] and int(row["Size"]) == len(data)
                and row["SHA256"] == digest(data), f"{name}: format, size or checksum mismatch")
        require(row["SHA256"] in provenance and name in provenance, f"{name}: incomplete provenance")
        require(row["DatabaseSHA256"] == database_hash, f"{name}: database scope mismatch")
        if expected != "UNVERIFIED":
            require(baseline["files"][name]["type"] == expected
                    and (known is None or expected in known), f"{name}: expected type mismatch")
        payloads[name] = data
    verify_files(payloads)
    verify_icons(provenance)
    print(f"PASS: {len(rows)} recognition fixtures, {len(ICONS)} icons and database-bound baseline")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, struct.error, KeyError) as error:
        raise SystemExit(f"FAIL: {error}") from error

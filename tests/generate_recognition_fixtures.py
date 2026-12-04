#!/usr/bin/env python3
"""Regenerate the original DefIconsCLI recognition and icon fixture payloads."""

import argparse
import struct
import subprocess
from pathlib import Path

FIXTURES = Path(__file__).resolve().parent / "fixtures"
MOD_NAMES = ("music.mod", "mod.music", "music", "music.txt")
TEXT = b"DefIconsCLI fixture notes\nA small plain ASCII document for Workbench.\n"
SCRIPT = b'.KEY NAME\n.DEF NAME "Amiga"\nEcho "Hello, <NAME>!"\n'
PALETTE = bytes((22, 32, 46, 242, 230, 167, 56, 166, 182, 222, 106, 74))
APPLICATION_TYPES = (b"MODE=Preview", b"(CACHE=Off)", b"VERBOSE")


def iff_chunk(name, payload):
    return name + struct.pack(">I", len(payload)) + payload + b"\0" * (len(payload) % 2)


def iff_form(subtype, *chunks):
    return iff_chunk(b"FORM", subtype + b"".join(iff_chunk(*item) for item in chunks))


def module(title, melody, bass):
    """One ProTracker order with 64 rows and two signed 8-bit instruments."""
    lead_sample = bytes((48 - 6 * (i % 16)) & 255 for i in range(1024))
    bass_sample = bytes((46 if i % 32 < 16 else -46) & 255 for i in range(1024))
    headers = [
        struct.pack(">22sHBBHH", name, len(sample) // 2, 0, volume, 0, 1)
        for name, sample, volume in (
            (b"Saw lead", lead_sample, 48), (b"Pulse bass", bass_sample, 28)
        )
    ]
    headers += [struct.pack(">22sHBBHH", b"", 0, 0, 0, 0, 1)] * 29
    pattern = bytearray(1024)
    for channel, periods, step in ((0, melody, 4), (1, bass, 8)):
        for row, period in zip(range(0, 64, step), periods):
            offset = (row * 4 + channel) * 4
            pattern[offset:offset + 4] = bytes(
                (period >> 8, period & 255, (channel + 1) << 4, 0)
            )
    return (title.ljust(20, b"\0") + b"".join(headers) + b"\x01\x7f"
            + bytes(128) + b"M.K." + pattern + lead_sample + bass_sample)


def scene():
    """A sun over mountains, with four original colours."""
    for y in range(32):
        yield [
            1 if (x - 23) ** 2 + (y - 8) ** 2 <= 16
            else 2 if y >= 16 + abs(x - 10) // 2
            else 3 if y >= 20 + abs(x - 25) // 2
            else 0
            for x in range(32)
        ]


def plane_row(row, plane):
    padded_width = (len(row) + 15) // 16 * 16
    bits = sum(((index >> plane) & 1) << (padded_width - 1 - x)
               for x, index in enumerate(row))
    return bits.to_bytes(padded_width // 8, "big")


def ilbm():
    header = struct.pack(">HHhhBBBBHBBhh", 32, 32, 0, 0, 2, 0, 0, 0, 0,
                         1, 1, 32, 32)
    body = b"".join(plane_row(row, p) for row in scene() for p in range(2))
    return iff_form(b"ILBM", (b"BMHD", header), (b"CMAP", PALETTE), (b"BODY", body))


def sampled_voice():
    # A short triangle wave with a linearly falling amplitude, no repeat.
    body = bytes(((32 - abs(i % 64 - 32) * 2) * (4096 - i) // 2048) & 255
                 for i in range(4096))
    header = struct.pack(">IIIHBBI", len(body), 0, 0, 8000, 1, 0, 65536)
    return iff_form(b"8SVX", (b"VHDR", header), (b"BODY", body))


def jpeg(path, magick):
    rgb = b"".join(PALETTE[index * 3:index * 3 + 3]
                   for row in scene() for index in row)
    subprocess.run([magick, "ppm:-", "-strip", "-sampling-factor", "4:4:4",
                    "-interlace", "none", "-quality", "86", str(path)],
                   input=b"P6\n32 32\n255\n" + rgb, check=True)


def archive():
    """One stored member using the classic level-0 LHA layout."""
    member = b"notes.txt"
    crc = 0
    for byte in TEXT:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0xA001 if crc & 1 else 0)
    dos_date = ((2026 - 1980) << 9 | 12 << 5 | 2) << 16
    header = struct.pack("<5sIIIBBB", b"-lh0-", len(TEXT), len(TEXT),
                         dos_date, 0x20, 0, len(member)) + member
    header += struct.pack("<H", crc)
    return bytes((len(header), sum(header) & 255)) + header + TEXT + b"\0"


def icon_pixels(shape):
    """One 16 by 16 glyph: note, sailboat or diamond."""
    for y in range(16):
        for x in range(16):
            if shape == "classic":
                if (x in (10, 11) and 2 <= y <= 11) or (y in (2, 3) and 6 <= x <= 11):
                    yield 2
                elif (x - 8) ** 2 + (y - 11) ** 2 <= 8:
                    yield 1
                else:
                    yield 0
            elif shape == "newicons":
                if y == 12 and 2 <= x <= 13 or y == 13 and 3 <= x <= 12:
                    yield 3
                elif 3 <= y <= 10 and 8 - (y - 2) <= x <= 8:
                    yield 1 if x == 8 else 2
                else:
                    yield 0
            else:
                distance = abs(x - 7) + abs(y - 7)
                yield 1 + (x + y) % 2 if distance < 5 else 3 if distance < 7 else 0


def icon_planar(pixels):
    # DiskObject Image arrays store complete planes, unlike ILBM's interleaving.
    body = b"".join(plane_row(pixels[y:y + 16], plane)
                    for plane in range(2) for y in range(0, 256, 16))
    return struct.pack(">hhhhhIBBI", 0, 0, 16, 16, 2, 1, 3, 0, 0) + body


def newicons_lines(prefix, pixels):
    def seven_bit(values, width):
        bits = "".join(format(value, f"0{width}b") for value in values)
        bits += "0" * (-len(bits) % 7)
        groups = (int(bits[start:start + 7], 2) for start in range(0, len(bits), 7))
        return bytes(value + (0x20 if value < 80 else 0x51) for value in groups)

    # Start pixel data on a new ToolType so the palette padding is discarded.
    header = b"B" + bytes((0x21 + 16, 0x21 + 16, 0x21, 0x21 + 4))
    return [prefix + header + seven_bit(PALETTE, 8), prefix + seven_bit(pixels, 2)]


def colour_icon(normal, selected):
    face = struct.pack(">BBBBH", 15, 15, 0, 0, len(PALETTE) - 1)
    frames = [struct.pack(">BBBBBBHH", 0, 3, 3, 0, 0, 2, len(pixels) - 1,
                          len(PALETTE) - 1) + pixels + PALETTE
              for pixels in (normal, selected)]
    return iff_form(b"ICON", (b"FACE", face), *((b"IMAG", frame) for frame in frames))


def disk_object(shape):
    normal = bytes(icon_pixels(shape))
    selected = bytes(3 - index if index in (1, 2) else index for index in normal)
    header = bytearray(78)
    struct.pack_into(">HH", header, 0, 0xE310, 1)
    struct.pack_into(">HHHHHI", header, 12, 16, 16, 6, 1, 1, 1)
    struct.pack_into(">I", header, 26, 1)
    struct.pack_into(">I", header, 44, 1)
    header[48] = 4  # WBPROJECT
    struct.pack_into(">IIiiIII", header, 50, 1, 1, -2147483648, -2147483648, 0, 0, 4096)
    entries = list(APPLICATION_TYPES)
    if shape == "classic":
        entries.append(b"(mode=DuplicateTest)")
    elif shape == "newicons":
        entries += [b" ", b"*** DON'T EDIT THE FOLLOWING LINES!! ***"]
        entries += newicons_lines(b"IM1=", normal) + newicons_lines(b"IM2=", selected)

    def c_string(value):
        return struct.pack(">I", len(value) + 1) + value + b"\0"

    return (header + icon_planar(normal) + icon_planar(selected)
            + c_string(b"SYS:Utilities/MultiView")
            + struct.pack(">I", 4 * (len(entries) + 1))
            + b"".join(c_string(entry) for entry in entries)
            + (colour_icon(normal, selected) if shape == "colour" else b""))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=FIXTURES)
    parser.add_argument("--magick", default="magick")
    parser.add_argument("--vasm", default="vasmm68k_mot")
    args = parser.parse_args()
    files = args.output / "files"
    icons = args.output / "icons"
    files.mkdir(parents=True, exist_ok=True)
    icons.mkdir(parents=True, exist_ok=True)

    music = module(b"Harbour Lights", [428, 339, 285, 339, 381, 320, 254, 320] * 2,
                   [856, 856, 762, 762, 856, 856, 762, 856])
    second = module(b"Signal Flags", [320, 254, 285, 214, 285, 339, 320, 381] * 2,
                    [640, 570, 678, 762, 640, 570, 678, 856])
    payloads = dict.fromkeys(MOD_NAMES, music)
    payloads.update({
        "signal-flags.mod": second,
        "sunrise.ilbm": ilbm(),
        "triangle.8svx": sampled_voice(),
        "notes.txt": TEXT,
        "hello.script": SCRIPT,
        "notes.lha": archive(),
        "unknown.bin": bytes.fromhex("F1 EB 9D 00 DB 8C B6 00 93 10 F2 E7 A9 00"),
        "empty": b"",
    })
    for name, data in payloads.items():
        (files / name).write_bytes(data)

    jpeg(files / "sunrise.jpg", args.magick)
    subprocess.run([args.vasm, "-quiet", "-m68000", "-Fhunkexe", "-o",
                    str(files / "return-zero"), str(FIXTURES / "return-zero.s")],
                   check=True)
    for shape in ("classic", "newicons", "colour"):
        (icons / f"{shape}.info").write_bytes(disk_object(shape))


if __name__ == "__main__":
    main()

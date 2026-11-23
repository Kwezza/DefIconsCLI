#!/usr/bin/env python3

import argparse
import hashlib
import json
import struct
from pathlib import Path


DISK_OBJECT_MAGIC = b"\xE3\x10"
DISK_OBJECT_VERSION = 1
DISK_OBJECT_HEADER_SIZE = 78


def u16(data, offset):
    return struct.unpack_from(">H", data, offset)[0]


def u32(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def find_newicons(data):
    count_normal = data.count(b"IM1=")
    count_selected = data.count(b"IM2=")
    return count_normal > 0 and count_selected > 0, (
        count_normal,
        count_selected,
    )


def find_icon_iff(data):
    offset = 0
    while True:
        offset = data.find(b"FORM", offset)
        if offset < 0:
            return None
        if offset + 20 <= len(data):
            size = u32(data, offset + 4)
            end = offset + 8 + size + (size & 1)
            if (
                end <= len(data)
                and data[offset + 8 : offset + 12] == b"ICON"
                and b"FACE" in data[offset + 12 : end]
                and b"IMAG" in data[offset + 12 : end]
            ):
                return offset, end
        offset += 4


def image_depths(data):
    if len(data) < DISK_OBJECT_HEADER_SIZE:
        return ()

    offset = DISK_OBJECT_HEADER_SIZE
    if data[48] in (1, 2):
        offset += 56
    depths = []
    for pointer_offset in (22, 26):
        if u32(data, pointer_offset) == 0:
            depths.append(None)
            continue
        if offset + 20 > len(data):
            return ()
        width = u16(data, offset + 4)
        height = u16(data, offset + 6)
        depth = u16(data, offset + 8)
        if width == 0 or height == 0 or depth == 0 or depth > 8:
            return ()
        row_bytes = ((width + 15) // 16) * 2
        data_size = row_bytes * height * depth
        if offset + 20 + data_size > len(data):
            return ()
        depths.append(depth)
        offset += 20 + data_size
    return tuple(depths)


def inspect_icon(path):
    data = path.read_bytes()
    if len(data) < DISK_OBJECT_HEADER_SIZE:
        raise ValueError("short .info file")
    if data[:2] != DISK_OBJECT_MAGIC or u16(data, 2) != DISK_OBJECT_VERSION:
        raise ValueError("not a Workbench DiskObject")

    is_newicons, newicon_counts = find_newicons(data)
    icon_iff = find_icon_iff(data)
    depths = image_depths(data)
    has_normal = u32(data, 22) != 0
    has_selected = u32(data, 26) != 0

    if is_newicons:
        detected_format = "NEWICONS"
        confidence = "HIGH"
        evidence = (
            f"ToolType signatures IM1=({newicon_counts[0]}),"
            f" IM2=({newicon_counts[1]})"
        )
    elif icon_iff is not None:
        detected_format = "GLOWICON_COLORICON"
        confidence = "HIGH"
        evidence = (
            f"bounded IFF FORM/ICON at 0x{icon_iff[0]:X} "
            "containing FACE and IMAG chunks"
        )
    elif depths and any(depth is not None for depth in depths):
        detected_format = "CLASSIC_PLANAR"
        confidence = "HIGH"
        evidence = (
            "valid DiskObject planar image structures "
            f"(normalDepth={depths[0]}, selectedDepth={depths[1]}) "
            "without a recognised extended payload"
        )
    else:
        detected_format = "UNKNOWN"
        confidence = "LOW"
        evidence = (
            "Workbench DiskObject signature present, but no complete planar "
            "or recognised extended image structure was found"
        )

    return {
        "detectedFormat": detected_format,
        "detectionConfidence": confidence,
        "formatEvidence": evidence,
        "fileSize": len(data),
        "sha256": hashlib.sha256(data).hexdigest().upper(),
        "hasNormalImage": has_normal,
        "hasSelectedImage": has_selected,
    }


def update_manifest(icon_root, manifest_path):
    entries = json.loads(manifest_path.read_text(encoding="utf-8"))
    icon_paths = sorted(icon_root.rglob("*.info"))
    if len(icon_paths) != len(entries):
        raise ValueError(
            f"manifest has {len(entries)} entries but {len(icon_paths)} icons exist"
        )

    seen = set()
    for entry in entries:
        relative_path = entry["relativePath"].replace("/", "\\")
        icon_path = icon_root / Path(relative_path)
        if not icon_path.is_file():
            raise ValueError(f"manifest icon is missing: {relative_path}")
        if icon_path in seen:
            raise ValueError(f"duplicate manifest entry: {relative_path}")
        seen.add(icon_path)
        inspected = inspect_icon(icon_path)
        if entry["fileSize"] != inspected["fileSize"]:
            raise ValueError(f"manifest file size changed: {relative_path}")
        if entry["sha256"].upper() != inspected["sha256"]:
            raise ValueError(f"fixture bytes changed: {relative_path}")
        entry.update(inspected)

    if seen != set(icon_paths):
        raise ValueError("manifest and icon fixture inventory differ")
    manifest_path.write_text(
        json.dumps(entries, indent=2, ensure_ascii=True) + "\n",
        encoding="utf-8",
    )
    return entries


def main():
    parser = argparse.ArgumentParser(
        description="Classify DefIconsCLI Amiga .info fixture image formats."
    )
    parser.add_argument(
        "--icons", default="TestsIcons/test-icons",
        help="root containing .info fixtures",
    )
    parser.add_argument(
        "--manifest",
        default="test-output/icon-format-manifest.json",
        help="manifest to validate and update",
    )
    args = parser.parse_args()

    entries = update_manifest(Path(args.icons), Path(args.manifest))
    counts = {}
    for entry in entries:
        counts[entry["detectedFormat"]] = counts.get(
            entry["detectedFormat"], 0
        ) + 1
    print(f"inspected={len(entries)}")
    for name in sorted(counts):
        print(f"{name}={counts[name]}")


if __name__ == "__main__":
    main()

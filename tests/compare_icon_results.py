#!/usr/bin/env python3

import argparse
import hashlib
import json
from pathlib import Path


CASES = {
    "classic": Path("TestsIcons/test-icons/OS1.3/Prefs.info"),
    "newicons": Path("TestsIcons/test-icons/Newicons/Apps.info"),
    "glowicon": Path("TestsIcons/test-icons/ColorIcons/AmigaMail.info"),
}


def sha256(data):
    return hashlib.sha256(data).hexdigest().upper()


def extended_tail(data, label):
    if label == "newicons":
        offset = data.find(b"IM1=")
    elif label == "glowicon":
        offset = data.find(b"FORM")
        if offset >= 0 and data[offset + 8 : offset + 12] != b"ICON":
            offset = -1
    else:
        return b""
    return data[offset:] if offset >= 0 else None


def compare_case(label, source_path, result_root):
    source = source_path.read_bytes()
    clone_path = result_root / f"{label}-clone.info"
    seticon_path = result_root / f"{label}-seticon.info"
    clone = clone_path.read_bytes()
    seticon = seticon_path.read_bytes()
    source_tail = extended_tail(source, label)
    result_tail = extended_tail(seticon, label)

    if label != "classic" and (
        source_tail is None or result_tail is None
    ):
        raise ValueError(f"{label}: expected extended payload is missing")

    return {
        "case": label,
        "sourcePath": source_path.as_posix(),
        "sourceSize": len(source),
        "sourceSha256": sha256(source),
        "cloneByteIdentical": source == clone,
        "seticonContainerByteIdentical": source == seticon,
        "extendedArtworkByteIdentical": (
            source_tail == result_tail if label != "classic" else None
        ),
    }


def main():
    parser = argparse.ArgumentParser(
        description="Compare downloaded native Priority 4 icon results."
    )
    parser.add_argument(
        "--results", default="test-output/priority4-native-icons"
    )
    parser.add_argument(
        "--report",
        default="test-output/priority4-native-icon-comparison.json",
    )
    args = parser.parse_args()

    results = [
        compare_case(label, source_path, Path(args.results))
        for label, source_path in CASES.items()
    ]
    if any(not result["cloneByteIdentical"] for result in results):
        raise SystemExit("CLONEICON output differs from source")
    if any(
        result["extendedArtworkByteIdentical"] is False
        for result in results
    ):
        raise SystemExit("extended artwork changed after SETICON")

    Path(args.report).write_text(
        json.dumps(results, indent=2, ensure_ascii=True) + "\n",
        encoding="utf-8",
    )
    for result in results:
        print(
            f"{result['case']}: clone={result['cloneByteIdentical']} "
            f"extended={result['extendedArtworkByteIdentical']}"
        )


if __name__ == "__main__":
    main()

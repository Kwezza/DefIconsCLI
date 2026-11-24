#!/usr/bin/env python3
import shutil
import subprocess
import sys
from pathlib import Path


def run_merge(
    merger: Path,
    database: Path,
    definition: Path,
    output: Path,
    extra_arguments: list[str],
) -> None:
    subprocess.run(
        [
            str(merger),
            str(database),
            str(definition),
            str(output),
            "--overwrite",
            *extra_arguments,
        ],
        check=True,
    )


def main() -> int:
    if len(sys.argv) != 6:
        print(
            "Usage: prepare_68000_fixtures.py MERGER DATABASE FLAC_JSON "
            "CORRECTED_JSON OUTPUT_DIRECTORY",
            file=sys.stderr,
        )
        return 2

    merger = Path(sys.argv[1]).resolve()
    database = Path(sys.argv[2]).resolve()
    flac_json = Path(sys.argv[3]).resolve()
    corrected_json = Path(sys.argv[4]).resolve()
    output_directory = Path(sys.argv[5]).resolve()
    source = database.read_bytes()

    output_directory.mkdir(parents=True, exist_ok=True)
    database_124 = output_directory / "deficons-124.prefs"
    database_125 = output_directory / "deficons-125-flac.prefs"
    corrected_125 = output_directory / "deficons-125-flac-corrected.prefs"

    shutil.copyfile(database, database_124)
    run_merge(merger, database, flac_json, database_125, [])
    run_merge(
        merger,
        database_125,
        corrected_json,
        corrected_125,
        ["REPLACE"],
    )

    (output_directory / "empty.prefs").write_bytes(b"")
    (output_directory / "truncated.prefs").write_bytes(source[:-1])

    malformed_hunk = bytearray(source)
    malformed_hunk[20:24] = b"\xff\xff\xff\xff"
    (output_directory / "malformed-hunk.prefs").write_bytes(
        bytes(malformed_hunk)
    )

    invalid_hierarchy = bytearray(source)
    invalid_hierarchy[41] = 2
    (output_directory / "invalid-hierarchy.prefs").write_bytes(
        bytes(invalid_hierarchy)
    )
    (output_directory / "invalid-flac.json").write_text(
        '{"schemaVersion":1,"format":"DefIconsType","type":\n',
        encoding="ascii",
    )
    (output_directory / "truncated-flac.json").write_text(
        '{"schemaVersion":1,"format":"DefIconsType","type":"flac"',
        encoding="ascii",
    )
    (output_directory / "missing-field.json").write_text(
        '{"schemaVersion":1,"format":"DefIconsType","type":"flac"}',
        encoding="ascii",
    )
    (output_directory / "invalid-field.json").write_text(
        '{"schemaVersion":99,"format":"DefIconsType","type":"flac"}',
        encoding="ascii",
    )

    print(f"Prepared 68000 fixtures in {output_directory}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

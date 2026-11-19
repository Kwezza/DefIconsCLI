import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def run(command, *, success=True):
    completed = subprocess.run(
        [str(part) for part in command],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    if (completed.returncode == 0) != success:
        raise AssertionError(
            f"command returned {completed.returncode}: {' '.join(map(str, command))}\n"
            f"stdout: {completed.stdout}\n"
            f"stderr: {completed.stderr}"
        )
    return completed


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def comparable_rules(rules):
    return [
        {key: value for key, value in rule.items() if key != "binaryOffset"}
        for rule in rules
    ]


def main():
    if len(sys.argv) != 5:
        raise SystemExit(
            "Usage: test_merge.py MERGE EXPORTER DATABASE FLAC_JSON"
        )

    merger = Path(sys.argv[1]).resolve()
    exporter = Path(sys.argv[2]).resolve()
    database = Path(sys.argv[3]).resolve()
    flac_json = Path(sys.argv[4]).resolve()
    original_hash = sha256(database)
    assert original_hash == (
        "3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba"
    )

    with tempfile.TemporaryDirectory(prefix="deficons-merge-") as directory:
        work = Path(directory)
        merged = work / "merged.prefs"
        original_export = work / "original.json"
        merged_export = work / "merged.json"

        merged_run = run([merger, database, flac_json, merged])
        assert "Inserted: flac" in merged_run.stdout
        assert "Parent: sound" in merged_run.stdout
        assert "Placement: LAST" in merged_run.stdout
        assert len(database.read_bytes()) == 2752
        assert len(merged.read_bytes()) == 2776

        run([exporter, database, original_export])
        run([exporter, merged, merged_export])
        original_doc = json.loads(original_export.read_text())
        merged_doc = json.loads(merged_export.read_text())
        assert original_doc["database"]["typeCount"] == 124
        assert merged_doc["database"]["typeCount"] == 125

        original_types = original_doc["types"]
        merged_types = merged_doc["types"]
        names = [entry["name"] for entry in merged_types]
        assert names.count("flac") == 1
        flac_index = names.index("flac")
        assert names[flac_index - 1] == "wav"
        assert names[flac_index + 1] == "picture"
        assert merged_types[flac_index]["parent"] == "sound"

        for index, original in enumerate(original_types):
            current = merged_types[index if index < flac_index else index + 1]
            for field in ("name", "parent", "rawRecordHex"):
                assert current[field] == original[field], (
                    f"existing type changed: {original['name']}, field {field}"
                )
            assert comparable_rules(current["rules"]) == comparable_rules(
                original["rules"]
            ), f"recognition rules changed: {original['name']}"

        imported = json.loads(flac_json.read_text())["type"]
        added = merged_types[flac_index]
        assert comparable_rules(added["rules"]) == comparable_rules(
            imported["rules"]
        )
        assert added["recordSize"] == 24
        assert added["rawRecordHex"] == (
            "666C61630001000004664C61430705233F2E666C61630000"
        )

        run([merger, database, flac_json, merged], success=False)
        assert merged.exists()
        before = merged.read_bytes()
        run([merger, database, flac_json, merged, "--overwrite"])
        assert merged.read_bytes() == before

        duplicate_output = work / "duplicate.prefs"
        run(
            [merger, merged, flac_json, duplicate_output],
            success=False,
        )
        assert not duplicate_output.exists()

        alias_before = database.read_bytes()
        run([merger, database, flac_json, database], success=False)
        assert database.read_bytes() == alias_before
        run(
            [merger, database, flac_json, "ENV:deficons.prefs"],
            success=False,
        )

        missing = json.loads(flac_json.read_text())
        missing["type"]["parent"] = "does-not-exist"
        missing_json = work / "missing.json"
        missing_json.write_text(json.dumps(missing))
        failed_output = work / "failed.prefs"
        run(
            [merger, database, missing_json, failed_output],
            success=False,
        )
        assert not failed_output.exists()
        assert sha256(database) == original_hash

    print(
        "Original types: 124\n"
        "Merged types: 125\n"
        "Added types: 1\n"
        "Removed types: 0\n"
        "Changed existing types: 0\n"
        "Inserted: flac\n"
        "Parent: sound\n"
        "Placement: LAST"
    )


if __name__ == "__main__":
    main()

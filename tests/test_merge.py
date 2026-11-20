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


def match_type(name, operands, parent="sound"):
    rules = []
    for operand in operands:
        length = len(operand)
        encoded_length = 0x80 if length == 128 else length
        rules.append(
            {
                "opcode": 1,
                "action": "MATCH",
                "rawOperandsHex": (
                    bytes((0, 8, encoded_length)) + operand
                ).hex().upper(),
                "offset": 8,
                "length": length,
                "bytesHex": operand.hex().upper(),
            }
        )
    rules.append({"opcode": 0, "action": "END", "rawOperandsHex": ""})
    return {
        "schemaVersion": 1,
        "format": "DefIconsType",
        "type": {"name": name, "parent": parent, "rules": rules},
    }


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

        flac_definition = work / "flac-export.json"
        run([exporter, merged, flac_definition, "TYPE=flac"])
        identical = work / "identical.prefs"
        identical_run = run(
            [merger, merged, flac_definition, identical, "REPLACE"]
        )
        assert "Recognition definition unchanged" in identical_run.stdout
        assert identical.read_bytes() == merged.read_bytes()

        corrected_json = flac_json.parent / "flac-corrected.json"
        corrected = work / "corrected.prefs"
        run([merger, merged, corrected_json, corrected, "REPLACE"])
        corrected_export = work / "corrected.json"
        run([exporter, corrected, corrected_export])
        corrected_doc = json.loads(corrected_export.read_text())
        corrected_types = corrected_doc["types"]
        corrected_flac_index = [
            item["name"] for item in corrected_types
        ].index("flac")
        assert corrected_flac_index == flac_index
        assert corrected_types[corrected_flac_index]["parent"] == "sound"
        assert corrected_types[corrected_flac_index]["rules"][0]["offset"] == 10
        for index, before in enumerate(merged_types):
            if index != flac_index:
                assert corrected_types[index]["rawRecordHex"] == (
                    before["rawRecordHex"]
                )
                assert corrected_types[index]["parent"] == before["parent"]

        restored = work / "restored.prefs"
        run([merger, corrected, flac_definition, restored, "REPLACE"])
        assert restored.read_bytes() == merged.read_bytes()

        changed_case_doc = json.loads(flac_definition.read_text())
        changed_case_doc["type"]["name"] = "FLAC"
        changed_case_json = work / "flac-case.json"
        changed_case_json.write_text(json.dumps(changed_case_doc))
        case_output = work / "case-output.prefs"
        case_run = run(
            [merger, merged, changed_case_json, case_output, "REPLACE"]
        )
        assert "Existing type-name spelling retained" in case_run.stdout
        assert case_output.read_bytes() == merged.read_bytes()

        for options in (
            ["REPLACE", "FIRST"],
            ["REPLACE", "LAST"],
            ["REPLACE", "BEFORE=wav"],
            ["REPLACE", "AFTER=mp2"],
            ["REPLACE", "REPLACE"],
        ):
            rejected = work / f"replace-args-{len(list(work.glob('*')))}.prefs"
            run(
                [merger, merged, flac_definition, rejected, *options],
                success=False,
            )
            assert not rejected.exists()

        missing_definition = json.loads(flac_definition.read_text())
        missing_definition["type"]["name"] = "missing"
        missing_definition["type"]["parent"] = "sound"
        missing_json = work / "replace-missing.json"
        missing_json.write_text(json.dumps(missing_definition))
        missing_output = work / "replace-missing.prefs"
        run(
            [merger, merged, missing_json, missing_output, "REPLACE"],
            success=False,
        )
        assert not missing_output.exists()

        wrong_parent_doc = json.loads(flac_definition.read_text())
        wrong_parent_doc["type"]["parent"] = "picture"
        wrong_parent_json = work / "replace-parent.json"
        wrong_parent_json.write_text(json.dumps(wrong_parent_doc))
        wrong_parent_output = work / "replace-parent.prefs"
        run(
            [
                merger,
                merged,
                wrong_parent_json,
                wrong_parent_output,
                "REPLACE",
            ],
            success=False,
        )
        assert not wrong_parent_output.exists()

        parent_definition = work / "sound-export.json"
        run([exporter, merged, parent_definition, "TYPE=sound"])
        parent_modified_doc = json.loads(parent_definition.read_text())
        parent_modified_doc["type"]["rules"] = [
            {"opcode": 0, "action": "END", "rawOperandsHex": ""}
        ]
        parent_modified_json = work / "sound-modified.json"
        parent_modified_json.write_text(json.dumps(parent_modified_doc))
        parent_modified = work / "sound-modified.prefs"
        run(
            [merger, merged, parent_modified_json, parent_modified, "REPLACE"]
        )
        parent_modified_export = work / "sound-modified-export.json"
        run([exporter, parent_modified, parent_modified_export])
        parent_modified_types = json.loads(
            parent_modified_export.read_text()
        )["types"]
        merged_sound_index = [
            item["name"] for item in merged_types
        ].index("sound")
        assert comparable_rules(
            parent_modified_types[merged_sound_index]["rules"]
        ) == comparable_rules(parent_modified_doc["type"]["rules"])
        for index, before in enumerate(merged_types):
            if index != merged_sound_index:
                assert parent_modified_types[index]["rawRecordHex"] == (
                    before["rawRecordHex"]
                )
                assert parent_modified_types[index]["parent"] == before["parent"]
        parent_restored = work / "sound-restored.prefs"
        run(
            [
                merger,
                parent_modified,
                parent_definition,
                parent_restored,
                "REPLACE",
            ]
        )
        assert parent_restored.read_bytes() == merged.read_bytes()

        unsafe_source = (
            Path("tests/generated/DefaultIconsCrashInvestigation/"
                 "C-long-printable.prefs").resolve()
        )
        unsafe_target = work / "unsafe-target.json"
        run(
            [
                exporter,
                unsafe_source,
                unsafe_target,
                "TYPE=crashCprint",
            ]
        )
        repaired_doc = json.loads(unsafe_target.read_text())
        repaired_doc["type"]["rules"] = [
            {"opcode": 0, "action": "END", "rawOperandsHex": ""}
        ]
        repaired_json = work / "unsafe-repaired.json"
        repaired_json.write_text(json.dumps(repaired_doc))
        repaired_output = work / "unsafe-repaired.prefs"
        run(
            [
                merger,
                unsafe_source,
                repaired_json,
                repaired_output,
                "REPLACE",
            ]
        )
        run([exporter, repaired_output, work / "unsafe-repaired-export.json"])

        original_sound_children = [
            item["name"]
            for item in original_types
            if item["parent"] == "sound"
        ]
        positioned = {}
        placements = [
            ("first", ["FIRST"], 0, None),
            ("last", ["LAST"], len(original_sound_children), None),
            (
                "before",
                ["BEFORE=mp2"],
                original_sound_children.index("mp2"),
                None,
            ),
            (
                "after",
                ["AFTER=mp2"],
                original_sound_children.index("mp2") + 1,
                None,
            ),
        ]
        for label, option, expected_index, _ in placements:
            output = work / f"{label}.prefs"
            completed = run([merger, database, flac_json, output, *option])
            assert f"Placement: {label.upper()}" in completed.stdout
            export = work / f"{label}.json"
            run([exporter, output, export])
            children = [
                item["name"]
                for item in json.loads(export.read_text())["types"]
                if item["parent"] == "sound"
            ]
            assert children[expected_index] == "flac"
            assert [name for name in children if name != "flac"] == (
                original_sound_children
            )
            positioned[label] = output

        assert positioned["last"].read_bytes() == merged.read_bytes()
        before_first = work / "before-first.prefs"
        run(
            [
                merger,
                database,
                flac_json,
                before_first,
                f"BEFORE={original_sound_children[0]}",
            ]
        )
        assert positioned["first"].read_bytes() == before_first.read_bytes()
        after_last = work / "after-last.prefs"
        run(
            [
                merger,
                database,
                flac_json,
                after_last,
                f"AFTER={original_sound_children[-1]}",
            ]
        )
        assert positioned["last"].read_bytes() == after_last.read_bytes()

        for option in ("BEFORE=picture", "AFTER=jpeg", "BEFORE=flac"):
            rejected = work / f"rejected-{len(list(work.glob('*')))}.prefs"
            run(
                [merger, database, flac_json, rejected, option],
                success=False,
            )
            assert not rejected.exists()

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

        unsafe = match_type("unsafe", [b"\0" * 20 + b"A"])
        unsafe_json = work / "unsafe.json"
        unsafe_json.write_text(json.dumps(unsafe))
        unsafe_output = work / "unsafe.prefs"
        unsafe_run = run(
            [merger, database, unsafe_json, unsafe_output],
            success=False,
        )
        assert "limit 80" in unsafe_run.stderr
        assert not unsafe_output.exists()

        exact80 = match_type("boundary80", [b"\0" * 20])
        exact80_json = work / "boundary80.json"
        exact80_json.write_text(json.dumps(exact80))
        boundary_output = work / "boundary80.prefs"
        run([merger, database, exact80_json, boundary_output])
        boundary_hash = sha256(boundary_output)
        exported_boundary = work / "boundary80-export.json"
        run([exporter, boundary_output, exported_boundary])
        assert "boundary80" in {
            item["name"]
            for item in json.loads(exported_boundary.read_text())["types"]
        }

        multi_unsafe = match_type(
            "multi-unsafe",
            [b"A" * 81, b"B" * 100, b"\0" * 33, b'"' * 80],
        )
        multi_unsafe_json = work / "multi-unsafe.json"
        multi_unsafe_json.write_text(json.dumps(multi_unsafe))
        protected_output = work / "protected.prefs"
        protected_output.write_bytes(b"protected destination contents")
        protected_before = protected_output.read_bytes()
        multi_run = run(
            [
                merger,
                boundary_output,
                multi_unsafe_json,
                protected_output,
                "--overwrite",
            ],
            success=False,
        )
        assert "4 incompatible operands" in multi_run.stderr
        for length in (81, 100, 132, 160):
            assert f"escaped length of {length} characters" in (
                multi_run.stderr
            )
        assert protected_output.read_bytes() == protected_before
        assert sha256(boundary_output) == boundary_hash
        assert not list(work.glob("*.merge.tmp"))
        assert not list(work.glob("DIC*.tmp"))

        valid_after_json = work / "valid-after.json"
        valid_after_json.write_text(
            json.dumps(match_type("valid-after", [b"C" * 80]))
        )
        sequential_output = work / "sequential.prefs"
        run(
            [
                merger,
                boundary_output,
                valid_after_json,
                sequential_output,
            ]
        )
        sequential_export = work / "sequential.json"
        run([exporter, sequential_output, sequential_export])
        sequential_names = [
            item["name"]
            for item in json.loads(sequential_export.read_text())["types"]
        ]
        assert sequential_names.count("boundary80") == 1
        assert sequential_names.count("valid-after") == 1

        rejection_inputs = [
            ("malformed", b"{", boundary_output, "malformed.json"),
            (
                "duplicate",
                flac_json.read_bytes(),
                merged,
                "duplicate-existing.json",
            ),
        ]
        unsupported = json.loads(flac_json.read_text())
        unsupported["type"]["rules"][0]["opcode"] = 99
        unsupported["type"]["rules"][0]["action"] = "UNKNOWN"
        rejection_inputs.append(
            (
                "unsupported",
                json.dumps(unsupported).encode(),
                boundary_output,
                "unsupported.json",
            )
        )
        invalid_source = work / "invalid-source.prefs"
        invalid_source.write_bytes(b"not a DefIcons database")
        rejection_inputs.append(
            (
                "invalid-source",
                flac_json.read_bytes(),
                invalid_source,
                "invalid-source-type.json",
            )
        )
        for label, contents, source, filename in rejection_inputs:
            rejection_json = work / filename
            rejection_json.write_bytes(contents)
            rejection_destination = work / f"{label}-existing.prefs"
            rejection_destination.write_bytes(
                f"known {label} destination".encode()
            )
            destination_before = rejection_destination.read_bytes()
            source_before = source.read_bytes()
            run(
                [
                    merger,
                    source,
                    rejection_json,
                    rejection_destination,
                    "--overwrite",
                ],
                success=False,
            )
            assert rejection_destination.read_bytes() == destination_before
            assert source.read_bytes() == source_before
            assert not list(work.glob("*.merge.tmp"))
            assert not list(work.glob("DIC*.tmp"))

        os41 = (
            Path("tests/fixtures/DefIconsVersions/4.1/DefIcons.prefs")
            .resolve()
        )
        os41_output = work / "os41-output.prefs"
        os41_output.write_bytes(b"os41 protected output")
        os41_output_before = os41_output.read_bytes()
        os41_run = run(
            [merger, os41, flac_json, os41_output, "--overwrite"],
            success=False,
        )
        assert "country" in os41_run.stderr
        assert "132" in os41_run.stderr
        assert "limit 80" in os41_run.stderr
        assert os41_output.read_bytes() == os41_output_before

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

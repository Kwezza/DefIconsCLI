import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def run(*args, expect_success=True):
    result = subprocess.run(args, capture_output=True, text=True)
    if (result.returncode == 0) != expect_success:
        raise AssertionError(
            f"unexpected exit {result.returncode} for {args}: "
            f"{result.stdout}{result.stderr}"
        )
    return result


def rule(type_record, action):
    return next(rule for rule in type_record["rules"]
                if rule["action"] == action)


def portable(type_record):
    return {
        "name": type_record["name"],
        "parent": type_record["parent"],
        "rules": [
            {key: value for key, value in entry.items()
             if key != "binaryOffset"}
            for entry in type_record["rules"]
        ],
    }


def contains_source_details(value):
    forbidden = {
        "binaryOffset", "index", "parentIndex", "generation",
        "hasChildren", "recordSize", "transitionSize",
        "rawRecordHex", "hierarchyTransitionHex",
    }
    if isinstance(value, dict):
        return bool(forbidden.intersection(value)) or any(
            contains_source_details(item) for item in value.values()
        )
    if isinstance(value, list):
        return any(contains_source_details(item) for item in value)
    return False


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Usage: test_json.py EXPORTER SAMPLE")

    exporter = str(Path(sys.argv[1]).resolve())
    sample = Path(sys.argv[2]).resolve()
    original_hash = hashlib.sha256(sample.read_bytes()).hexdigest()
    assert original_hash == (
        "3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba"
    )

    with tempfile.TemporaryDirectory() as temporary:
        directory = Path(temporary)
        first_path = directory / "first.json"
        second_path = directory / "second.json"
        run(exporter, sample, first_path)
        run(exporter, sample, second_path)
        assert first_path.read_bytes() == second_path.read_bytes()

        document = json.loads(first_path.read_text(encoding="ascii"))
        assert document["schemaVersion"] == 1
        assert document["format"] == "DefIcons"
        assert document["database"] == {
            "typeCount": 124,
            "hunkType": "HUNK_DATA",
            "sourceSize": 2752,
            "payloadOffset": 32,
            "payloadSize": 2716,
        }

        types = document["types"]
        assert len(types) == 124
        assert [item["index"] for item in types] == list(range(124))
        by_name = {item["name"]: item for item in types}
        assert len(by_name) == len(types)
        for item in types:
            if item["parent"] is None:
                assert item["parentIndex"] is None
                assert item["generation"] == 1
            else:
                parent = types[item["parentIndex"]]
                assert item["parent"] == parent["name"]
                assert item["generation"] == parent["generation"] + 1
            assert item["hasChildren"] == any(
                child["parentIndex"] == item["index"] for child in types
            )
            assert bytes.fromhex(item["rawRecordHex"])[-1] == 0
            assert bytes.fromhex(item["hierarchyTransitionHex"]) == bytes(
                filter(lambda value: value in (1, 2),
                       bytes.fromhex(item["hierarchyTransitionHex"]))
            )
            assert [entry["binaryOffset"] for entry in item["rules"]] == sorted(
                entry["binaryOffset"] for entry in item["rules"]
            )
            assert item["rules"][-1]["action"] == "END"

        mp3 = by_name["mp3"]
        assert mp3["binaryOffset"] == 65
        assert mp3["parent"] == "sound"
        assert [entry["action"] for entry in mp3["rules"]] == [
            "NAMEPATTERN", "OR", "MATCH", "END"
        ]
        assert mp3["rules"][0]["pattern"] == "#?.mp3"
        assert mp3["rules"][2] == {
            "opcode": 1,
            "action": "MATCH",
            "binaryOffset": 78,
            "rawOperandsHex": "000002FFFB",
            "offset": 0,
            "length": 2,
            "bytesHex": "FFFB",
        }

        wav = rule(by_name["wav"], "MATCH")
        assert (wav["offset"], wav["length"], wav["bytesHex"]) == (
            8, 4, "57415645"
        )
        assert [entry["action"] for entry in by_name["gif"]["rules"]] == [
            "MATCH", "OR", "MATCH", "END"
        ]
        assert [entry["bytesHex"] for entry in by_name["gif"]["rules"]
                if entry["action"] == "MATCH"] == [
                    "474946383761", "474946383961"
                ]
        assert [entry["action"] for entry in by_name["brush"]["rules"]] == [
            "MATCH", "SEARCH", "END"
        ]
        guide = rule(by_name["amigaguide"], "SEARCHSKIPSPACES")
        assert guide["length"] == -9
        assert guide["bytesHex"] == "406461746162617365"
        protection = rule(by_name["script"], "PROTECTION")
        assert (protection["mask"], protection["value"]) == (64, 64)
        filesize = rule(by_name["prefs"], "FILESIZE")
        assert filesize["rawOperandsHex"] == "FFFFFFE8"
        assert filesize["value"] == 4294967272
        assert [entry["action"] for entry in by_name["ascii"]["rules"]] == [
            "ISASCII", "MACROCLASS", "END"
        ]
        assert [entry["action"] for entry in by_name["loadmodule"]["rules"]] == [
            "SEARCH", "MATCH", "MATCH", "OR", "PROTECTION", "END"
        ]

        assert hashlib.sha256(first_path.read_bytes()).hexdigest() == (
            "78090458fa1c866a94d0183e2938681cdbdd098cd061042c65e853ac73d7bb30"
        )

        targeted_names = (
            "mp3", "gif", "brush", "loadmodule", "prefs", "ascii",
            "postscript", "kickstart", "sound", "project",
        )
        for name in targeted_names:
            output_path = directory / f"{name}.json"
            repeated_path = directory / f"{name}-again.json"
            run(exporter, sample, output_path, f"TYPE={name}")
            run(exporter, sample, repeated_path, f"TYPE={name}")
            assert output_path.read_bytes() == repeated_path.read_bytes()
            targeted = json.loads(output_path.read_text(encoding="ascii"))
            assert targeted["schemaVersion"] == 1
            assert targeted["format"] == "DefIconsType"
            assert targeted["type"] == portable(by_name[name])
            assert not contains_source_details(targeted)

        case_path = directory / "case.json"
        run(exporter, sample, case_path, "TYPE=Mp3")
        assert json.loads(case_path.read_text(encoding="ascii"))["type"][
            "name"
        ] == "mp3"

        targeted_mp3 = json.loads(
            (directory / "mp3.json").read_text(encoding="ascii")
        )
        assert targeted_mp3["type"]["parent"] == "sound"
        assert [entry["action"] for entry in targeted_mp3["type"]["rules"]] == [
            "NAMEPATTERN", "OR", "MATCH", "END"
        ]
        assert targeted_mp3["type"]["rules"][0]["pattern"] == "#?.mp3"
        assert targeted_mp3["type"]["rules"][1]["rawOperandsHex"] == ""
        assert targeted_mp3["type"]["rules"][2] == {
            "opcode": 1,
            "action": "MATCH",
            "rawOperandsHex": "000002FFFB",
            "offset": 0,
            "length": 2,
            "bytesHex": "FFFB",
        }

        assert [entry["action"] for entry in json.loads(
            (directory / "gif.json").read_text()
        )["type"]["rules"]] == ["MATCH", "OR", "MATCH", "END"]
        assert [entry["action"] for entry in json.loads(
            (directory / "brush.json").read_text()
        )["type"]["rules"]] == ["MATCH", "SEARCH", "END"]
        loadmodule_target = json.loads(
            (directory / "loadmodule.json").read_text()
        )["type"]
        assert rule(loadmodule_target, "PROTECTION") == {
            "opcode": 6,
            "action": "PROTECTION",
            "rawOperandsHex": "0000000200000002",
            "mask": 2,
            "value": 2,
        }
        prefs_target = json.loads(
            (directory / "prefs.json").read_text()
        )["type"]
        assert rule(prefs_target, "FILESIZE")["rawOperandsHex"] == "FFFFFFE8"
        assert "comparison" not in rule(prefs_target, "FILESIZE")
        assert [entry["action"] for entry in json.loads(
            (directory / "ascii.json").read_text()
        )["type"]["rules"]] == ["ISASCII", "MACROCLASS", "END"]
        postscript_target = json.loads(
            (directory / "postscript.json").read_text()
        )["type"]
        assert rule(postscript_target, "MATCH")["length"] == -4
        assert json.loads(
            (directory / "kickstart.json").read_text()
        )["type"]["rules"][-1]["action"] == "END"
        assert [entry["action"] for entry in json.loads(
            (directory / "sound.json").read_text()
        )["type"]["rules"]] == ["MACROCLASS", "END"]
        project_target = json.loads(
            (directory / "project.json").read_text()
        )["type"]
        assert project_target["parent"] is None
        assert [entry["action"] for entry in project_target["rules"]] == [
            "END"
        ]

        unknown_path = directory / "unknown.json"
        run(exporter, sample, unknown_path, "TYPE=not-a-type",
            expect_success=False)
        assert not unknown_path.exists()

        ambiguous = directory / "ambiguous.prefs"
        ambiguous_bytes = bytearray(sample.read_bytes())
        gif_offset = by_name["gif"]["binaryOffset"]
        assert bytes(ambiguous_bytes[gif_offset:gif_offset + 4]) == b"gif\0"
        ambiguous_bytes[gif_offset:gif_offset + 4] = b"MP3\0"
        ambiguous.write_bytes(ambiguous_bytes)
        ambiguous_path = directory / "ambiguous.json"
        run(exporter, ambiguous, ambiguous_path, "TYPE=mp3",
            expect_success=False)
        assert not ambiguous_path.exists()

        run(exporter, sample, directory / "invalid.json",
            "TYPE=mp3", "TYPE=gif", expect_success=False)
        run(exporter, sample, directory / "invalid-option.json",
            "UNKNOWN=value", expect_success=False)

        run(exporter, sample, first_path, expect_success=False)
        run(exporter, sample, first_path, "--overwrite")
        run(exporter, sample, sample, "--overwrite", expect_success=False)
        assert hashlib.sha256(sample.read_bytes()).hexdigest() == original_hash
        run(exporter, directory / "missing", directory / "missing.json",
            expect_success=False)
        malformed = directory / "malformed.bin"
        malformed.write_bytes(b"not a DefIcons database")
        malformed_output = directory / "malformed.json"
        run(exporter, malformed, malformed_output, expect_success=False)
        assert not malformed_output.exists()
        run(exporter, sample, directory / "missing-dir" / "out.json",
            expect_success=False)

    print("All JSON export integration tests passed")


if __name__ == "__main__":
    main()

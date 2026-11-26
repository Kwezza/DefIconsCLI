import copy
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile


FLAC_HEX = "666C61630001000004664C61430705233F2E666C61630000"


def run(*args, success=True):
    result = subprocess.run(args, capture_output=True, text=True)
    assert (result.returncode == 0) == success, (
        args, result.returncode, result.stdout, result.stderr
    )
    return result


def write_json(directory, name, value):
    path = directory / name
    if isinstance(value, bytes):
        path.write_bytes(value)
    else:
        path.write_text(json.dumps(value), encoding="utf-8")
    return path


def main():
    if len(sys.argv) != 4:
        raise SystemExit("Usage: test_json_import.py VALIDATOR EXPORTER SAMPLE")

    validator = str(Path(sys.argv[1]).resolve())
    exporter = str(Path(sys.argv[2]).resolve())
    sample = Path(sys.argv[3]).resolve()
    flac_path = Path("tests/fixtures/flac.json").resolve()
    assert hashlib.sha256(flac_path.read_bytes()).hexdigest() == (
        "a5063a9683ee486a647b3e63cca84ef5d0900cd8527bc889a11dab6c40168a59"
    ), "FLAC fixture checksum changed"

    with tempfile.TemporaryDirectory() as temporary_name:
        directory = Path(temporary_name)
        result = run(validator, "--show-hex", flac_path)
        assert result.stdout.splitlines() == [
            "DefIconsCLI 0.8.0 - Type Definition Validation",
            "Format: DefIconsType JSON v1",
            "Type definition: flac",
            "Parent: sound",
            "Recognition rules: 4",
            "Record bytes: 24",
            "Status: Validation passed",
            FLAC_HEX,
        ]

        full_path = directory / "full.json"
        run(exporter, sample, full_path)
        full = json.loads(full_path.read_text(encoding="ascii"))
        by_name = {item["name"]: item for item in full["types"]}
        assert len(by_name) == 124

        for item in full["types"]:
            portable = {
                "schemaVersion": 1,
                "format": "DefIconsType",
                "type": {
                    "name": item["name"],
                    "parent": item["parent"],
                    "rules": [
                        {key: value for key, value in rule.items()
                         if key != "binaryOffset"}
                        for rule in item["rules"]
                    ],
                },
            }
            path = write_json(directory, f"{item['name']}.json", portable)
            checked = run(validator, "--show-hex", path)
            assert checked.stdout.splitlines()[-1] == item["rawRecordHex"]

        flac = json.loads(flac_path.read_text(encoding="ascii"))

        reordered = {
            "type": {
                "rules": [
                    dict(reversed(list(rule.items())))
                    for rule in reversed(flac["type"]["rules"])
                ],
                "parent": flac["type"]["parent"],
                "name": flac["type"]["name"],
            },
            "format": flac["format"],
            "schemaVersion": flac["schemaVersion"],
        }
        reordered["type"]["rules"].reverse()
        run(validator, write_json(directory, "reordered.json", reordered))

        invalid_values = []

        def changed(label, mutation):
            value = copy.deepcopy(flac)
            mutation(value)
            invalid_values.append((label, value))

        changed("version", lambda value: value.__setitem__("schemaVersion", 2))
        changed("format", lambda value: value.__setitem__("format", "DefIcons"))
        changed("name", lambda value: value["type"].__setitem__("name", ""))
        changed("name-control", lambda value: value["type"].__setitem__(
            "name", "bad\nname"))
        changed("parent-array", lambda value: value["type"].__setitem__(
            "parent", []))
        changed("missing-type-field", lambda value: value["type"].pop("parent"))
        changed("unsupported-type-field", lambda value: value["type"].__setitem__(
            "extra", 1))
        changed("unsupported-top-field", lambda value: value.__setitem__(
            "extra", 1))
        changed("rules-type", lambda value: value["type"].__setitem__(
            "rules", {}))
        changed("empty-rules", lambda value: value["type"].__setitem__(
            "rules", []))
        changed("unknown-opcode", lambda value:
                value["type"]["rules"][0].__setitem__("opcode", 99))
        changed("action-name", lambda value:
                value["type"]["rules"][0].__setitem__("action", "SEARCH"))
        changed("missing-raw", lambda value:
                value["type"]["rules"][0].pop("rawOperandsHex"))
        changed("odd-hex", lambda value:
                value["type"]["rules"][0].__setitem__("rawOperandsHex", "0"))
        changed("bad-hex", lambda value:
                value["type"]["rules"][0].__setitem__("rawOperandsHex", "ZZ"))
        changed("match-offset", lambda value:
                value["type"]["rules"][0].__setitem__("offset", 1))
        changed("match-length", lambda value:
                value["type"]["rules"][0].__setitem__("length", 3))
        changed("match-bytes", lambda value:
                value["type"]["rules"][0].__setitem__("bytesHex", "664C6142"))
        changed("missing-pattern-terminator", lambda value:
                value["type"]["rules"][2].__setitem__(
                    "rawOperandsHex", "233F2E666C6163"))
        changed("embedded-nul", lambda value:
                value["type"]["rules"][2].__setitem__(
                    "rawOperandsHex", "233F00666C616300"))
        changed("pattern-mismatch", lambda value:
                value["type"]["rules"][2].__setitem__("pattern", "#?.FLAC"))
        changed("nonempty-no-operands", lambda value:
                value["type"]["rules"][1].__setitem__("rawOperandsHex", "00"))
        changed("missing-end", lambda value: value["type"]["rules"].pop())
        changed("multiple-end", lambda value: value["type"]["rules"].insert(
            1, {"opcode": 0, "action": "END", "rawOperandsHex": ""}))
        changed("leading-or", lambda value: value["type"]["rules"].insert(
            0, {"opcode": 7, "action": "OR", "rawOperandsHex": ""}))
        changed("consecutive-or", lambda value: value["type"]["rules"].insert(
            2, {"opcode": 7, "action": "OR", "rawOperandsHex": ""}))
        changed("trailing-or", lambda value:
                value["type"]["rules"].insert(-1, {
                    "opcode": 7, "action": "OR", "rawOperandsHex": ""
                }))
        changed("fractional-number", lambda value:
                value.__setitem__("schemaVersion", 1.0))
        changed("integer-overflow", lambda value:
                value["type"]["rules"][0].__setitem__(
                    "offset", 184467440737095516160))
        changed("offset-range", lambda value:
                value["type"]["rules"][0].__setitem__("offset", 65536))
        changed("unsupported-decoded-field", lambda value:
                value["type"]["rules"][1].__setitem__("offset", 0))
        changed("long-type-name", lambda value:
                value["type"].__setitem__("name", "a" * 256))

        too_many_actions = copy.deepcopy(flac)
        too_many_actions["type"]["rules"] = [
            {"opcode": 8, "action": "ISASCII", "rawOperandsHex": ""}
            for ignored in range(256)
        ] + [{"opcode": 0, "action": "END", "rawOperandsHex": ""}]
        invalid_values.append(("too-many-actions", too_many_actions))

        oversized_operands = copy.deepcopy(flac)
        oversized_operands["type"]["rules"] = [{
            "opcode": 5,
            "action": "NAMEPATTERN",
            "rawOperandsHex": "41" * 4096 + "00",
            "pattern": "A" * 4096,
        }, {"opcode": 0, "action": "END", "rawOperandsHex": ""}]
        invalid_values.append(("oversized-operands", oversized_operands))

        for label, value in invalid_values:
            path = write_json(directory, f"{label}.json", value)
            failure = run(validator, path, success=False)
            assert failure.stdout == ""
            assert failure.stderr.startswith(
                "DefIconsCLI: Error: Validation failed:")

        raw_invalid = [
            ("empty", b""),
            ("syntax", b"{"),
            ("truncated", flac_path.read_bytes()[:-3]),
            ("trailing", flac_path.read_bytes() + b"x"),
            ("invalid-utf8", flac_path.read_bytes().replace(b"flac",
                                                              b"f\xffac")),
            ("invalid-escape", flac_path.read_bytes().replace(
                b"flac", b"f\\\\xac")),
            ("leading-zero", flac_path.read_bytes().replace(
                b'"schemaVersion": 1', b'"schemaVersion": 01', 1)),
            ("duplicate-root", flac_path.read_bytes().replace(
                b'"schemaVersion": 1,', b'"schemaVersion": 1,'
                b'"schemaVersion": 1,', 1)),
            ("duplicate-action", flac_path.read_bytes().replace(
                b'"opcode": 1,', b'"opcode": 1, "opcode": 1,', 1)),
            ("negative-zero", flac_path.read_bytes().replace(
                b'"offset": 0', b'"offset": -0', 1)),
            ("oversized", b" " * 65537),
            ("deep", b'{"schemaVersion":1,"format":"DefIconsType",'
                    b'"type":{"name":"x","parent":null,"rules":'
                    b'[[[[[[[[[]]]]]]]]]}}'),
        ]
        for label, data in raw_invalid:
            failure = run(validator, write_json(
                directory, f"raw-{label}.json", data), success=False)
            assert failure.stdout == ""
            assert failure.stderr

        opcode_names = {
            entry["opcode"] for item in full["types"]
            for entry in item["rules"]
        }
        assert opcode_names == {0, 1, 2, 3, 4, 5, 6, 7, 8, 20}

        for name in ("prefs", "script"):
            target = by_name[name]
            document = {
                "schemaVersion": 1,
                "format": "DefIconsType",
                "type": {
                    "name": target["name"],
                    "parent": target["parent"],
                    "rules": [
                        {key: value for key, value in rule.items()
                         if key != "binaryOffset"}
                        for rule in target["rules"]
                    ],
                },
            }
            if name == "prefs":
                bad = copy.deepcopy(document)
                next(rule for rule in bad["type"]["rules"]
                     if rule["action"] == "FILESIZE")["value"] += 1
            else:
                bad = copy.deepcopy(document)
                next(rule for rule in bad["type"]["rules"]
                     if rule["action"] == "PROTECTION")["mask"] += 1
            run(validator, write_json(
                directory, f"bad-{name}.json", bad), success=False)

        for ignored in range(10):
            run(validator, flac_path, success=True)

    print("All JSON import integration tests passed")


if __name__ == "__main__":
    main()

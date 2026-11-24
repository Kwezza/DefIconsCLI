#!/usr/bin/env python3
import argparse
import hashlib
import json
import re
from pathlib import Path


EXPECTED_DATABASE_HASHES = {
    "026-imported.prefs": "18c37e02d0a0523259c5bed2edb8a329fe02e687843f6ea3bb2b9ca1a94b3359",
    "028-replaced.prefs": "6563255fb822ef51ab62b8d4bca437d5750e2c015a4abb138f2a5577a99001f6",
    "030-deleted.prefs": "3ce79c999844ec6de265c97e050399753a82a2deb70d142e1c12b07e7d8fddba",
}

EXPECTED_INI_HASHES = {
    "015-output.ini": "079c40bf1f04094a6ccb004c6c95a4e3347300d455cd6af3b673ca7fd2421b08",
    "016-output.ini": "a1b4cc6b1201a864a7f10922545cc8ed73691769846daa99608196b5dda8269d",
    "017-output.ini": "dd72589666a112e8214e1e7f83cc5695b5e42ae41f769a506052ace60358f218",
}

SAFE_TESTS = list(range(1, 11)) + list(range(15, 26)) + list(range(33, 42))


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()


def expected_tests(progress: str) -> list[int]:
    mode_match = re.search(r"MODE=(SAFE|EXTENDED|SINGLE)", progress)
    mode = mode_match.group(1) if mode_match else "EXTENDED"
    if mode == "SAFE":
        return SAFE_TESTS
    if mode == "SINGLE":
        selected = re.search(r"MODE=SINGLE\s+ID=|MODE=SINGLE TEST=(\d+)", progress)
        if selected and selected.group(1):
            return [int(selected.group(1))]
        selected = re.search(r"RUN ID=.* MODE=SINGLE TEST=(\d+)", progress)
        return [int(selected.group(1))] if selected else []
    return list(range(1, 45))


def parse_progress(progress: str) -> dict[int, dict[str, str]]:
    tests: dict[int, dict[str, str]] = {}
    start_pattern = re.compile(
        r"^STARTED TEST=(\d+) DESC=(.*?) COMMAND=(.*)$", re.MULTILINE
    )
    result_pattern = re.compile(r"^RESULT TEST=(\d+) (.+)$", re.MULTILINE)
    return_pattern = re.compile(
        r"^RETURN TEST=(\d+) (.+)$", re.MULTILINE
    )
    completed_pattern = re.compile(r"^COMPLETED TEST=(\d+)$", re.MULTILINE)

    for match in start_pattern.finditer(progress):
        test_id = int(match.group(1))
        tests[test_id] = {
            "description": match.group(2),
            "command": match.group(3),
        }
    for match in return_pattern.finditer(progress):
        tests.setdefault(int(match.group(1)), {})["return"] = match.group(2)
    for match in result_pattern.finditer(progress):
        tests.setdefault(int(match.group(1)), {})["result"] = match.group(2)
    for match in completed_pattern.finditer(progress):
        tests.setdefault(int(match.group(1)), {})["completed"] = "yes"
    return tests


def validate_outputs(run_directory: Path) -> list[dict[str, str]]:
    checks: list[dict[str, str]] = []
    for filename, expected_hash in EXPECTED_DATABASE_HASHES.items():
        path = run_directory / filename
        if not path.exists():
            checks.append(
                {"name": filename, "status": "BLOCKED", "detail": "missing"}
            )
            continue
        actual_hash = sha256(path)
        checks.append(
            {
                "name": filename,
                "status": "PASS" if actual_hash == expected_hash else "FAIL",
                "detail": actual_hash,
                "expected": expected_hash,
            }
        )

    ini_patterns = [
        "015-output.ini",
        "016-output.ini",
        "017-output.ini",
        "041-output-1.ini",
        "041-output-2.ini",
        "041-output-3.ini",
    ]
    for filename in ini_patterns:
        path = run_directory / filename
        try:
            text = path.read_text(encoding="ascii")
            valid = (
                text.startswith("[DefIcons]\nVersion=1\nScope=")
                and "\n[Type]\n" in text
                and "\n[Rules]\n" in text
                and "\nRule" in text
            )
            status = "PASS" if valid else "FAIL"
            detail = "valid INI envelope" if valid else "invalid INI envelope"
            expected_hash = EXPECTED_INI_HASHES.get(filename)
            if valid and expected_hash is not None:
                actual_hash = sha256(path)
                if actual_hash != expected_hash:
                    status = "FAIL"
                    detail = (
                        f"hash {actual_hash}; expected {expected_hash}"
                    )
        except FileNotFoundError:
            status, detail = "BLOCKED", "missing"
        except UnicodeDecodeError as error:
            status, detail = "FAIL", str(error)
        checks.append({"name": filename, "status": status, "detail": detail})

    flat_paths = sorted(run_directory.glob("040-output-*.txt"))
    if len(flat_paths) != 5:
        checks.append(
            {
                "name": "040 repeated LIST FLAT",
                "status": "BLOCKED",
                "detail": f"{len(flat_paths)}/5 files",
            }
        )
    else:
        contents = [path.read_bytes() for path in flat_paths]
        identical = all(content == contents[0] for content in contents[1:])
        line_count = len(contents[0].splitlines())
        checks.append(
            {
                "name": "040 repeated LIST FLAT",
                "status": (
                    "PASS" if identical and line_count == 124 else "FAIL"
                ),
                "detail": (
                    f"identical={identical} lines={line_count}"
                ),
            }
        )

    repeated_ini = sorted(run_directory.glob("041-output-*.ini"))
    if len(repeated_ini) != 3:
        checks.append(
            {
                "name": "041 repeated INI export",
                "status": "BLOCKED",
                "detail": f"{len(repeated_ini)}/3 files",
            }
        )
    else:
        contents = [path.read_bytes() for path in repeated_ini]
        checks.append(
            {
                "name": "041 repeated INI export",
                "status": (
                    "PASS"
                    if all(content == contents[0] for content in contents[1:])
                    else "FAIL"
                ),
                "detail": f"sha256={sha256(repeated_ini[0])}",
            }
        )
    return checks


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("run_directory", type=Path)
    parser.add_argument("--binary", type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()

    run_directory = args.run_directory.resolve()
    progress_path = run_directory / "progress.log"
    progress = progress_path.read_text(encoding="utf-8", errors="replace")
    parsed_tests = parse_progress(progress)
    expected = expected_tests(progress)
    results = []
    for test_id in expected:
        item = parsed_tests.get(test_id, {})
        outcome = item.get("result")
        if "completed" not in item:
            status = "BLOCKED"
        elif outcome in {"MATCH", "MATCH_WARNING"}:
            status = "PASS"
        elif outcome == "UNVERIFIED_ENVIRONMENT":
            status = "SKIPPED"
        else:
            status = "FAIL"
        results.append(
            {
                "test": f"{test_id:03d}",
                "status": status,
                "description": item.get("description", ""),
                "command": item.get("command", ""),
                "return": item.get("return", ""),
                "result": outcome or "",
            }
        )

    output_checks = validate_outputs(run_directory)
    test_counts = {
        status: sum(result["status"] == status for result in results)
        for status in ("PASS", "FAIL", "SKIPPED", "BLOCKED")
    }
    check_counts = {
        status: sum(check["status"] == status for check in output_checks)
        for status in ("PASS", "FAIL", "SKIPPED", "BLOCKED")
    }
    finished = "RUN FINISHED" in progress
    assessment = (
        "BASELINE FAILED"
        if test_counts["FAIL"] or check_counts["FAIL"]
        else (
            "BASELINE VERIFIED"
            if finished
            and test_counts["BLOCKED"] == 0
            and check_counts["BLOCKED"] == 0
            else "BASELINE INCOMPLETE"
        )
    )
    report = {
        "run_directory": str(run_directory),
        "assessment": assessment,
        "finished": finished,
        "expected_tests": len(expected),
        "tests": results,
        "test_counts": test_counts,
        "output_checks": output_checks,
        "output_check_counts": check_counts,
        "production_sha256": sha256(args.binary) if args.binary else None,
    }
    rendered = json.dumps(report, indent=2) + "\n"
    if args.report:
        args.report.write_text(rendered, encoding="utf-8")
    else:
        print(rendered, end="")
    print(
        f"{assessment}: {test_counts['PASS']} PASS, "
        f"{test_counts['FAIL']} FAIL, {test_counts['SKIPPED']} SKIPPED, "
        f"{test_counts['BLOCKED']} BLOCKED",
    )
    return 1 if assessment != "BASELINE VERIFIED" else 0


if __name__ == "__main__":
    raise SystemExit(main())

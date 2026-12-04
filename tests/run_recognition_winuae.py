#!/usr/bin/env python3
"""Collect and compare read-only DefIconsCLI diagnostics on local WinUAE."""

import argparse
import csv
import hashlib
import json
import os
import re
import uuid
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent / "fixtures"
SCOPES = {"active": "ENV:DefIcons.prefs", "persistent": "ENVARC:DefIcons.prefs"}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def fields(block):
    return dict(re.findall(r"^ *([^:\n]+): *([^\n]*)$", block, re.MULTILINE))


def icon_result(block):
    values = fields(block)
    entries = re.findall(r"^    \[\d+\] (.*)$", block, re.MULTILINE)
    if values.get("Available") == "Yes" and int(values["ToolTypes"]) != len(entries):
        raise ValueError("native ToolTypes count does not match the listing")
    keys = []
    for entry in entries:
        key = entry.strip("()").split("=", 1)[0].lower()
        if re.fullmatch(r"[a-z0-9_-]+", key) and not re.fullmatch(r"im[1-8]", key):
            keys.append(key)
    return {
        "available": values.get("Available") == "Yes",
        "kind": values.get("Kind"),
        "workbench": values.get("Workbench"),
        "default_tool": values.get("Default Tool"),
        "dimensions": values.get("Dimensions"),
        "tooltypes": entries,
        "duplicate_application_keys": sorted(key for key, n in Counter(keys).items() if n > 1),
    }


def parse_test(output):
    head, icons = output.split("FILE-ASSOCIATED ICON\n", 1)
    associated, icons = icons.split("NATIVE DEFAULT TEMPLATE\n", 1)
    template, candidates = icons.split("INFERRED TEMPLATE CANDIDATES\n", 1)
    values = fields(head)
    paths = {}
    for label in ("Active (ENV:Sys)", "Persistent (ENVARC:Sys)"):
        line = next(line for line in candidates.splitlines() if line.startswith(f"  {label}: "))
        status, *details = line.split(": ", 1)[1].split("; ")
        paths[label] = {"status": status, **dict(value.split("=", 1) for value in details)}
    return {
        "type": values["Identified type"],
        "real_info": values["Real .info file"],
        "associated": icon_result(associated),
        "template": icon_result(template),
        "active_candidate": paths["Active (ENV:Sys)"],
        "persistent_candidate": paths["Persistent (ENVARC:Sys)"],
    }


def run(args):
    # Resolve the saved target before any connection and pin it for this process.
    os.environ["AMIGENT_HOST"] = "WinUAE"
    from amigent import machines
    from amigent import server

    if machines.address("WinUAE") != "127.0.0.1":
        raise ValueError("the saved WinUAE profile does not resolve to loopback")
    args.evidence.mkdir(parents=True, exist_ok=False)

    def save(label, value):
        (args.evidence / label).write_text(value + "\n", encoding="utf-8")

    def execute(label, command, accepted=(0,)):
        result = server.amiga_exec(command, timeout=12)
        save(label + ".txt", result)
        rc = int(result.splitlines()[0].removeprefix("rc="))
        print(f"{label} RC={rc}", flush=True)
        if rc not in accepted:
            raise ValueError(f"{label} returned unexpected RC {rc}")
        return rc, result.replace("\r\n", "\n")

    identity = server.amiga_status()
    save("identity.json", identity)
    status = json.loads(identity)
    if (status["amiga"], status["address"], status["system"]["os"]) != (
        "WinUAE", "127.0.0.1", "AmigaOS 3.2"
    ):
        raise ValueError("WinUAE identity or OS did not match")
    execute("icon-library", "Version icon.library")
    ports = server.amiga_rexx_ports()
    save("rexx-ports.txt", ports)
    if "DEFICONS" not in ports.splitlines():
        raise ValueError("DefIcons ARexx port was absent")

    def databases(phase):
        results = {}
        for scope, source in SCOPES.items():
            target = args.evidence / f"{phase}-{scope}.prefs"
            server.amiga_get(source, str(target.resolve()))
            results[scope] = digest(target.read_bytes())
        return results

    before = databases("before")
    with (ROOT / "manifest.csv").open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    if {row["DatabaseSHA256"] for row in rows} != {before["active"]}:
        raise ValueError(f"manifest is for a different active database; got {before['active']}")

    drawer = "RAM:DefIconsFixtures-" + uuid.uuid4().hex[:8]
    save("drawer.txt", drawer)
    server.amiga_mkdir(drawer)
    server.amiga_put(str(args.executable.resolve()), drawer + "/DefIconsCLI")
    readback = args.evidence / "DefIconsCLI"
    server.amiga_get(drawer + "/DefIconsCLI", str(readback.resolve()))
    if readback.read_bytes() != args.executable.read_bytes():
        raise ValueError("uploaded CLI differs from the supplied executable")

    files, icons = drawer + "/files", drawer + "/icons"
    server.amiga_mkdir(files)
    server.amiga_mkdir(icons)

    def transfer_and_verify(source, remote):
        server.amiga_put(str(source.resolve()), remote)
        target = args.evidence / "readback" / source.name
        target.parent.mkdir(exist_ok=True)
        server.amiga_get(remote, str(target.resolve()))
        if target.read_bytes() != source.read_bytes():
            raise ValueError(f"{source.name}: guest readback differs")

    for row in rows:
        transfer_and_verify(ROOT / "files" / row["Filename"], files + "/" + row["Filename"])
    for icon in sorted((ROOT / "icons").glob("*.info")):
        transfer_and_verify(icon, icons + "/" + icon.name)
        # An ASCII sidecar target makes TEST load the standalone fixture as a
        # real DiskObject. Recognition fixtures are kept in the other drawer.
        server.amiga_write_text(icons + "/" + icon.stem, "Fixture icon probe\n")

    execute("protect-script", f"Protect {files}/hello.script +s")
    execute("execute-script", f"Execute {files}/hello.script")
    execute("execute-hunk", files + "/return-zero")
    listing = server.amiga_list(files, protection=True)
    save("files.txt", listing)
    filenames = {line.split()[-1] for line in listing.splitlines()}
    if filenames != {row["Filename"] for row in rows}:
        raise ValueError("unexpected native file inventory or a .info override")

    cli = drawer + "/DefIconsCLI"
    results = {}
    for row in rows:
        name, expected = row["Filename"], row["ExpectedType"]
        suffix = f" EXPECT {expected}" if expected != "UNVERIFIED" else ""
        rc, output = execute(f"test-{name}", f"{cli} TEST {files}/{name}{suffix}", (0, 5))
        result = parse_test(output)
        results[name] = result
        if (rc != 0 or result["real_info"] != "No" or not result["associated"]["available"]
                or not result["template"]["available"]
                or (expected != "UNVERIFIED" and result["type"] != expected)):
            raise ValueError(f"{name}: recognition or icon diagnostic did not match")
    source_results = {}
    for name in ("classic", "newicons", "colour"):
        _, output = execute(f"icon-{name}", f"{cli} TEST {icons}/{name}")
        result = parse_test(output)
        if result["real_info"] != "Yes" or not result["associated"]["available"]:
            raise ValueError(f"{name}: native icon fixture did not load")
        source_results[name] = result["associated"]

    checks, info, fingerprints = {}, {}, {}

    def check_summary(rc, output, allow_errors=False):
        summary = fields(output.split("\nRESULT\n", 1)[1])
        for label in ("Errors", "Warnings", "Unverified"):
            summary[label] = int(summary[label])
        if summary["Errors"] != 0 and not allow_errors:
            raise ValueError("CHECK reported configuration errors")
        return {
            "rc": rc,
            "errors": summary["Errors"],
            "warnings": summary["Warnings"],
            "unverified": summary["Unverified"],
        }

    for name in sorted({result["type"] for result in results.values()}):
        _, output = execute(f"info-{name}", f"{cli} INFO TYPE={name}")
        head, active = output.split("\nACTIVE (ENV:Sys) - ", 1)
        active, persistent = active.split("\nPERSISTENT (ENVARC:Sys) - ", 1)
        persistent = persistent.split("\nActive/persistent association:", 1)[0]
        info[name] = {"parent": fields(head)["Parent"]}
        for scope, block in (("active", active), ("persistent", persistent)):
            status, body = block.split("\n", 1)
            metadata = fields(body)
            location = {
                "status": status,
                "source": metadata["Source type"],
                "logical": metadata["Logical path"],
                "candidate": metadata["Physical path"],
            }
            candidate_key = scope + "_candidate"
            if any(item[candidate_key] != location for item in results.values() if item["type"] == name):
                raise ValueError(f"{name}: TEST and INFO differ in {scope}")
            logical = location["logical"]
            if logical not in fingerprints:
                target = args.evidence / f"{scope}-{Path(logical).name}"
                server.amiga_get(logical, str(target.resolve()))
                fingerprints[logical] = digest(target.read_bytes())
            info[name][scope] = {
                **location,
                "default_tool": metadata["Default Tool"],
                "tooltypes": metadata["ToolTypes"],
            }
        rc, output = execute(f"check-{name}", f"{cli} CHECK TYPE={name} VERBOSE", (0, 5))
        if "Configuration Check" not in output or "\nRESULT\n" not in output:
            raise ValueError(f"{name}: CHECK VERBOSE did not produce a diagnostic report")
        checks[name] = check_summary(rc, output)
    rc, output = execute("check-all", f"{cli} CHECK ALL VERBOSE", (0, 5, 10))
    if "Comprehensive DefIcons Health Check" not in output or "Health check complete" not in output:
        raise ValueError("CHECK ALL VERBOSE did not produce a completed report")
    checks["all"] = check_summary(rc, output, allow_errors=True)

    after = databases("after")
    if before != after:
        raise ValueError("native database bytes changed during the run")
    snapshot = {"database_sha256": before["active"], "files": results,
                "standalone_icons": source_results, "info": info,
                "candidate_icon_sha256": fingerprints, "check": checks}
    save("results.json", json.dumps(snapshot, indent=2, ensure_ascii=True))
    if not args.observe:
        expected = json.loads((ROOT / "winuae-baseline.json").read_text(encoding="utf-8"))
        for section, value in snapshot.items():
            if expected.get(section) != value:
                raise ValueError(f"WinUAE baseline mismatch in {section}; see results.json")
    print(f"PASS: native diagnostics in {drawer}", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("evidence", type=Path, help="new directory for command logs and readbacks")
    parser.add_argument("--observe", action="store_true", help="record a candidate baseline")
    run(parser.parse_args())


if __name__ == "__main__":
    main()

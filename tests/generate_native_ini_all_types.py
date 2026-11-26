#!/usr/bin/env python3
import argparse
import re
from pathlib import Path


SAFE_TYPE = re.compile(r"^[A-Za-z0-9_.+-]+$")


def read_types(path: Path) -> list[str]:
    types = []
    for line in path.read_text(encoding="ascii").splitlines():
        if not line.startswith("Name="):
            continue
        type_name = line[5:]
        if not SAFE_TYPE.fullmatch(type_name):
            raise ValueError(
                f"Type {type_name!r} cannot be represented safely in the "
                "AmigaDOS regression script"
            )
        if type_name in types:
            raise ValueError(f"Duplicate type in export: {type_name}")
        types.append(type_name)
    if not types:
        raise ValueError("Full-database INI contains no type names")
    return types


def render_script(database: str, output_directory: str, types: list[str]) -> str:
    lines = [
        "; Native single-definition INI export for every database type.",
        "; Run from the disposable project root on the Amiga.",
        "FAILAT 21",
        "",
    ]
    for index, type_name in enumerate(types, 1):
        output = f"{output_directory}/{index:03d}-{type_name}.ini"
        lines.extend(
            [
                f"build/DefIconsCLI EXPORT INI TYPE={type_name} "
                f"DATABASE={database} >{output} *><",
                "IF $RC NOT EQ 0",
                f'    ECHO "FAIL TYPE={type_name} RC=$RC"',
                "    QUIT 10",
                "ENDIF",
                f'ECHO "PASS TYPE={type_name}"',
                "",
            ]
        )
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "full_ini", type=Path, help="Host-generated Scope=Database INI export"
    )
    parser.add_argument("script", type=Path, help="AmigaDOS script to create")
    parser.add_argument(
        "--database",
        default="tests/fixtures/68000/deficons-124.prefs",
        help="Amiga path used by generated commands",
    )
    parser.add_argument(
        "--output-directory",
        default="single-types",
        help="Amiga directory receiving individual INI exports",
    )
    args = parser.parse_args()

    types = read_types(args.full_ini)
    args.script.parent.mkdir(parents=True, exist_ok=True)
    args.script.write_bytes(
        render_script(args.database, args.output_directory, types).encode(
            "ascii"
        )
    )
    print(f"Wrote {len(types)} native export commands to {args.script}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Generate the constexpr alias table used by <text_encoding>.

The enum values are taken from text_encoding.h, so a registry entry that the
selected C++ working draft does not name is rejected instead of silently
being assigned a private MIB value.
"""

from __future__ import annotations

import argparse
import csv
import io
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path


REGISTRY_URL = (
    "https://www.iana.org/assignments/character-sets/character-sets-1.csv"
)
REGISTRY_SNAPSHOT = "2026-10-02"


def normalized_name(value: str) -> str:
    result: list[str] = []
    numeric_prefix = False
    index = 0
    while index < len(value):
        character = value[index]
        index += 1
        if not character.isascii() or not character.isalnum():
            continue
        character = character.lower()
        if character == "0":
            run_length = 1
            while index < len(value):
                following = value[index]
                if not following.isascii() or not following.isalnum():
                    index += 1
                    continue
                if following != "0":
                    break
                run_length += 1
                index += 1
            if not numeric_prefix:
                continue
            result.extend("0" for _ in range(run_length))
            numeric_prefix = False
            continue
        result.append(character)
        numeric_prefix = "1" <= character <= "9"
    return "".join(result)


def enum_by_mib(header: str) -> dict[int, str]:
    match = re.search(
        r"enum class id\s*:\s*int_least32_t\s*\{(.*?)\};", header, re.S
    )
    if match is None:
        raise ValueError("could not find text_encoding::id in text_encoding.h")
    return {
        int(mib): name
        for name, mib in re.findall(
            r"\b([A-Za-z][A-Za-z0-9]*)\s*=\s*(\d+)", match.group(1)
        )
    }


def load_rows(csv_text: str, enums: dict[int, str]):
    rows: list[tuple[int, str, list[str]]] = []
    normalized_names: dict[str, int] = {}
    reader = csv.DictReader(io.StringIO(csv_text, newline=""))
    for source in reader:
        try:
            mib = int(source["MIBenum"])
        except (KeyError, TypeError, ValueError):
            continue
        if mib in (33, 34):
            continue
        if mib not in enums:
            raise ValueError(f"IANA MIB {mib} is absent from text_encoding::id")

        primary = (source.get("Preferred MIME Name") or source.get("Name") or "").strip()
        if not primary:
            raise ValueError(f"IANA MIB {mib} does not have a primary name")
        names = [primary]
        if mib == 3:
            # [text.encoding.general] requires this alias for US-ASCII.
            names.append("ASCII")
        for alias in (source.get("Aliases") or "").splitlines():
            alias = alias.strip()
            # IANA's Amiga-1251 row appends an editorial note to its alias
            # field. It is not a charset alias and is not a valid name token.
            if not alias or any(character.isspace() for character in alias):
                continue
            if alias not in names:
                names.append(alias)

        for name in names:
            if any(ord(character) < 0x20 or ord(character) > 0x7E for character in name):
                raise ValueError(f"non-basic IANA alias for MIB {mib}: {name!r}")
            key = normalized_name(name)
            previous = normalized_names.get(key)
            if previous is not None and previous != mib:
                raise ValueError(
                    f"IANA names collide under comp-name: {name!r} "
                    f"(MIB {previous} and MIB {mib})"
                )
            normalized_names[key] = mib
        rows.append((mib, enums[mib], names))

    return sorted(rows)


def cpp_string(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def render(rows: list[tuple[int, str, list[str]]]) -> str:
    aliases: list[str] = []
    records: list[str] = []
    for _, enumerator, names in rows:
        first_alias = len(aliases)
        aliases.extend(names)
        records.append(
            f"    {{ text_encoding::id::{enumerator}, "
            f"{first_alias}u, {len(names)}u }}"
        )

    alias_lines = ",\n".join(f"    {cpp_string(name)}" for name in aliases)
    record_lines = ",\n".join(records)
    return (
        f"/* Generated from the IANA Character Sets CSV; snapshot {REGISTRY_SNAPSHOT}. */\n"
        "#ifndef RINCXX_TEXT_ENCODING_DATA_H\n"
        "#define RINCXX_TEXT_ENCODING_DATA_H\n"
        "namespace std { namespace __text_encoding_detail {\n"
        "inline constexpr const char* aliases[] = {\n"
        f"{alias_lines}\n"
        "};\n"
        "inline constexpr text_encoding::record records[] = {\n"
        f"{record_lines}\n"
        "};\n"
        "}}\n"
        "#endif\n"
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--input", type=Path, help="use a previously downloaded IANA CSV"
    )
    parser.add_argument(
        "--output",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "__text_encoding_data.h",
    )
    args = parser.parse_args()

    try:
        if args.input is None:
            with urllib.request.urlopen(REGISTRY_URL, timeout=30) as response:
                csv_text = response.read().decode("utf-8")
        else:
            csv_text = args.input.read_text(encoding="utf-8")
        header_path = Path(__file__).resolve().parents[1] / "text_encoding.h"
        rows = load_rows(csv_text, enum_by_mib(header_path.read_text(encoding="utf-8")))
        args.output.write_text(render(rows), encoding="utf-8", newline="\n")
    except (OSError, UnicodeError, ValueError, urllib.error.URLError) as error:
        print(f"generate_text_encoding_data.py: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

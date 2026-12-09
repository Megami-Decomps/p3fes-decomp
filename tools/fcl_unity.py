#!/usr/bin/env python3
"""Compile the Fcl retail unit and attribute diagnostics without changing source.

Compile the checked-in fclFacility.c with the verifier's flags. On pre-unity
revisions, make a scratch driver from the nine marked parts and run protos.py
on copies. Keep the object and MWCC log under build/ for inspection.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from pathlib import Path
import re
import subprocess
import sys

import toolchain
import verify


SOURCE = verify.REPO / "src/Event/Fcl"
UNIT_NAME = "fclFacility.c"
PARTS = (
    "fclMisc.c",
    "fclBankManager.c",
    "fclCombine.c",
    "fclCombineMisc.c",
    "fclCombineList.c",
    "fclShop.c",
    "fclShopMisc.c",
    "fclDrawSprite.c",
    "fclShopBGManager.c",
)
# fclCombineEffect.c is not a part of the unity: it is its own unit (the fusion effect player cut out of y_misc.c, docs/notes/recovery-inventory-52.md).
HEADER = re.compile(r'^\s*#\s*include\s*["<][^">]+[">]\s*$')
SOURCE_LINE = re.compile(r"^#\s+\d+:\s*(.*)$")


def prepare(work: Path) -> tuple[Path, dict[str, set[str]]]:
    copies = work / "parts"
    copies.mkdir(parents=True, exist_ok=True)
    headers: dict[str, None] = {}
    by_line: dict[str, set[str]] = defaultdict(set)
    for name in PARTS:
        lines = (SOURCE / name).read_bytes().decode("latin-1").splitlines(keepends=True)
        body = []
        conditional_depth = 0
        for line in lines:
            text = line.strip()
            if text.startswith(("#if ", "#ifdef ", "#ifndef ")):
                conditional_depth += 1
            if text.startswith("#endif"):
                conditional_depth -= 1
            if conditional_depth == 0 and HEADER.fullmatch(text):
                headers.setdefault(text, None)
                body.append("\r\n" if line.endswith("\r\n") else "\n")
            else:
                body.append(line)
            if text:
                by_line[text].add(name)
        if conditional_depth:
            raise ValueError(f"unbalanced preprocessor conditions in {name}")
        (copies / name).write_bytes("".join(body).encode("latin-1"))
    driver = work / "fclUnity.c"
    includes = [f'#include "{name}"' for name in PARTS]
    driver.write_bytes("\n".join([*headers, "", *includes, ""]).encode("latin-1"))
    subprocess.run(
        [sys.executable, str(verify.REPO / "tools/protos.py"), str(driver),
         *(str(copies / name) for name in PARTS)],
        cwd=verify.REPO, check=True,
    )
    return driver, by_line


def attribute(log: str, by_line: dict[str, set[str]]) -> Counter[str]:
    """A diagnostic's TU line number is not necessarily a line in its named file."""
    counts: Counter[str] = Counter()
    text = ""
    for line in log.splitlines():
        source = SOURCE_LINE.fullmatch(line)
        if source:
            text = source[1].strip()
        elif line.startswith("### "):
            text = ""
        elif line.startswith("#   Error:"):
            matches = by_line.get(text, set())
            if len(matches) == 1:
                counts[next(iter(matches))] += 1
            else:
                counts["ambiguous" if matches else "unmapped"] += 1
    return counts


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--out", type=Path, default=Path("build/fcl-unity"),
                        help="scratch path under build/ (default: build/fcl-unity)")
    args = parser.parse_args()
    work = (verify.REPO / args.out).resolve()
    build = verify.REPO / "build"
    if not work.is_relative_to(build) or work == build:
        parser.error("--out must be a subdirectory of build/")
    driver = SOURCE / UNIT_NAME
    if driver.is_file():
        work.mkdir(parents=True, exist_ok=True)
        by_line: dict[str, set[str]] = defaultdict(set)
        for path in verify.SU.unit_files(driver):
            for line in path.read_bytes().decode("latin-1").splitlines():
                if line.strip():
                    by_line[line.strip()].add(path.name)
        ok, log = toolchain.compile_unit(driver, verify.load_config(), work / "fclUnity.o")
    else:
        driver, by_line = prepare(work)
        ok, log = toolchain.compile_unit(
            driver, verify.load_config(), work / "fclUnity.o", unit=SOURCE / PARTS[0],
            base=(*toolchain.DEFAULT_FLAGS, f"-I{work / 'parts'}"),
        )
    log_path = work / "mwcc.log"
    log_path.write_text(log, encoding="utf-8")
    counts = attribute(log, by_line)
    print(f"unity: {sum(counts.values())} errors; {'compiled' if ok else 'not compiled'}")
    for name, count in counts.most_common():
        print(f"  {name}: {count}")
    print(f"compiler log: {log_path.relative_to(verify.REPO)}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

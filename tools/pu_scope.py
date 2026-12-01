"""Scope half of proto_unify: the prototype conflicts of tools/proto_conflicts.py, who owns each, every spelling of a function, and the
source files of a translation unit (a unit and its `#include "x.c"` parts).

The conflicts come from the same analysis as `ninja protos`. A function is *owned* by the share holding its definition (or, with no
definition, most of its disagreeing sites); a share is a list of path prefixes (`--owner src/Battle,src/Event`).
"""
from __future__ import annotations

import re
from pathlib import Path

import proto_conflicts as PC
import srcunits as SU

REPO = PC.REPO
OWNER: tuple[str, ...] = ()


def set_owner(prefixes):
    global OWNER
    OWNER = tuple(p.strip().rstrip("/") for p in prefixes if p.strip())


def mine(path: str) -> bool:
    return any(path == p or path.startswith(p + "/") for p in OWNER)


def conflicts():
    """{function: {ref, rows, bad, has_def}} of the current tree."""
    return PC.run(False, False, 2)[0]


def owner_is_me(c) -> bool:
    defs = [r for r in c["rows"] if r["kind"] == "def"]
    if defs:
        return any(mine(r["file"]) for r in defs)
    bad_mine = sum(1 for r in c["bad"] if mine(r["file"]))
    return bad_mine * 2 >= len(c["bad"])


def aliases(n, c):
    """every spelling of the function: its row names, the registry names at its address and the func_/FUN_/LAB_ spellings"""
    names = {r["name"] for r in c["rows"]} | {n}
    key = PC.function_key(next(iter(names)))
    for x in list(names):
        k = PC.function_key(x)
        if isinstance(k, int):
            key = k
    if isinstance(key, int):
        for name, addr in PC.registry_addresses().items():
            if addr == key:
                names.add(name)
        for fmt in ("func_%08x", "FUN_%08x", "FUN_%08X", "func_%08X", "LAB_%08x", "LAB_%08X"):
            names.add(fmt % key)
    return names


def unit_files(rel: str) -> list[str]:
    """repo-relative files of the translation unit that holds `rel` (a .c file); a header or a vendor file stands alone."""
    if rel.startswith("src/") and rel.endswith(".c"):
        return [Path(f).resolve().relative_to(REPO).as_posix() for f in SU.unit_files(SU.unit_of(REPO / rel))]
    return [rel]

#!/usr/bin/env python3
"""Search scoped `#pragma` combinations for a NONMATCHING function body.

`tools/probe_subs.py FILE FUNC --pragmas` toggles one optimizer pragma at a time. Several recoveries only close with a
*pair or triple* (`opt_propagation off` + `opt_pulloutconstants off` for func_0021e170, `opt_loop_invariants on` +
`opt_pulloutconstants off` for effAfterRunCommands, `opt_propagation off` + `opt_common_subs off` for K_FldEvent_FindNearestPcInFov).
This tool wraps the function in `#pragma push` / `#pragma pop` with every combination of up to N pragmas, runs
`tools/fnalign.py` on each and prints the best edit counts. The source file is restored byte for byte afterwards
(CRLF, LF and mixed line endings are all preserved).

Usage:
  python tools/pragma_search.py FILE FUNC [FUNC ...] [--max-combo 3] [--top 6] [--opts "opt_a off,opt_b on,..."]

  FILE   source file, relative to the repository root (for example src/Kosaka/k_vpad.c)
  FUNC   C name of a function with a body in FILE (the `// FUN_xxxxxxxx` marker must sit directly above it); the
         body must not be inside `#ifdef NON_MATCHING` (unguard it first: the bodies of NONMATCHING functions link
         from retail's bytes either way)

The baseline is the function as it stands (including any pragma already in force around it). A winner with
`best 0` is a candidate for MATCH: apply it with a `/* measured: FUNC nd N -> 0 ... */` note on the pragma line and run
`python tools/verify.py FILE`. Pragmas that are already set above the function are not removed; if the best result
needs one of them *off*, remove it from the file first and search again.
"""
from __future__ import annotations

import argparse
import itertools
import re
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
DEFAULT_OPTS = [
    "opt_common_subs off",
    "opt_lifetimes on",
    "opt_propagation off",
    "opt_loop_invariants on",
    "opt_dead_assignments off",
    "opt_strength_reduction off",
    "opt_pulloutconstants off",
]


def edit_count(file: str, func: str) -> int | None:
    out = subprocess.run([sys.executable, "tools/fnalign.py", file, func], capture_output=True, text=True, cwd=REPO).stdout
    match = re.search(r"edit instructions: (\d+)", out)
    return int(match.group(1)) if match else None


def locate(text: str, func: str) -> tuple[int, int]:
    """Return (start of the `// FUN_` marker line, end of the function's closing brace line)."""
    definition = re.search(r"(?m)^[A-Za-z_][^\n;{}]*\b" + re.escape(func) + r"\s*\([^;{}]*\)\s*\{", text)
    if definition is None:
        raise SystemExit(f"{func}: no definition with a body found")
    marker = text.rfind("// FUN_", 0, definition.start())
    if marker < 0 or definition.start() - marker > 400:
        # lower-case marker spelling (`// func_`) is not used for definitions; fall back to the definition itself
        marker = text.rfind("\n", 0, definition.start()) + 1
    else:
        marker = text.rfind("\n", 0, marker) + 1
    depth = 0
    pos = definition.end() - 1
    while pos < len(text):
        char = text[pos]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                break
        pos += 1
    end = text.find("\n", pos)
    end = len(text) if end < 0 else end + 1
    return marker, end


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("file")
    parser.add_argument("funcs", nargs="+")
    parser.add_argument("--max-combo", type=int, default=3)
    parser.add_argument("--top", type=int, default=6)
    parser.add_argument("--opts", default=None, help="comma-separated pragma list to combine")
    args = parser.parse_args()
    opts = [o.strip() for o in args.opts.split(",")] if args.opts else DEFAULT_OPTS
    path = REPO / args.file
    original = path.read_bytes()
    text = original.decode("latin-1")
    try:
        for func in args.funcs:
            start, end = locate(text, func)
            eol = "\r\n" if text[start : start + 400].split("\n")[0].endswith("\r") else "\n"
            base = edit_count(args.file, func)
            results = [(base if base is not None else 10**6, ())]
            for size in range(1, args.max_combo + 1):
                for combo in itertools.combinations(opts, size):
                    pre = "#pragma push" + eol + "".join("#pragma " + c + eol for c in combo)
                    patched = text[:start] + pre + text[start:end] + "#pragma pop" + eol + text[end:]
                    path.write_bytes(patched.encode("latin-1"))
                    count = edit_count(args.file, func)
                    results.append((count if count is not None else 10**6, combo))
            path.write_bytes(original)
            results.sort(key=lambda row: (row[0], len(row[1])))
            print(f"{func}: baseline {base}")
            for count, combo in results[: args.top]:
                label = ", ".join(combo) if combo else "(no extra pragma)"
                print(f"  {count if count < 10**6 else 'error':>6}  {label}")
    finally:
        path.write_bytes(original)
    return 0


if __name__ == "__main__":
    sys.exit(main())

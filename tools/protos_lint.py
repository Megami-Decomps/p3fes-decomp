#!/usr/bin/env python3
"""Calls to functions with no prototype in scope.

mwcc accepts a call to an undeclared function silently (an implicit `int f()` declaration, no
warning), so a deleted local `extern` or a rename can leave a call with no prototype at all and
every checker stays green. `-requireprotos` makes the compiler say so: an undeclared call is
`Error: function has no prototype`, a call through a K&R `int f();` declaration is only a warning.

This tool compiles every first-party unit with that flag in a throw-away check build (the
matching build is untouched) and reports the errors:

    python tools/protos_lint.py                 # all first-party units, summary + per unit
    python tools/protos_lint.py src/Battle/btlMain.c ...
    python tools/protos_lint.py --gate          # exit 1 when a unit has more undeclared calls than the baseline
    python tools/protos_lint.py --write-baseline   # record the current per-unit counts (may only shrink)
    python tools/protos_lint.py --knr           # also count calls through K&R declarations
    python tools/protos_lint.py --json build/protos_lint.json

Vendor trees (RenderWare, CRI, sce, libc) and src/Event/Fcl are skipped, as in the census; units
built with another compiler are skipped too.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO / "tools"))

BASELINE = REPO / "config" / "protos_lint_baseline.json"
SKIP_PREFIXES = ("src/rw/", "src/sce/", "src/cri/", "src/lib/", "src/Event/Fcl/")
SKIP_FILES = {"src/libc_core.c", "src/_divdi3.c", "src/_moddi3.c", "src/libcdvd.c"}

# one diagnostic: the source line, then `# Warning:`/`# Error:` with the caret, then the message
CHUNK = re.compile(r"#\s+(?P<line>\d+):(?P<src>[^\n]*)\n#\s+(?P<kind>Error|Warning):[^\n]*\n#\s+(?P<msg>[^\n]*)")


def parse_log(log: str) -> list[dict]:
    """[{file, line, src, kind, msg}] for every `function has no prototype` diagnostic."""
    out = []
    file_ = None
    for part in re.split(r"(?=### )", log):
        m = re.search(r"#\s+File:\s+(\S+)", part)
        if m:
            file_ = m.group(1).replace("\\", "/")
        for d in CHUNK.finditer(part):
            if "function has no prototype" in d.group("msg"):
                out.append(dict(file=file_, line=int(d.group("line")), src=d.group("src").strip(),
                                kind=d.group("kind").lower()))
    return out


def first_party_units() -> list[str]:
    import srcunits as SU
    import toolchain as TC
    units = []
    for p in SU.unit_sources():
        rel = SU.rel(p)
        if rel.startswith(SKIP_PREFIXES) or rel in SKIP_FILES:
            continue
        if not TC.is_default_unit(p):
            continue
        units.append(rel)
    return sorted(units)


def lint_unit(rel: str, cfg: dict) -> list[dict]:
    import toolchain as TC
    with tempfile.TemporaryDirectory(prefix="p3protos_") as td:
        out = Path(td) / "lint.o"
        try:
            command = TC.compile_command(REPO / rel, cfg, out) + ["-requireprotos"]
        except TC.ToolchainError as error:
            return [dict(file=rel, line=0, src=str(error), kind="error")]
        p = subprocess.run(command, cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    return parse_log(p.stdout)


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("units", nargs="*")
    ap.add_argument("--gate", action="store_true",
                    help="exit 1 when a unit has more calls with no prototype than config/protos_lint_baseline.json "
                         "allows (no baseline file: any call fails)")
    ap.add_argument("--write-baseline", action="store_true", help="write the per-unit counts as the new baseline")
    ap.add_argument("--knr", action="store_true", help="also report calls through K&R declarations (warnings)")
    ap.add_argument("--json", type=Path)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--list", action="store_true", help="print every diagnostic, not only per-unit counts")
    args = ap.parse_args(argv)
    import verify
    cfg = verify.load_config()
    units = [u.replace("\\", "/") for u in args.units] or first_party_units()
    with ThreadPoolExecutor(max_workers=args.jobs) as ex:
        results = list(ex.map(lambda u: (u, lint_unit(u, cfg)), units))
    errors = {u: [d for d in ds if d["kind"] == "error"] for u, ds in results}
    warnings = {u: [d for d in ds if d["kind"] == "warning"] for u, ds in results}
    bad = {u: ds for u, ds in errors.items() if ds}
    n_err = sum(len(ds) for ds in bad.values())
    n_warn = sum(len(ds) for ds in warnings.values())
    for u in sorted(bad):
        print(f"{u}: {len(bad[u])} call(s) with no prototype")
        if args.list:
            for d in bad[u]:
                print(f"    {d['file']}:{d['line']}: {d['src'][:100]}")
    print(f"protos lint: {len(units)} units, {len(bad)} with an undeclared call, {n_err} call(s)"
          + (f"; {n_warn} call(s) through K&R declarations" if args.knr else ""))
    counts = {u: len(ds) for u, ds in sorted(bad.items())}
    if args.write_baseline:
        BASELINE.write_text(json.dumps(counts, indent=1) + chr(10), encoding="utf-8")
        print(f"wrote {BASELINE.relative_to(REPO)}: {len(counts)} unit(s), {n_err} call(s)")
    worse = []
    if args.gate:
        allowed = json.loads(BASELINE.read_text(encoding="utf-8")) if BASELINE.is_file() else {}
        worse = [(u, n, allowed.get(u, 0)) for u, n in counts.items() if n > allowed.get(u, 0)]
        for u, n, a in worse:
            print(f"GATE: {u}: {n} call(s) with no prototype, baseline allows {a}")
        stale = [u for u in allowed if u in units and counts.get(u, 0) < allowed[u]]
        if stale and not worse:
            print(f"{len(stale)} unit(s) are below their baseline: run --write-baseline to ratchet it down")
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(json.dumps(dict(errors=errors, warnings=warnings if args.knr else {}), indent=1))
    return 1 if worse else 0


if __name__ == "__main__":
    sys.exit(main())

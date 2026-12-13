#!/usr/bin/env python3
"""Generate build.ninja for the Persona 3 FES matching build (see docs/building.md).

    python configure.py [--no-split] [--force-split] [--split-only]
    ninja

`ninja` compiles every decompiled TU, decides which of them link as real C
objects, carves the retail assembly around them, assembles and links the
loadable image, splices it into the retail ELF wrapper and finally checks
build/SLUS_216.21 against config/checksum.sha1.  Every edge runs one stage of
tools/build.py, so the graph and `python tools/build.py` share all logic.

Which TUs link as C is only known after they are compiled and compared with
retail, so build.ninja has two shapes.  Until build/plan.json exists it holds the
compile/eligibility/plan edges and a regeneration edge; once ninja has built the
plan, that edge re-runs this script, which then adds the carve, assemble, link,
splice and checksum edges for exactly that plan.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "tools"))

import ninja_syntax  # noqa: E402
import symnames  # noqa: E402
import srcunits  # noqa: E402

# Paths are spelled with forward slashes everywhere: build.ninja must read the same
# on Windows and Linux, and commands run from the repository root.
BUILD = "build"
SPLAT_YAML = "config/slus21621.yaml"
CHECKSUM = "config/checksum.sha1"
RETAIL_ELF_OUT = f"{BUILD}/SLUS_216.21"
PLAN = f"{BUILD}/plan.json"
SPLAT_STAMP = "asm/.splat_stamp"  # beside its output, so wiping build/ never forces a re-split
MARKER_CACHE = f"{BUILD}/.marker_cache.json"
CANDIDATE_RULE = 2  # bump when build.is_candidate changes meaning (2: NONMATCHING units link too)
SPLAT_FILES = ("asm/code1.s", "asm/code2.s")

# Files some stage reads; listed as implicit inputs so that editing one reruns
# exactly the edges that depend on it.  Entries that do not exist are skipped.
COMPILER_CONFIG = ("tools/toolchain.py", "tools/eegcc_shim.py", "config/compilers.txt",
                   "config/cflags.txt", "tools/verify_config.json", "tools/verify_config.local.json")
SYMBOL_FILES = ("config/symbol_addrs.txt", "config/symbols_recovered.txt", "config/symbol_aliases.txt",
                "undefined_syms_auto.txt", "undefined_funcs_auto.txt")


def existing(paths) -> list[str]:
    return [str(p) for p in paths if (ROOT / p).exists()]


def python_command() -> str:
    """How build.ninja spells the interpreter: the bare name when PATH resolves it to
    this interpreter (so the file is portable), otherwise the quoted absolute path."""
    exe = Path(sys.executable)
    found = shutil.which(exe.name)
    if found and Path(found).resolve() == exe.resolve():
        return exe.stem if os.name == "nt" else exe.name
    return f'"{exe}"' if os.name == "nt" else shlex.quote(str(exe))


# ---------------------------------------------------------------- inputs

def sources() -> list[Path]:
    """Every decompiled TU (permuter scratch files excluded), repo-relative."""
    found = []
    for path in srcunits.unit_sources():  # not the `#include "x.c"` parts of a unit
        found.append(path.relative_to(ROOT))
    return sorted(found, key=lambda p: p.as_posix())  # not Path order: that is host-specific


def candidates(units: list[Path], verify, build) -> list[Path]:
    """The TUs that may link as C: those with marked functions.

    This is the static pre-filter of the eligibility check (build.is_candidate);
    scanning markers is slow, so verdicts are cached by file content."""
    cache_path = ROOT / MARKER_CACHE
    try:
        cache = json.loads(cache_path.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        cache = {}
    fresh, picked = {}, []
    for unit in units:
        digest = hashlib.sha1(b"".join(p.read_bytes() for p in srcunits.unit_files(ROOT / unit))).hexdigest()
        entry = cache.get(unit.as_posix())
        if not entry or entry["sha1"] != digest or entry.get("rule") != CANDIDATE_RULE:
            entry = {"sha1": digest, "rule": CANDIDATE_RULE,
                     "candidate": build.is_candidate(verify.scan_markers(ROOT / unit))}
        fresh[unit.as_posix()] = entry
        if entry["candidate"] and build.link_supported(ROOT / unit):
            picked.append(unit)
    if fresh != cache:
        cache_path.parent.mkdir(parents=True, exist_ok=True)
        cache_path.write_text(json.dumps(fresh, indent=0, sort_keys=True) + "\n", encoding="utf-8")
    return picked


# ---------------------------------------------------------------- splat

def splat_digest(image_sha1: str) -> str:
    """What the splat output depends on: its config, the symbol names it prints,
    the image it disassembles and the splat release."""
    try:
        from importlib.metadata import version
        splat_version = version("splat64")
    except Exception:  # noqa: BLE001 - any packaging problem means "unknown"
        splat_version = "unknown"
    digest = hashlib.sha1(f"splat {splat_version} image {image_sha1}\0".encode())
    for name in (SPLAT_YAML, "config/symbol_addrs.txt"):
        digest.update(name.encode() + b"\0")
        digest.update((ROOT / name).read_bytes() + b"\0")
    return digest.hexdigest()


def run_splat(image_sha1: str, force: bool) -> None:
    """Disassemble image.bin into asm/ when it is missing or its inputs changed."""
    digest = splat_digest(image_sha1)
    stamp = ROOT / SPLAT_STAMP
    current = (all((ROOT / f).is_file() for f in SPLAT_FILES) and stamp.is_file()
               and stamp.read_text(encoding="utf-8") == digest)
    if current and not force:
        return
    print("splat: splitting image.bin into asm/ (a couple of minutes)", flush=True)
    try:
        subprocess.run([sys.executable, "-m", "splat", "split", SPLAT_YAML], cwd=ROOT, check=True)
    except (OSError, subprocess.CalledProcessError) as error:
        stamp.unlink(missing_ok=True)
        sys.exit(f"configure: splat failed ({error}); install it with "
                 f"`python -m pip install -r requirements.txt`")
    for name in SPLAT_FILES:
        if not (ROOT / name).is_file():
            sys.exit(f"configure: splat did not write {name}")
    stamp.parent.mkdir(parents=True, exist_ok=True)
    stamp.write_text(digest, encoding="utf-8")


# ---------------------------------------------------------------- graph

def load_plan(unit_names: list[str]) -> dict | None:
    """build/plan.json when it describes exactly the current candidate set."""
    try:
        plan = json.loads((ROOT / PLAN).read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return None
    if plan.get("schema") != 1 or plan.get("units") != unit_names:
        return None
    return plan


def write_ninja(args, build, units: list[Path], picked: list[Path]) -> bool:
    """Write build.ninja (only when it changed, so ninja's restat can skip a reload)."""
    c = build.cfg()
    py = python_command()
    draft = ROOT / "build.ninja.tmp"
    out = draft.open("w", encoding="utf-8", newline="\n")
    n = ninja_syntax.Writer(out)
    stage = f"{py} tools/build.py --stage"

    n.comment("Generated by configure.py; do not edit (see docs/building.md).")
    n.variable("ninja_required_version", "1.10")
    n.newline()

    n.rule("cc", f"{py} tools/build.py --compile $in $out", description="cc $in",
           depfile="$out.d", deps="gcc", restat=True)
    n.rule("elig", f"{stage} eligibility $in $out", description="eligibility $in", restat=True)
    n.rule("plan", f"{stage} plan $out @$out.rsp", description="plan",
           rspfile="$out.rsp", rspfile_content="$in_newline", restat=True)
    n.rule("carve", f"{stage} carve $in", description="carve asm chunks", restat=True)
    n.rule("c_object", f"{stage} c-object $in $out", description="c-object $in", restat=True)
    n.rule("as", f"{stage} asm $in $out --kind $kind --first $first --section $section",
           description="as $out")
    n.rule("link", f"{stage} link $plan", description="link $out")
    n.rule("splice", f"{stage} splice $plan", description="splice $out")
    n.rule("check", f"{stage} checksum $in $out", description="check $in")
    n.rule("linked_report", f"{stage} progress-report $out", description="linked report")
    n.rule("tool", "$cmd", description="$desc", pool="console")
    # console pool: a re-split (a couple of minutes) streams its progress to the terminal
    n.rule("configure", f"{py} configure.py --regen $args", description="configure",
           generator=True, restat=True, pool="console")
    n.newline()

    # -- toolchain files every compile edge depends on
    tools = [c["mwcc"]] if Path(c["mwcc"]).is_file() else []
    cc_deps = existing(("tools/build.py", "tools/build_cache.py", *COMPILER_CONFIG)) + tools
    elig_deps = existing(("tools/build.py", "tools/verify.py", "tools/slus21621_functions.json",
                          "image.bin", *SYMBOL_FILES))
    plan_deps = existing(("tools/build.py", "tools/slus21621_functions.json", *SPLAT_FILES))

    # -- one compile edge per TU
    n.comment("--- compile: one edge per src/**/*.c (tools/build.py --compile) ---")
    cc_obj = {u: f"{BUILD}/obj/{u.as_posix()}.o" for u in units}
    for unit in units:
        n.build(cc_obj[unit], "cc", unit.as_posix(), implicit=cc_deps)
    n.build("objs", "phony", [cc_obj[u] for u in units])
    n.newline()

    # -- eligibility + plan (static part)
    n.comment("--- which TUs link as C (tools/build.py --stage eligibility / plan) ---")
    verdicts = []
    for unit in picked:
        verdict = f"{BUILD}/elig/{unit.relative_to('src').as_posix()}.json"
        verdicts.append(verdict)
        # the link object is the analysis object with NONMATCHING code replaced by retail's
        # (tools/elfstrip.py) and its names resolved (tools/symnames.py)
        link_inputs = existing(COMPILER_CONFIG) + existing(("tools/elfstrip.py", "tools/symnames.py",
                                                            symnames.TABLES))
        n.build(verdict, "elig", [unit.as_posix(), cc_obj[unit]], implicit=elig_deps + link_inputs,
                implicit_outputs=[linked_object(unit)])
    n.build(PLAN, "plan", verdicts, implicit=plan_deps)
    n.newline()

    unit_names = sorted(u.as_posix() for u in picked)
    plan = load_plan(unit_names)
    defaults = [PLAN]
    if plan is None:
        n.comment("No current plan yet: building it makes ninja re-run configure.py,\n"
                  "which then adds the carve/assemble/link/splice/check edges.")
    else:
        defaults = write_image_edges(n, build, plan, cc_obj, cc_deps)
    n.newline()

    # -- tool targets
    n.comment("--- checks and reports (always run) ---")
    run_dir = f"{BUILD}/.run"
    tool_targets = {
        "verify": (f"{py} tools/verify.py", "verify (per-function match report)", []),
        "objdiff": (f"{py} tools/gen_objdiff.py", "objdiff inputs", []),
        "progress": (f"{py} tools/progress.py", "progress", []),
        "plausibility": (f"{py} tools/plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --argcast --pragmas --rwslots", "plausibility gate (with the call-cast, union (both passes), type-pun, pointer-laundering, pragma-scope and rwGlobals-slot gates)", []),
        "names": (f"{py} tools/name_audit.py --gate", "name provenance gate", []),
        "reloc": (f"{py} tools/reloc_audit.py --report {BUILD}/verify.json --gate",
                  "call and callback relocation gate", [f"{BUILD}/verify.json"]),
        "literals": (f"{py} tools/literal_audit.py --report {BUILD}/verify.json --gate --unmarked",
                     "literal content gate (MATCH rows' data, and every string of every unit against retail's image)", [f"{BUILD}/verify.json"]),
        "data": (f"{py} tools/data_audit.py --gate",
                 "data audit gate (every static table with a retail address, as the compiler laid it out, equals retail's bytes)",
                 [f"{BUILD}/SLUS_216.21.ok"] if plan is not None else []),   # the objects of the units the image is built from
        "protos": (f"{py} tools/proto_conflicts.py --gate --lint",
                   "prototype gates (no call without a prototype; one signature per function across the units)", []),
        "defuse": (f"{py} tools/defuse_check.py --gate",
                   "call sites agree with matched definitions (arity, void used)", []),
        "returns": (f"{py} tools/return_audit.py --gate",
                    "result gate (no non-void function falls off its end, no void function whose result retail's callers read)", []),
        "lint": (f"{py} tools/decomp_lint.py --severity error", "decomp lint gate (error tier)", []),
        "readability": (f"{py} tools/readability.py --gate",
                        "readability ratchet (no count of tools/readability.py above config/readability_baseline.json; needs python clang)", []),
        "protonames": (f"{py} tools/proto_names.py lint --gate",
                       "parameter-name gate (no declaration lacks a name another declaration has; no new disagreement; needs python clang)", []),
        "stalenames": (f"{py} tools/stale_names.py --check",
                       "stale-name gate (no renamed-away identifier in docs, templates, tool docstrings or comments; config/rename_history.tsv)", []),
        "test": (f"{py} -m unittest discover -s tests", "unit tests", []),
    }
    if plan is not None:
        n.build(f"{BUILD}/linked_report.json", "linked_report",
                implicit=[f"{BUILD}/SLUS_216.21.ok", PLAN])
        tool_targets["report"] = (
            f"{py} tools/progress.py --linked-report {BUILD}/linked_report.json",
            "progress report", [f"{BUILD}/linked_report.json"])
        # The default build keeps the linked report current: a report left over from an older build describes a
        # different set of linked functions, and tools/progress.py would refuse it (or, before it checked, publish it).
        defaults = [*defaults, f"{BUILD}/linked_report.json"]
    for name, (command, desc, deps) in tool_targets.items():
        # The stamp never exists, so the edge runs every time; the phony alias gives
        # it a clean name even where a file or directory of that name exists.
        n.build(f"{run_dir}/{name}", "tool", implicit=deps, variables={"cmd": command, "desc": desc})
        n.build(name, "phony", f"{run_dir}/{name}")
    n.newline()

    # -- regeneration
    configure_inputs = existing(("configure.py", "tools/ninja_syntax.py", "tools/build.py",
                                 "tools/verify.py", "tools/elfstrip.py", "tools/symnames.py", SPLAT_YAML, "config/symbol_addrs.txt",
                                 CHECKSUM, *COMPILER_CONFIG))
    configure_inputs += [u.as_posix() for u in units] + [PLAN]
    regen_args = [a for a in sys.argv[1:] if a not in ("--force-split", "--split-only", "--regen")]
    n.build("build.ninja", "configure", implicit=configure_inputs,
            variables={"args": subprocess.list2cmdline(regen_args) if os.name == "nt"
                       else shlex.join(regen_args)})
    n.newline()
    n.default(defaults)
    out.close()

    target = ROOT / "build.ninja"
    new = draft.read_bytes()
    if target.is_file() and target.read_bytes() == new:
        draft.unlink()
        return False
    os.replace(draft, target)
    return True


def linked_object(unit: Path) -> str:
    """The object the eligibility edge writes for a unit that links (data absolutized)."""
    return f"{BUILD}/elig/{unit.relative_to('src').as_posix()}.linked.o"


def write_image_edges(n, build, plan: dict, cc_obj: dict, cc_deps: list[str]) -> list[str]:
    """Edges that depend on the plan: carve, per-chunk assembly, C objects, link,
    splice and the final checksum.  Returns the default targets."""
    n.comment("--- the image, as planned in build/plan.json ---")
    objs: list[str] = []

    gen_srcs = [ch["src"] for ch in plan["chunks"] if ch["src"].startswith(f"{BUILD}/asm/")]
    if gen_srcs:
        n.build(gen_srcs, "carve", PLAN, implicit=existing(("tools/build.py", *SPLAT_FILES)))

    as_deps = existing(("tools/build.py", "tools/asm.py", "asm/macro.inc", "image.bin"))
    for ch in plan["chunks"]:
        obj = build.chunk_object_path(ch).relative_to(ROOT).as_posix()
        objs.append(obj)
        n.build(obj, "as", ch["src"], implicit=as_deps,
                variables={"kind": ch["kind"], "first": hex(ch["first"]), "section": ch["section"]})

    for cobj in plan["cobjs"]:
        src = Path(cobj["src"])
        objs.append(cobj["obj"])
        parts = [p.relative_to(ROOT).as_posix() for p in srcunits.unit_files(ROOT / src)[1:]]  # `#include "x.c"` parts
        n.build(cobj["obj"], "c_object", src.as_posix(),
                implicit=[cc_obj[src], linked_object(src), *parts])

    c = build.cfg()
    link_deps = existing(("tools/build.py", *SYMBOL_FILES)) + [PLAN]
    if Path(c["ld_exe"]).is_file():
        link_deps.append(c["ld_exe"])
    elf = f"{BUILD}/slus21621.elf"
    n.build(elf, "link", objs, implicit=link_deps,
            implicit_outputs=[f"{BUILD}/slus21621.lcf", f"{BUILD}/slus21621.rsp"],
            variables={"plan": PLAN})
    n.build(RETAIL_ELF_OUT, "splice", elf, implicit=existing(("tools/build.py", "image.bin")) + [PLAN],
            variables={"plan": PLAN})
    ok = f"{BUILD}/SLUS_216.21.ok"
    n.build(ok, "check", CHECKSUM, implicit=[RETAIL_ELF_OUT, "tools/build.py"])
    n.build("all", "phony", ok)
    return ["all"]


# ---------------------------------------------------------------- main

def ensure_image(build, c: dict) -> str:
    """image.bin (the loadable segment of the retail ELF), created when absent."""
    image = ROOT / "image.bin"
    if not image.is_file():
        if not c.get("retail_elf"):
            sys.exit("configure: image.bin is missing and retail_elf is not set "
                     "(tools/verify_config.local.json or P3_RETAIL_ELF)")
        print("configure: extracting image.bin from the retail ELF")
        build.extract_image(c)
    digest = hashlib.sha1(image.read_bytes()).hexdigest()
    if digest != build.IMAGE_SHA1:
        sys.exit(f"configure: image.bin sha1 {digest} is not the NTSC-U image {build.IMAGE_SHA1}")
    return digest


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--no-split", action="store_true", help="do not run splat")
    ap.add_argument("--force-split", action="store_true", help="run splat even if its inputs are unchanged")
    ap.add_argument("--split-only", action="store_true", help="run splat and stop")
    ap.add_argument("--regen", action="store_true", help=argparse.SUPPRESS)  # ninja re-running us
    args = ap.parse_args()

    os.chdir(ROOT)
    import build  # tools/build.py (after the sys.path insert above)
    import verify
    c = build.cfg()
    image_sha1 = ensure_image(build, c)
    if not args.no_split or args.split_only:
        run_splat(image_sha1, args.force_split or args.split_only)
    if args.split_only:
        return

    if not Path(c["mwcc"]).is_file():
        sys.exit(f"configure: mwcc not found: {c['mwcc']} (tools/verify_config.local.json or P3_MWCC)")
    if not Path(c["ld_exe"]).is_file():
        sys.exit(f"configure: mwldps2.exe not found next to mwccps2.exe: {c['ld_exe']}")
    if not c.get("retail_elf") or not Path(c["retail_elf"]).is_file():
        sys.exit("configure: retail_elf not found (tools/verify_config.local.json or P3_RETAIL_ELF)")
    if not args.regen:  # ninja re-runs this on every source edit; probe the tools once
        if shutil.which("ninja") is None:
            print("configure: warning: ninja is not on PATH (pip install ninja)", file=sys.stderr)
        build.A.find_gnu_tool("mipsel-linux-gnu-as", "P3_AS")
        build.A.find_gnu_tool("mipsel-linux-gnu-objcopy", "P3_OBJCOPY")
    for name in SPLAT_FILES:
        if not (ROOT / name).is_file():
            sys.exit(f"configure: {name} is missing; run without --no-split")

    units = sources()
    symnames.write_tables()
    picked = candidates(units, verify, build)
    changed = write_ninja(args, build, units, picked)
    print(f"configured {len(units)} units ({len(picked)} candidates); "
          f"{'wrote' if changed else 'kept'} build.ninja; run ninja")


if __name__ == "__main__":
    main()

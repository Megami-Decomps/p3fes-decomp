#!/usr/bin/env python3
"""The rename half of the manifest renderer: `func` / `data` / `field` rows -> the outputs of tools/rename.py, rename_data.py, rename_fields.py, in memory.

`manifest_render.render()` groups the approved rows the way the renamers are run (one defining FILE per tools/rename.py run, one run for all data rows,
one STRUCT group per tools/rename_fields.py plan) and calls `render_groups(rd)`. Each group is built with the renamer's own `build()` on the render's
overlay tree (tools/txn.py): the registry (`config/name_sources.txt`, `symbols_recovered.txt`), the ledger rows, the provisional tags, the config
re-keys (`proto_names_baseline.txt`, `proto_conflicts_baseline.txt`, the allowlists) and every source spelling are staged, nothing is written. A group that
fails (a name in use, evidence a latin-1 file cannot hold, a tag with no place, a file a live lane owns) fails ITS ROWS, each reconciled with the reason.

Function and data groups chain: the second group scans the first group's output. Field groups need libclang's scan of the tree (`rename_fields.py
--save-scan`, minutes); they are rendered from `rd.field_scan` (a path) against the PRISTINE tree into a separate overlay, because a scan's byte offsets are
only valid for the files it read; a file that a field group and a rename group both change is a conflict (both groups' rows are explained, apply them in two
runs). Without a scan the field rows are listed as plan entries (the groups) and explained as not rendered.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import manifest as MF  # noqa: E402
import txn  # noqa: E402


def render_groups(rd):
    import rename as RN
    import rename_data as RD
    import name_dupes as D

    tree = rd.tree
    rows = rd.manifest.rows
    exclude = RN.read_exclude(Path(tree.root) / "config" / "rename_exclude.txt")
    registered = {(e.name, e.addr) for e in D.read_registry(tree.root)}
    texts = None
    field_groups = []
    for g in rd.groups:
        gid = "%s %s" % (g["tool"], g["unit"])
        if g["tool"] == "rename_fields.py":
            field_groups.append(g)
            continue
        if texts is None:
            texts = RN.source_texts(tree.root)
        try:
            plan = RN.check_plan([dict(e) for e in g["entries"]])
            if g["tool"] == "rename.py":
                if not g["unit"] or g["unit"] == "(any)":
                    raise RN.PlanError("the rows name no defining file (`where`): one rename run handles one file")
                built = RN.build(plan, g["unit"], tree, exclude, registered, texts=texts)
                renamed = set(built.mapping.values())
                kept_addrs = {p["addr"] for p in built.kept if p["new"] in renamed}       # an entry with no spelling in the tree renamed nothing
                skipped = {s["addr"]: s for s in built.skipped}
            else:
                kept, mapping, skipped_l, counts, touched, _reg, _lines, _rows = RD.build(plan, tree, exclude, registered, texts=texts)
                kept_addrs = {p["addr"] for p in kept}
                skipped = {s["addr"]: s for s in skipped_l}
        except (RN.PlanError, ValueError, txn.EncodeError) as exc:
            for rid in g["rows"]:
                rd.error(rid, "%s: %s" % (gid, exc))
                rd.recon.skip(rid, "preflight error: %s: %s" % (gid, str(exc)[:140]))
            continue
        for rid in g["rows"]:
            addr = rows[rid]["addr"].lower().zfill(8)
            if addr in kept_addrs:
                rd.recon.apply(rid, gid)
            elif addr in skipped:
                rd.recon.skip(rid, "skipped by %s: referenced from a file a lane is editing (%s)" % (gid, ", ".join(skipped[addr]["files"][:3])))
            else:
                rd.recon.skip(rid, "%s found no placeholder or old spelling of %s in src/ or include/ (already renamed, or a wrong address)" % (gid, addr))
                rd.warn(rid, "no spelling of %s in the tree for %s" % (addr, gid))
    if field_groups:
        _render_fields(rd, field_groups)


def _render_fields(rd, groups):
    import rename_fields as RF

    scan_path = getattr(rd, "field_scan", None)
    if not scan_path:
        for g in groups:
            for rid in g["rows"]:
                rd.recon.skip(rid, "field group %s is emitted as plan entries; rendering needs the libclang scan (`rename_fields.py --save-scan`, pass --field-scan)" % g["unit"])
        return
    scan = json.loads(Path(scan_path).read_text(encoding="utf-8"))
    ftree = txn.Tree(rd.tree.root)
    taken = set(rd.tree.changed())
    for g in groups:
        try:
            plan = RF.load_plan_entries([dict(e) for e in g["entries"]])
            texts, new_registry, reg_raw, counts, decls, skipped, _old = RF.build(plan, scan, rd.tree.root)
            clash = sorted((set(texts) | ({"config/field_sources.txt"} if new_registry != reg_raw else set())) & (taken | set(ftree.changed())))
            if clash:
                raise RF.FieldError("changes %s, which another group of this render also changes: apply the groups in separate runs" % ", ".join(clash[:3]))
            for rel, text in texts.items():
                ftree.set_text(rel, text, "latin-1")
            if new_registry != reg_raw:
                ftree.set_text("config/field_sources.txt", new_registry, "latin-1")
        except (RF.FieldError, ValueError, OSError, txn.EncodeError) as exc:
            for rid in g["rows"]:
                rd.error(rid, "rename_fields %s: %s" % (g["unit"], exc))
                rd.recon.skip(rid, "preflight error: rename_fields %s: %s" % (g["unit"], str(exc)[:140]))
            continue
        for rid in g["rows"]:
            rd.recon.apply(rid, "rename_fields.py %s" % g["unit"])
    for rel, data in ftree.changed().items():
        rd.tree.set(rel, data)

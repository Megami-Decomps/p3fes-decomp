#!/usr/bin/env python3
"""Transactional file edits for the renamers and the manifest renderer (speedrev 3B: "transactional rendering").

The old renamers wrote files one after the other and, on a failed gate, restored with `git checkout -- <files> config`: that throws away
every unrelated uncommitted edit of the shared files they touched (the whole `config/` directory in tools/rename.py) and, run on a tree the
lane had edited, lost work (W6-sys, R5-APPLY-s N14); a plan with a character latin-1 cannot hold crashed halfway through the writes (R3-low).
This module is the other way to do it:

  * `Tree` is an in-memory view of a checkout: reads fall through to the disk, writes go to an overlay. Every renamer builds ALL its outputs
    in the overlay (nothing is written), so a dry run writes nothing and two builders can run one after the other on each other's output.
  * `Tree.encode_all()` encodes every changed file BEFORE any byte is written: a character the file's encoding cannot hold is reported with
    file, line and column (`EncodeError`), never half-way.
  * `Transaction(tree, allow)` writes the changed files, only paths of an explicit allowlist (a path outside it is refused before the first
    write), after checking that each file on disk is still what the overlay was built from (another writer changed it: `Conflict`, nothing
    written). It keeps the original bytes of what it overwrites in memory; `rollback()` puts back exactly those files, and only when the file
    still holds the bytes the transaction wrote (a file somebody else changed since is left alone and reported). Nothing else is ever
    restored: no `git checkout`, no directory-wide reset, no deletion.

Encodings: the renamers read sources as latin-1 (bytes preserved, any line ending kept); enum_rules.txt and the review sheets are UTF-8. A
file's encoding is `Tree.encoding_of(path)`: `config/enum_rules.txt` and `config/magic_accepted.txt` are utf-8, everything else latin-1.
"""
from __future__ import annotations

import hashlib
import os
from pathlib import Path

UTF8_FILES = {"config/enum_rules.txt", "config/magic_accepted.txt", "config/readability_baseline.json", "config/magic_key_owners.txt",
              "config/readability_identities.txt", "config/enum_sources.txt", "docs/provisional-enums.md"}


class EncodeError(ValueError):
    """A changed file holds a character its encoding cannot represent: nothing was written."""


class Conflict(RuntimeError):
    """A file on disk is no longer what the overlay was built from (or is outside the allowlist): nothing was written."""


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def encoding_of(rel: str) -> str:
    return "utf-8" if rel in UTF8_FILES else "latin-1"


def pre_encode(rel: str, text: str, encoding: str | None = None) -> bytes:
    """`text` encoded for file `rel`; raises EncodeError naming the first character the encoding cannot hold."""
    enc = encoding or encoding_of(rel)
    try:
        return text.encode(enc)
    except UnicodeEncodeError as exc:
        line = text.count("\n", 0, exc.start) + 1
        col = exc.start - (text.rfind("\n", 0, exc.start) + 1) + 1
        raise EncodeError("%s:%d:%d: %r cannot be written as %s (evidence and names must be plain %s text)" % (
            rel, line, col, text[exc.start:exc.end], enc, "ASCII" if enc == "latin-1" else enc)) from None


class Tree:
    """A checkout seen through an overlay. `read(rel)` is the overlay's bytes else the disk's; `set` / `set_text` never touch the disk."""

    def __init__(self, root):
        self.root = Path(root)
        self.overlay: dict[str, bytes | None] = {}      # None: deleted in the overlay
        self.origin: dict[str, bytes | None] = {}       # the disk bytes each overlay path was first read from (None: absent)

    # -- reading
    def _disk(self, rel):
        p = self.root / rel
        try:
            return p.read_bytes()
        except (FileNotFoundError, IsADirectoryError, NotADirectoryError, OSError):
            return None  # a missing file, or a name this OS cannot hold (`?`): absent

    def exists(self, rel) -> bool:
        return self.read_or_none(rel) is not None

    def read_or_none(self, rel):
        if rel in self.overlay:
            return self.overlay[rel]
        return self._disk(rel)

    def read(self, rel) -> bytes:
        data = self.read_or_none(rel)
        if data is None:
            raise FileNotFoundError(rel)
        return data

    def text(self, rel, encoding=None) -> str:
        return self.read(rel).decode(encoding or encoding_of(rel))

    def text_or(self, rel, default="", encoding=None) -> str:
        data = self.read_or_none(rel)
        return default if data is None else data.decode(encoding or encoding_of(rel))

    def walk(self, sub, suffixes=(".c", ".h")):
        """Relative paths under `sub` (disk plus overlay, minus overlay deletions), sorted."""
        seen = set()
        base = self.root / sub
        for dp, dn, fn in os.walk(base):
            dn.sort()
            for f in sorted(fn):
                if f.endswith(suffixes):
                    seen.add((Path(dp) / f).relative_to(self.root).as_posix())
        for rel, data in self.overlay.items():
            if rel.startswith(sub.rstrip("/") + "/") and rel.endswith(suffixes):
                (seen.add if data is not None else seen.discard)(rel)
        return sorted(seen)

    # -- writing (overlay only)
    def set(self, rel, data: bytes):
        if rel not in self.origin:
            self.origin[rel] = self._disk(rel)
        self.overlay[rel] = data

    def set_text(self, rel, text: str, encoding=None):
        """Stage `text` for `rel`, encoded now: an unrepresentable character raises EncodeError at the call that made it."""
        self.set(rel, pre_encode(rel, text, encoding))

    def changed(self) -> dict[str, bytes]:
        """{rel: new bytes} of the overlay paths whose bytes differ from the disk (creations included, deletions not supported)."""
        out = {}
        for rel, data in self.overlay.items():
            if data is None:
                raise Conflict("%s: deleting a file is not supported (the owner stop order forbids it)" % rel)
            if data != self.origin.get(rel):
                out[rel] = data
        return dict(sorted(out.items()))

    def encode_all(self):
        """Every changed file is bytes already (set_text encodes); this re-checks that nothing was staged as text by mistake. -> changed()."""
        for rel, data in self.overlay.items():
            if not isinstance(data, (bytes, type(None))):
                raise EncodeError("%s: staged as %s, not bytes" % (rel, type(data).__name__))
        return self.changed()


class Transaction:
    """Write `tree.changed()` to disk; `rollback()` restores only what this transaction wrote."""

    def __init__(self, tree: Tree, allow):
        self.tree = tree
        self.allow = [a.replace("\\", "/") for a in allow]
        self.originals: dict[str, bytes | None] = {}
        self.written: dict[str, bytes] = {}

    def allowed(self, rel) -> bool:
        return any(rel == a or (a.endswith("/") and rel.startswith(a)) for a in self.allow)

    def check(self):
        """Everything that can be known before the first write: the allowlist, and that no file changed on disk since the overlay read it."""
        changed = self.tree.encode_all()
        outside = [r for r in changed if not self.allowed(r)]
        if outside:
            raise Conflict("paths outside the allowlist: %s (allowed: %s)" % (", ".join(outside[:8]), ", ".join(self.allow) or "none"))
        for rel in changed:
            now = self.tree._disk(rel)
            if now != self.tree.origin.get(rel):
                raise Conflict("%s changed on disk since the outputs were built; nothing written" % rel)
        return changed

    def commit(self):
        """Write every changed file. -> the sorted list of paths written. A write error rolls back what this call already wrote, then re-raises."""
        changed = self.check()
        try:
            for rel, data in changed.items():
                p = self.tree.root / rel
                self.originals[rel] = self.tree._disk(rel)
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(data)
                self.written[rel] = data
        except BaseException:
            self.rollback()
            raise
        return sorted(changed)

    def rollback(self):
        """Put back the original bytes of the files this transaction wrote, if they still hold what it wrote. -> (restored, left alone)."""
        restored, left = [], []
        for rel, data in list(self.written.items()):
            p = self.tree.root / rel
            if self.tree._disk(rel) != data:
                left.append(rel)       # somebody else wrote it since: not ours to restore
                continue
            orig = self.originals.get(rel)
            if orig is None:
                left.append(rel)       # a file this transaction created: never deleted (owner stop order); listed for the caller
                continue
            p.write_bytes(orig)
            restored.append(rel)
        self.written.clear()
        return sorted(restored), sorted(left)


def stage(tree: Tree, files: dict):
    """Stage {rel: text or bytes} into the tree (text is encoded by the file's encoding now)."""
    for rel, v in files.items():
        if isinstance(v, bytes):
            tree.set(rel, v)
        else:
            tree.set_text(rel, v)


def run_checked(tree: Tree, allow, checks, log=print):
    """Write the tree's changes (one Transaction), then run the post-write `checks` ([(name, callable -> (ok, detail))]) against the disk. A failed
    check, a crashing check or an interrupt rolls back EXACTLY the files this call wrote (never `git checkout`, never a directory).

    -> (ok, written paths, message). `message` is empty on success; on failure it says what failed, which files were restored and which were
    left alone because somebody changed them after the write."""
    tx = Transaction(tree, allow)
    try:
        written = tx.commit()
    except (Conflict, EncodeError, OSError) as exc:
        return False, [], "nothing written: %s" % exc
    try:
        for name, fn in checks:
            ok, detail = fn()
            log("%s rc %d" % (name, 0 if ok else 1))
            if not ok:
                restored, left = tx.rollback()
                return False, written, "%s failed:\n%s\nrestored %d file(s) to the bytes they had before this run%s" % (
                    name, (detail or "").strip()[-800:], len(restored), "; left alone (changed since the write): %s" % ", ".join(left) if left else "")
    except Exception as exc:  # noqa: BLE001  (a crashed check must not leave a half-renamed tree)
        restored, left = tx.rollback()
        return False, written, "%r raised in a check; restored %d file(s)%s" % (exc, len(restored), "; left alone: %s" % ", ".join(left) if left else "")
    except BaseException:
        tx.rollback()
        raise
    return True, written, ""

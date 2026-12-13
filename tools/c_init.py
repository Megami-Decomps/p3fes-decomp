#!/usr/bin/env python3
"""C initialiser text for a typed object, read from retail's bytes.

tools/data_define.py defines a table `static const T name[N] = {...}` where its one unit reads it. For a scalar table that is
a list of numbers; for a table of structs the initialiser has to follow the struct: nested braces, arrays inside rows, strings
for `char` arrays, `&symbol` / `"literal"` / a function name for the pointer members. This module is that part.

    defs = load_defs(extra_texts)                       # type name -> definition text (include/**/*.h and the unit's files)
    node = type_node("SflShuffleProfile", defs)              # the layout: size, alignment, fields (c_layout's rules)
    text = render_elements(image, 0x68d930, node, 50, resolver)

`resolver(addr, pointee_type_text)` returns the C expression of a pointer value (`0` for NULL). The module refuses (ValueError)
what it cannot write truthfully: a bitfield, a union, a type it does not know, a non-zero padding byte, a `u32` / `s32` member
that holds what looks like an address (retype the member as a pointer first) and a pointer the resolver cannot name.
"""
from __future__ import annotations

import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import c_items  # noqa: E402
import c_layout as CL  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
BASE = 0x100000
ADDRESS_RANGE = (0x5A0000, 0x9ACC80)

# name -> (size, signed, float)
SCALAR = {
    "char": (1, False, False), "signed char": (1, True, False), "unsigned char": (1, False, False),
    "s8": (1, True, False), "u8": (1, False, False), "S8": (1, True, False), "U8": (1, False, False), "bool": (1, False, False),
    "short": (2, True, False), "unsigned short": (2, False, False), "s16": (2, True, False), "u16": (2, False, False),
    "S16": (2, True, False), "U16": (2, False, False),
    "int": (4, True, False), "signed": (4, True, False), "unsigned int": (4, False, False), "unsigned": (4, False, False),
    "long": (4, True, False), "unsigned long": (4, False, False), "s32": (4, True, False), "u32": (4, False, False),
    "S32": (4, True, False), "U32": (4, False, False), "size_t": (4, False, False),
    "float": (4, True, True), "f32": (4, True, True), "Float32": (4, True, True), "RwReal": (4, True, True),
    "s64": (8, True, False), "u64": (8, False, False), "long long": (8, True, False), "unsigned long long": (8, False, False),
}
QUAL = re.compile(r"\b(?:const|volatile|register|static|extern)\b")


@dataclass
class Node:
    kind: str                    # int | float | ptr | struct | array | bits
    size: int
    align: int
    name: str = ""
    signed: bool = True
    target: str = ""             # ptr: the pointee type text
    fields: list = field(default_factory=list)   # struct: (name, Node, offset)
    elem: "Node | None" = None   # array
    count: int = 0               # array
    char: bool = False           # a `char` element (an array of them is a string)
    shift: int = 0               # bits: the bitfield's lowest bit inside its storage unit (little endian, first member lowest)
    width: int = 0               # bits: its width


def load_defs(extra_texts=()) -> dict:
    """type name -> definition text; `@NAME` -> `#define NAME ...`. Headers under include/, then the extra texts."""
    defs: dict = {}
    sources = [p.read_bytes().decode("latin-1").replace("\r\n", "\n") for p in sorted((REPO / "include").rglob("*.h"))]
    sources += list(extra_texts)
    for text in sources:
        for it in c_items.split_items(text):
            if it.kind == "type":
                for d in it.defines:
                    defs[d.replace("tag:", "")] = it.text
            elif it.kind == "pp":
                for d in it.defines:
                    defs.setdefault("@" + d, it.text)
    return defs


def _round(offset: int, align: int) -> int:
    return (offset + align - 1) // align * align


def _array(elem: Node, dims: list) -> Node:
    node = elem
    for n in reversed(dims):
        node = Node("array", node.size * n, node.align, elem=node, count=n)
    return node


def _dims(text: str, defs: dict) -> list:
    out = []
    for dim in re.findall(r"\[([^\]]*)\]", text or ""):
        n = CL._int(dim, defs)
        if n is None or n == 0:
            raise ValueError(f"array bound {dim!r} not understood")
        out.append(n)
    return out


def type_node(type_str: str, defs: dict, depth: int = 0) -> Node:
    """The layout tree of a type name (typedef, struct tag, scalar, pointer text)."""
    if depth > 12:
        raise ValueError("type nesting too deep: " + type_str)
    t = " ".join(QUAL.sub(" ", type_str).split())
    arr = re.fullmatch(r"([A-Za-z_][\w ]*?) ?((?:\[[^\]]+\])+)", t)
    if arr and "*" not in arr.group(1):                      # an inline array type: `char[0x40]`
        return _array(type_node(arr.group(1), defs, depth + 1), _dims(arr.group(2), defs))
    if "*" in t:
        return Node("ptr", 4, 4, name=t, target=t[:t.rindex("*")].strip())
    bare = re.sub(r"^(?:struct|union|enum)\s+", "", t)
    if bare in SCALAR:
        size, signed, flt = SCALAR[bare]
        return Node("float" if flt else "int", size, min(size, 8), name=bare, signed=signed, char=bare in ("char", "signed char", "unsigned char"))
    text = defs.get(bare)
    if text is None:
        raise ValueError("unknown type " + bare)
    clean = CL.strip_comments(text)
    if "{" in clean:
        head = clean.split("{", 1)[0]
        if re.search(r"\benum\b", head):
            return Node("int", 4, 4, name=bare)
        kind = "union" if re.search(r"\bunion\b", head) else "struct"
        node = _aggregate(kind, CL.body_of(clean) or "", defs, depth)
        node.name = bare
        return node
    if re.match(r"\s*typedef\b[^;{}]*\(\s*\*", clean):
        return Node("ptr", 4, 4, name=bare, target="void")
    m = re.match(r"\s*typedef\s+(.*?)\s*\b(\w+)\s*((?:\[[^\]]*\])*)\s*;?\s*$", clean, re.S)
    if m:
        base = type_node(m.group(1), defs, depth + 1)
        dims = _dims(m.group(3), defs)
        return _array(base, dims) if dims else base
    raise ValueError("type not understood: " + bare)


def _only_bits(node: Node) -> bool:
    return node.kind == "bits" or (node.kind == "struct" and bool(node.fields) and all(_only_bits(f) for _n, f, _o in node.fields))


def _union(body: str, defs: dict, depth: int) -> Node:
    """A union is written through its first member (what a brace initialiser does) when every other member is a bitfield view of
    the same bytes (a packed word and the bit layout the code decodes it with): the first member must cover the union. A union
    whose other members are laid-out types (an integer and a float, two structs) is two typed views of one field: refused."""
    members = [m.strip() for m in CL.split_top(CL.strip_comments(body), ";") if m.strip()]
    if not members:
        raise ValueError("empty union")
    first = _aggregate("struct", members[0] + ";", defs, depth + 1)
    for member in members[1:]:
        try:
            view = _aggregate("struct", member + ";", defs, depth + 1)
        except ValueError as exc:
            if "bitfield" in str(exc):
                continue
            raise
        if _only_bits(view):
            continue                                   # a bitfield view of the same bytes
        raise ValueError("a union cannot be written as an initialiser (give the field one type): " + member[:40])
    return first


def _aggregate(kind: str, body: str, defs: dict, depth: int) -> Node:
    if kind == "union":
        return _union(body, defs, depth)
    fields: list = []
    offset = 0
    align = 1
    unit = None                       # the open bitfield storage unit: [start, size, bits used]
    for member in [m.strip() for m in CL.split_top(CL.strip_comments(body), ";") if m.strip()]:
        if ":" in re.sub(r"::", "", member.split("{")[0]) and "(" not in member:
            bm = re.match(r"^(?P<type>[A-Za-z_][\w ]*?)\s+(?P<name>\w+)\s*:\s*(?P<w>\d+)$", member)
            if bm is None:
                raise ValueError("bitfield member: " + member[:40])
            base = type_node(bm.group("type"), defs, depth + 1)
            width = int(bm.group("w"))
            if base.kind != "int" or width < 1 or width > base.size * 8:
                raise ValueError("bitfield member: " + member[:40])
            if unit is not None and unit[1] == base.size and unit[2] + width <= base.size * 8:
                start, shift = unit[0], unit[2]
                unit[2] += width
            else:
                start = _round(offset, base.align)
                shift = 0
                unit = [start, base.size, width]
                offset = start + base.size
                align = max(align, base.align)
            fields.append((bm.group("name"), Node("bits", base.size, base.align, signed=base.signed, shift=shift, width=width), start))
            continue
        unit = None
        nested = re.match(r"^((?:struct|union)\s*\w*)\s*\{", member)
        decls: list = []              # (name, Node)
        if nested:
            end = member.rfind("}")
            inner = _aggregate(nested.group(1).split()[0], CL.body_of(member) or "", defs, depth + 1)
            names = [t for t in CL.split_top(member[end + 1:], ",") if t.strip()]
            if not names:              # an anonymous member: its fields join this struct
                at = _round(offset, inner.align)
                fields += [(n, f, at + o) for n, f, o in inner.fields]
                offset = at + inner.size
                align = max(align, inner.align)
                continue
            for decl in names:
                dm = re.match(r"^(\*?)\s*(\w+)\s*((?:\[[^\]]*\])*)$", decl.strip())
                if dm is None:
                    raise ValueError("member declarator: " + decl)
                base = Node("ptr", 4, 4, target="void") if dm.group(1) else inner
                dims = _dims(dm.group(3), defs)
                decls.append((dm.group(2), _array(base, dims) if dims else base))
        else:
            parts = CL.split_top(member, ",")
            fp = re.search(r"\(\s*\*\s*(\w+)\s*((?:\[[^\]]*\])*)\s*\)\s*\(", parts[0])
            if fp:
                base = Node("ptr", 4, 4, target="void")
                dims = _dims(fp.group(2), defs)
                decls.append((fp.group(1), _array(base, dims) if dims else base))
            else:
                m = re.match(r"^(?P<type>.*?[\s*])(?P<name>\w+)\s*(?P<arr>(?:\[[^\]]*\])*)$", parts[0], re.S)
                if m is None or not m.group("type").strip():
                    raise ValueError("member not understood: " + parts[0][:50])
                base_text = m.group("type")
                star_split = re.match(r"^(.*?)(\**)\s*$", base_text.strip(), re.S)
                core, stars = star_split.group(1), star_split.group(2)
                dims = _dims(m.group("arr"), defs)
                first = type_node(core + (" *" if stars else ""), defs, depth + 1)
                decls.append((m.group("name"), _array(first, dims) if dims else first))
                for extra in parts[1:]:
                    em = re.match(r"^(\*?)\s*(\w+)\s*((?:\[[^\]]*\])*)$", extra.strip())
                    if em is None:
                        raise ValueError("member declarator: " + extra)
                    node = type_node(core + (" *" if em.group(1) else ""), defs, depth + 1)
                    d2 = _dims(em.group(3), defs)
                    decls.append((em.group(2), _array(node, d2) if d2 else node))
        for name, node in decls:
            offset = _round(offset, node.align)
            fields.append((name, node, offset))
            offset += node.size
            align = max(align, node.align)
    size = _round(offset, align)
    return Node("struct", size, align, fields=fields)


def float_literal(value: float) -> str:
    for digits in range(1, 10):
        text = "%.*g" % (digits, value)
        if struct.unpack("<f", struct.pack("<f", float(text)))[0] == value:
            break
    if "." not in text and "e" not in text and "inf" not in text and "nan" not in text:
        text += ".0"
    return text + "f"


def int_text(value: int, signed: bool) -> str:
    if not signed and value > 255:
        return "0x%x" % value
    return str(value)


def _leaves(node: Node) -> int:
    if node.kind == "array":
        return node.count * _leaves(node.elem)
    if node.kind == "struct":
        return sum(_leaves(f) for _, f, _ in node.fields)
    return 1


def _is_zero(image: bytes, off: int, size: int) -> bool:
    return not any(image[off:off + size])


def _string_text(raw: bytes) -> str:
    import lit_inline
    return lit_inline.escape(raw)


class Group(list):
    """A brace-enclosed initialiser as a list of children (strings or Groups), printed by `layout`."""


def _flat(x) -> str:
    if isinstance(x, Group):
        return "{ " + ", ".join(_flat(c) for c in x) + " }"
    return x


def layout(x, indent: int, width: int = 118) -> str:
    """`x` as text starting at column `indent` (the caller has written the indent): one line when it fits, else one child per
    line, scalars filled up to the width."""
    if not isinstance(x, Group):
        return x
    flat = _flat(x)
    if indent + len(flat) + 1 <= width:
        return flat
    pad = " " * (indent + 4)
    if all(len(_flat(c)) <= 40 and (not isinstance(c, Group) or all(not isinstance(g, Group) or len(g) <= 4 for g in c)) for c in x):
        lines, cur = [], ""
        for c in x:
            item = _flat(c) + ","
            if cur and len(pad) + len(cur) + 1 + len(item) > width:
                lines.append(cur)
                cur = item
            else:
                cur = (cur + " " + item) if cur else item
        lines.append(cur)
        return "{\n" + "\n".join(pad + line for line in lines) + "\n" + " " * indent + "}"
    return "{\n" + "\n".join(pad + layout(c, indent + 4, width) + "," for c in x) + "\n" + " " * indent + "}"


def render_value(node: Node, image: bytes, off: int, resolver, path: str = ""):
    """The initialiser of one object of `node` at image offset `off` (the retail image, address - BASE): a string for a
    scalar, a pointer or a char array, a Group for an aggregate."""
    if node.kind == "int":
        raw = image[off:off + node.size]
        value = int.from_bytes(raw, "little", signed=node.signed)
        if node.size == 4 and ADDRESS_RANGE[0] <= value & 0xFFFFFFFF < ADDRESS_RANGE[1]:
            raise ValueError(f"{path}: word {value & 0xFFFFFFFF:#x} looks like an address (type the member as a pointer)")
        return int_text(value, node.signed)
    if node.kind == "bits":
        raw = int.from_bytes(image[off:off + node.size], "little")
        value = (raw >> node.shift) & ((1 << node.width) - 1)
        if node.signed and value >= 1 << (node.width - 1):
            value -= 1 << node.width
        return str(value)
    if node.kind == "float":
        value = struct.unpack_from("<f", image, off)[0]
        if value != value or value in (float("inf"), float("-inf")):
            raise ValueError(f"{path}: non-finite float")
        return float_literal(value)
    if node.kind == "ptr":
        word = struct.unpack_from("<I", image, off)[0]
        return resolver(word, node.target) if word else "0"
    if node.kind == "array":
        elem = node.elem
        if elem.kind == "int" and elem.char and elem.size == 1:
            raw = image[off:off + node.count]
            cut = raw.find(b"\0")
            if cut >= 0 and not any(raw[cut:]) and cut > 0:
                return _string_text(raw[:cut])
            if cut == 0 and not any(raw):
                return '""'
        if _is_zero(image, off, node.size) and _leaves(node) > 4:
            return Group(["0"])
        return Group(render_value(elem, image, off + i * elem.size, resolver, f"{path}[{i}]") for i in range(node.count))
    if node.kind == "struct":
        if _is_zero(image, off, node.size) and _leaves(node) > 4:
            return Group(["0"])
        covered = [False] * node.size
        items = Group()
        for name, f, o in node.fields:
            for i in range(o, o + f.size):
                covered[i] = True
            items.append(render_value(f, image, off + o, resolver, f"{path}.{name}"))
        for i, c in enumerate(covered):
            if not c and image[off + i]:
                raise ValueError(f"{path}: non-zero padding byte at +{i:#x}")
        return items
    raise ValueError("cannot render " + node.kind)


def render_elements(image: bytes, addr: int, node: Node, count: int, resolver, cols: int = 0) -> str:
    """The brace-enclosed initialiser of `count` elements of `node` at `addr`, one row per line."""
    o = addr - BASE
    rows = [render_value(node, image, o + i * node.size, resolver, f"[{i}]") for i in range(count)]
    if node.kind in ("int", "float"):
        return layout(Group(rows), 0, 118)
    return "{\n" + "\n".join("    " + layout(r, 4) + "," for r in rows) + "\n}"


def value_text(node: Node, image: bytes, off: int, resolver) -> str:
    """One object's initialiser as text (a single struct or scalar definition)."""
    return layout(render_value(node, image, off, resolver), 0)


def default_resolver(image: bytes, pointers: dict, functions: dict):
    """A resolver that knows: the plan's `pointers` ({addr hex: C expression}), strings in .rodata for char pointees and
    registered function names for addresses in the code segment. Anything else is refused."""
    import lit_inline

    def resolve(addr: int, target: str) -> str:
        key = "%08x" % addr
        if key in pointers:
            return pointers[key]
        if re.fullmatch(r"(?:const\s+)?(?:unsigned\s+)?char", target.strip()) and (0x5A0000 <= addr < 0x700000 or 0x7C0000 <= addr < 0x7D0000):
            raw = image[addr - BASE:addr - BASE + 256]
            cut = raw.find(b"\0")
            if cut >= 0:
                return _string_text(raw[:cut])
        if BASE <= addr < 0x5A0000 and addr in functions:
            return functions[addr]
        raise ValueError(f"pointer {addr:#010x}: no symbol (add it to the plan's pointers)")
    return resolve

#!/usr/bin/env python3
"""Binding sweeps of the nanobind bindings (fix plan 2 §9; Phase 10 findings
112, 113, 114 and 169).

Usage: check_binding_sweeps.py [--root SRC] [--accepted FILE] [--all]

Two sweeps over the hand-written bindings (lib/**/*_nb.cc), reading the C++
headers (lib/**/*.h) for the declarations:

getter
    A property getter (def_prop_ro, def_prop_rw, def_rw) that returns a
    const reference to a bound class that the rules library does not copy.
    nanobind's default policy for a getter is reference_internal, a view of
    the member: a value read before a set changes with it, and an in-place
    operator writes into the object past its setter (finding 112). The rules
    library (cxx_python_rules_nb.h, copy_const_ref_v) copies a const
    reference to a bound GenericObject class that can be copied, and
    blitz_array.h makes a const reference to an array a read only view; what
    is left is a const reference to another bound class (not a
    GenericObject, e.g. boost::math::quaternion) with no explicit
    rv_policy::copy, or to a type this script can't place.

outarg
    A function bound directly (&Class::f, nb::overload_cast<...>(&Class::f),
    nb::init<...>) or a binding lambda, with a non-const reference parameter
    of a type a caster converts (numbers, strings, std containers,
    shared_ptr, blitz::Array). Python can't receive what C++ writes to such
    an argument: a number or a shared_ptr is converted into a temporary, and
    a blitz::Array that C++ resizes is no longer the caller's array
    (findings 113 and 114). Return the results from a lambda instead.

The script reads the source text with regular expressions, not a C++
parser: it finds a getter's or function's declaration in the class's header
or the headers of its bases, by name. Each line it prints that isn't in the
accepted file (script/check_binding_sweeps_accepted.txt: lines as printed,
with a "#" comment after them allowed) is a finding, and the exit status is
1 if there is any. --all prints the accepted lines too, marked.
"""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

# ---------------------------------------------------------------------------
# Text helpers
# ---------------------------------------------------------------------------


def strip_comments(text: str) -> str:
    """Remove // and /* */ comments and the contents of string literals
    (kept as "")."""
    out = []
    i = 0
    n = len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
            out.append(" ")
        elif c == '"':
            j = i + 1
            while j < n and text[j] != '"':
                j += 2 if text[j] == "\\" else 1
            out.append(text[i : j + 1])  # keep strings, the names are in them
            i = j + 1
        elif c == "'":
            j = i + 1
            while j < n and text[j] != "'":
                j += 2 if text[j] == "\\" else 1
            out.append("' '")
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


_OPEN = {"(": ")", "[": "]", "{": "}", "<": ">"}


def match_close(text: str, i: int) -> int:
    """Index of the bracket closing text[i] ((, [ or {), counting only that
    kind and the other round/square/curly brackets."""
    stack = [text[i]]
    j = i + 1
    while j < len(text) and stack:
        c = text[j]
        if c in "([{":
            stack.append(c)
        elif c in ")]}":
            stack.pop()
        j += 1
    return j - 1


def split_top(text: str, sep: str = ",") -> list[str]:
    """Split at sep outside brackets (including <>)."""
    res = []
    depth = 0
    cur = []
    for c in text:
        if c in "([{<":
            depth += 1
        elif c in ")]}>":
            depth -= 1
        if c == sep and depth == 0:
            res.append("".join(cur))
            cur = []
        else:
            cur.append(c)
    if "".join(cur).strip():
        res.append("".join(cur))
    return [r.strip() for r in res]


def norm_type(t: str) -> str:
    t = re.sub(r"\s+", " ", t).strip()
    t = re.sub(r"\s*([<>,&*:])\s*", r"\1", t)
    return t.replace(",", ", ")


def base_name(t: str) -> str:
    """The class name of a type: no namespace, cv, reference or template
    arguments."""
    t = norm_type(t)
    t = re.sub(r"\b(const|volatile|typename|struct|class)\b", "", t)
    t = t.replace("&", "").replace("*", "").strip()
    t = re.sub(r"<.*>", "", t)
    return t.split("::")[-1].strip()


# ---------------------------------------------------------------------------
# The class index, from the headers
# ---------------------------------------------------------------------------


@dataclass
class CxxClass:
    name: str
    file: Path
    bases: list[str]
    body: str
    abstract: bool = False


_ENUM_RE = re.compile(r"\benum\s+(?:class\s+|struct\s+)?(\w+)\s*(?::[^{;]*)?\{")

_CLASS_RE = re.compile(
    r"\b(?:class|struct)\s+(?:\[\[[^\]]*\]\]\s*)?(\w+)\s*(?:final\s*)?(:[^;{()]*)?\{"
)


ENUMS: set[str] = set()


def index_classes(files: list[Path]) -> dict[str, list[CxxClass]]:
    res: dict[str, list[CxxClass]] = {}
    for f in files:
        text = strip_comments(f.read_text(errors="replace"))
        ENUMS.update(m.group(1) for m in _ENUM_RE.finditer(text))
        for m in _CLASS_RE.finditer(text):
            name = m.group(1)
            bases = []
            if m.group(2):
                for b in split_top(m.group(2)[1:]):
                    b = re.sub(r"\b(public|private|protected|virtual)\b", "", b)
                    if b.strip():
                        bases.append(base_name(b))
            ob = m.end() - 1
            body = text[ob + 1 : match_close(text, ob)]
            c = CxxClass(name, f, bases, body)
            c.abstract = (
                re.search(r"\)\s*(const\s*)?(override\s*)?=\s*0\s*;", body) is not None
            )
            res.setdefault(name, []).append(c)
    return res


def derives_from(
    classes: dict[str, list[CxxClass]],
    name: str,
    target: str,
    seen: set[str] | None = None,
) -> bool:
    if name == target:
        return True
    seen = seen or set()
    if name in seen:
        return False
    seen.add(name)
    for c in classes.get(name, []):
        for b in c.bases:
            if derives_from(classes, b, target, seen):
                return True
    return False


@dataclass
class Decl:
    ret: str
    params: list[str]
    const: bool
    cls: str


_SKIP_WORDS = r"\b(virtual|static|inline|explicit|constexpr|friend|override|final)\b"


def find_decls(
    classes: dict[str, list[CxxClass]],
    cls: str,
    name: str,
    seen: set[str] | None = None,
) -> list[Decl]:
    """Declarations of member function (or data member) name in cls,
    else in its bases (the nearest that has one)."""
    seen = seen or set()
    if cls in seen:
        return []
    seen.add(cls)
    res: list[Decl] = []
    for c in classes.get(cls, []):
        body = c.body
        for m in re.finditer(
            r"(?<![\w~.>:])" + re.escape(name) + r"\s*(\(|;|\{|=)", body
        ):
            # The start of the declaration: after the previous ; { } or
            # access specifier
            k = m.start()
            j = k - 1
            depth = 0
            while j >= 0:
                ch = body[j]
                if ch in ")]>":
                    depth += 1
                elif ch in "([<":
                    depth -= 1
                elif depth == 0 and ch in ";{}":
                    break
                j -= 1
            head = body[j + 1 : k]
            head = re.sub(r"\b(public|private|protected)\s*:", "", head)
            head = re.sub(r"\[\[[^\]]*\]\]", "", head)
            head = re.sub(r"template\s*<[^{};]*>", "", head)
            head = re.sub(_SKIP_WORDS, "", head).strip()
            if not head or head.endswith((".", "->", "return", "=", "(", ",")):
                continue
            if re.search(r"\b(return|if|while|for|throw|new|delete)\b", head):
                continue
            if "(" in head or ")" in head:
                continue  # a constructor's initializer list, a call
            if m.group(1) == "(":
                close = match_close(body, m.end() - 1)
                plist = split_top(body[m.end() : close])
                after = body[close + 1 : close + 40]
                const = re.match(r"\s*const\b", after) is not None
                res.append(Decl(norm_type(head), plist, const, cls))
            else:
                # A data member: "T name;" or "T name = ...;" or "T name{...};"
                res.append(Decl(norm_type(head), [], False, cls))
    if res:
        return res
    for c in classes.get(cls, []):
        for b in c.bases:
            r = find_decls(classes, b, name, seen)
            if r:
                return r
    return []


# ---------------------------------------------------------------------------
# The bindings
# ---------------------------------------------------------------------------

_CLASS_STMT = re.compile(r"\bnb::class_\s*<")
_BIND = re.compile(
    r"\b(\w+)\s*\.\s*(def_prop_ro|def_prop_rw|def_rw|def_static|def)\s*\("
)

_CAST_TEMPLATES = (
    "vector",
    "set",
    "map",
    "list",
    "deque",
    "optional",
    "array",
    "shared_ptr",
    "Array",
    "TinyVector",
    "complex",
    "pair",
    "tuple",
    "unordered_map",
    "unordered_set",
    "basic_string",
    "string_view",
)
_NUMBER = re.compile(
    r"^(unsigned |signed )?(bool|char|short|int|long|long long|float|double|"
    r"size_t|std::size_t|ssize_t|int\d+_t|uint\d+_t|std::int\d+_t|std::uint\d+_t)$"
)


def is_cast_type(t: str) -> bool:
    """A type a nanobind caster converts (by value), not a bound class."""
    t = norm_type(t)
    t = re.sub(r"\b(const|volatile)\b", "", t).replace("&", "").strip()
    t = re.sub(r"\s+", " ", t)
    if _NUMBER.match(t) or t in ("std::string", "string"):
        return True
    m = re.match(r"^(?:(?:std|boost|blitz)::)?(\w+)\s*<", t)
    return bool(m and m.group(1) in _CAST_TEMPLATES)


@dataclass
class Binding:
    file: Path
    cls: str  # C++ class (base name)
    method: str  # def, def_prop_ro, ...
    pyname: str
    args: list[str]
    line: int


def class_regions(text: str) -> list[tuple[int, int, str]]:
    """(start, end, C++ class base name) of each nb::class_ statement's
    bindings."""
    starts = []
    for m in _CLASS_STMT.finditer(text):
        lt = m.end() - 1
        # template arguments up to the matching >
        depth = 0
        j = lt
        while j < len(text):
            if text[j] == "<":
                depth += 1
            elif text[j] == ">":
                depth -= 1
                if depth == 0:
                    break
            j += 1
        targs = split_top(text[lt + 1 : j])
        starts.append((m.start(), base_name(targs[0]) if targs else "?"))
    res = []
    for i, (s, c) in enumerate(starts):
        e = starts[i + 1][0] if i + 1 < len(starts) else len(text)
        res.append((s, e, c))
    return res


def bindings(f: Path) -> list[Binding]:
    text = strip_comments(f.read_text(errors="replace"))
    res = []
    for s, e, cls in class_regions(text):
        for m in _BIND.finditer(text, s, e):
            if m.group(1) == "m":
                continue
            op = m.end() - 1
            close = match_close(text, op)
            args = split_top(text[op + 1 : close])
            if not args:
                continue
            pyname = args[0].strip('"') if args[0].startswith('"') else args[0]
            res.append(
                Binding(
                    f, cls, m.group(2), pyname, args, text.count("\n", 0, m.start()) + 1
                )
            )
    return res


_MEMBER_PTR = re.compile(r"&\s*([\w:<>, ]+?)::(\w+)\s*$")


def member_target(expr: str) -> tuple[str, str, list[str] | None, bool] | None:
    """(class, name, overload_cast argument types or None, const_) of a
    member function pointer expression."""
    expr = expr.strip()
    m = re.match(r"^nb::overload_cast\s*<(.*?)>\s*\((.*)\)$", expr, re.DOTALL)
    if m:
        targs = split_top(m.group(1))
        inner = split_top(m.group(2))
        const = any(x.strip() == "nb::const_" for x in inner[1:])
        mm = _MEMBER_PTR.search(inner[0])
        if mm:
            return base_name(mm.group(1)), mm.group(2), targs, const
        return None
    mm = _MEMBER_PTR.match(expr)
    if mm:
        return base_name(mm.group(1)), mm.group(2), None, False
    return None


def lambda_parts(expr: str) -> tuple[list[str], str | None] | None:
    """(parameters, trailing return type or None) of a lambda expression."""
    expr = expr.strip()
    if not expr.startswith("["):
        return None
    j = match_close(expr, 0)
    rest = expr[j + 1 :].lstrip()
    if not rest.startswith("("):
        return [], None
    c = match_close(rest, 0)
    params = split_top(rest[1:c])
    after = rest[c + 1 :]
    m = re.match(r"\s*(?:mutable\s*)?(?:noexcept\s*)?->\s*([^{]+)\{", after)
    return params, (norm_type(m.group(1)) if m else None)


def param_type(p: str) -> str:
    p = re.sub(r"=.*$", "", p).strip()
    m = re.match(r"^(.*?[&*>\s])\s*(\w+)$", p)
    return norm_type(m.group(1) if m else p)


def nonconst_ref(t: str) -> bool:
    t = norm_type(t)
    return t.endswith("&") and not t.endswith("&&") and not re.search(r"\bconst\b", t)


# ---------------------------------------------------------------------------
# The sweeps
# ---------------------------------------------------------------------------


@dataclass
class Ctx:
    classes: dict[str, list[CxxClass]]
    bound: set[str] = field(default_factory=set)
    verbose: bool = False

    rules_copy: bool = True

    def copied_by_rules(self, cls: str) -> bool:
        cs = self.classes.get(cls, [])
        return (
            self.rules_copy
            and cls in self.bound
            and derives_from(self.classes, cls, "GenericObject")
            and not any(c.abstract for c in cs)
        )


def rel(f: Path, root: Path) -> str:
    try:
        return str(f.relative_to(root))
    except ValueError:
        return str(f)


def getter_type(ctx: Ctx, b: Binding) -> str | None:
    if b.method == "def_rw":
        mt = member_target(b.args[1])
        if not mt:
            return None
        d = find_decls(ctx.classes, mt[0], mt[1])
        return ("const " + d[0].ret + "&") if d else None
    g = b.args[1]
    lp = lambda_parts(g)
    if lp is not None:
        return lp[1]  # None: returns by value
    mt = member_target(g)
    if not mt:
        return None
    cls, name, targs, _ = mt
    decls = [
        d for d in find_decls(ctx.classes, cls, name) if d.params in ([], ["void"])
    ]
    if targs is not None:
        decls = [d for d in decls if d.const] or decls
    if not decls:
        return "?"
    return decls[0].ret


def sweep_getter(ctx: Ctx, b: Binding, root: Path) -> list[str]:
    if b.method not in ("def_prop_ro", "def_prop_rw", "def_rw") or len(b.args) < 2:
        return []
    if any("rv_policy::copy" in a or "rv_policy::move" in a for a in b.args[2:]):
        return []
    t = getter_type(ctx, b)
    if t is None:
        return []
    where = f"{rel(b.file, root)}: {b.cls}.{b.pyname}"
    if t == "?":
        # The declaration wasn't found (a macro, a template base): not judged
        if ctx.verbose:
            print(f"(declaration not found: {where})")
        return []
    if not (t.endswith("&") and re.search(r"\bconst\b", t)):
        return []
    if is_cast_type(t):
        return []  # copied by its caster, or a read only array view
    cls = base_name(t)
    if cls in ENUMS:
        return []  # an enum is copied
    if ctx.copied_by_rules(cls):
        if ctx.verbose:
            print(f"(copied by the rules: {where} returns {t})")
        return []
    if cls in ctx.bound:
        if any(c.abstract for c in ctx.classes.get(cls, [])):
            return []  # an object, not a value: a view is right
        why = (
            "not a GenericObject"
            if ctx.rules_copy
            else "this rules library copies none"
        )
        return [
            f"getter {where} returns {t}, a bound class the rules don't copy ({why})"
        ]
    return [f"getter {where} returns {t}, a type this script can't place"]


def sweep_outarg(ctx: Ctx, b: Binding, root: Path) -> list[str]:
    if b.method not in ("def", "def_static"):
        return []
    where = f"{rel(b.file, root)}: {b.cls}.{b.pyname}"
    res = []
    for a in b.args[:2]:
        params: list[str] = []
        if a.startswith("nb::init<"):
            params = split_top(a[len("nb::init<") : a.rfind(">")])
        else:
            lp = lambda_parts(a)
            if lp is not None:
                params = [param_type(p) for p in lp[0]]
                # Not self (the class, or the nb::handle of pickling)
                if (
                    params
                    and b.method == "def"
                    and (base_name(params[0]) == b.cls or "nb::handle" in params[0])
                ):
                    params = params[1:]
            else:
                mt = member_target(a)
                if mt:
                    cls, name, targs, _ = mt
                    if targs is not None:
                        params = targs
                    else:
                        ds = [
                            d
                            for d in find_decls(ctx.classes, cls, name)
                            if d.params is not None
                        ]
                        if len(ds) >= 1:
                            params = [param_type(p) for p in ds[0].params]
        for p in params:
            if nonconst_ref(p) and is_cast_type(p):
                res.append(
                    f"outarg {where} has the non-const reference parameter {norm_type(p)}"
                )
    return res


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--root", type=Path, default=Path(__file__).resolve().parent.parent)
    ap.add_argument("--accepted", type=Path, default=None)
    ap.add_argument("--all", action="store_true")
    ap.add_argument(
        "--verbose",
        action="store_true",
        help="also list the const& getters the rules library copies",
    )
    args = ap.parse_args()
    root = args.root.resolve()
    acc_file = args.accepted or root / "script" / "check_binding_sweeps_accepted.txt"
    accepted = set()
    if acc_file.exists():
        for ln in acc_file.read_text().splitlines():
            ln = ln.split("  #")[0].rstrip()
            if ln and not ln.startswith("#"):
                accepted.add(ln)
    headers = sorted((root / "lib").rglob("*.h")) + sorted(
        (root / "cxx_python_rules" / "lib").rglob("*.h")
    )
    ctx = Ctx(index_classes(headers), verbose=args.verbose)
    # A rules library without the copy of a const reference (before
    # finding 112's fix): every const& getter of a bound class is a view
    rules = root / "cxx_python_rules" / "nanobind" / "cxx_python_rules_nb.h"
    ctx.rules_copy = rules.exists() and "copy_const_ref_v" in rules.read_text()
    nbfiles = sorted((root / "lib").rglob("*_nb.cc"))
    allb = []
    for f in nbfiles:
        bs = bindings(f)
        allb.extend(bs)
        ctx.bound.update(b.cls for b in bs)
        text = strip_comments(f.read_text(errors="replace"))
        for _, _, c in class_regions(text):
            ctx.bound.add(c)
    lines = []
    for b in allb:
        lines.extend(sweep_getter(ctx, b, root))
        lines.extend(sweep_outarg(ctx, b, root))
    lines = sorted(set(lines))
    found = 0
    for ln in lines:
        if ln in accepted:
            if args.all:
                print("accepted: " + ln)
            continue
        print(ln)
        found += 1
    stale = accepted - set(lines)
    for ln in sorted(stale):
        print(
            f"(accepted line no longer reported, remove it from {rel(acc_file, root)}): {ln}"
        )
    print(
        f"{len(lines)} reported, {len(lines) - found} accepted, {found} new"
        + (f", {len(stale)} stale accepted" if stale else "")
    )
    return 1 if found or stale else 0


if __name__ == "__main__":
    sys.exit(main())

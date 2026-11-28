"""Step F3: the data members of each serializable class against its
serialize function.

Usage: python serialize_members.py [LIBDIR]

For every class in a header that has GEOCAL_SERIALIZABLE, the data members
declared in the class body are looked for in the bodies of the class's
serialize, save and load functions (in the .cc file of the same name, or the
header). A member named in none of them is printed: it is either not saved
(the object differs after a pickle), set again in load from the others, or a
cache. Each line is a candidate to read, not a finding. Members marked
mutable are listed apart.
"""

import os
import re
import sys

LIB = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../lib")
MEMBER = re.compile(
    r"^\s+(?P<mut>mutable\s+)?(?:static\s+)?(?:const\s+)?[\w:]+(?:<[^;()]*>)?(?:\s*[\*&])?\s+(?P<names>\w+(?:\s*(?:=[^;,]*|\{[^;]*\}))?(?:\s*,\s*\w+(?:\s*=[^;,]*)?)*)\s*;"
)
SKIP = re.compile(r"^\s*(return|using|typedef|friend|delete|throw|case|goto|namespace|public|private|protected)\b|^\s*//")


def class_bodies(text):
    """(name, body) of each class or struct with a body."""
    for m in re.finditer(r"^(?:template\s*<[^>]*>\s*)?(?:class|struct)\s+(\w+)[^;{]*\{", text, re.M):
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        yield m.group(1), text[m.end() : i]


def top_level(body):
    """The lines of a class body outside any function body."""
    out, depth = [], 0
    for ln in body.splitlines():
        if depth == 0:
            out.append(ln)
        depth += ln.count("{") - ln.count("}")
    return out


def members(body):
    r = []
    for ln in top_level(body):
        if SKIP.match(ln) or "(" in ln.split("=")[0].split("{")[0]:
            continue
        m = MEMBER.match(ln)
        if m and "static" not in ln.split(m.group("names"))[0]:
            for n in re.split(r"\s*,\s*", re.sub(r"\s*(=[^,]*|\{[^}]*\})", "", m.group("names"))):
                # A capitalized name is an argument with a default, on a line
                # of its own in a declaration, or an enum type; not a member.
                if re.fullmatch(r"[a-z]\w*", n) and n != "operator":
                    r.append((n, bool(m.group("mut"))))
    return r


def func_bodies(text, cls):
    """The text of Class::serialize, save and load (templates included)."""
    out = []
    for m in re.finditer(r"\b" + re.escape(cls) + r"(?:<[^>]*>)?::(serialize|save|load)\s*\([^)]*\)[^;{]*\{", text):
        depth, i = 1, m.end()
        while i < len(text) and depth:
            depth += {"{": 1, "}": -1}.get(text[i], 0)
            i += 1
        out.append(text[m.end() : i])
    return "\n".join(out)


n_class = n_member = 0
for root, _, files in sorted(os.walk(LIB)):
    for f in sorted(files):
        if not f.endswith(".h"):
            continue
        with open(os.path.join(root, f), errors="replace") as fh:
            h = fh.read()
        if "GEOCAL_SERIALIZABLE" not in h:
            continue
        cc = os.path.join(root, f[:-2] + ".cc")
        src = h
        if os.path.exists(cc):
            with open(cc, errors="replace") as fh:
                src += fh.read()
        for cls, body in class_bodies(h):
            if "GEOCAL_SERIALIZABLE" not in body:
                continue
            fb = func_bodies(src, cls)
            # serialize written inline in the class body
            for m in re.finditer(r"\b(serialize|save|load)\s*\([^)]*\)[^;{]*\{", body):
                depth, i = 1, m.end()
                while i < len(body) and depth:
                    depth += {"{": 1, "}": -1}.get(body[i], 0)
                    i += 1
                fb += body[m.end() : i]
            mem = members(body)
            n_class += 1
            n_member += len(mem)
            if not fb.strip():
                if mem:
                    print(f"{os.path.relpath(os.path.join(root, f), LIB)}: {cls}: no serialize body found; members {[n for n, _ in mem]}")
                continue
            for n, mut in mem:
                base = n.rstrip("_")
                if not re.search(r"\b(" + re.escape(n) + "|" + re.escape(base) + r")\b", fb):
                    print(f"{os.path.relpath(os.path.join(root, f), LIB)}: {cls}: {n}{' (mutable)' if mut else ''}")
print(f"\n{n_class} classes, {n_member} members")

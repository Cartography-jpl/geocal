#! /usr/bin/env python
"""Compare the C++ headers, the 2.0 bindings and the 1.28 bindings (plan step F6).

Usage: api_compare.py DOXYGEN_XML_DIR > report.txt
Needs $BH_WORK/api_2.0.json and api_1.28.json from api_dump.py. The XML is
doxygen's output for the headers of lib/ (the build makes and removes it;
make it again with the configuration cxx_python_rules/nanobind/doxygen_nanobind.cfg).

Sections of the report:
  A  a default value in 2.0 that differs from 1.28's, or is gone
  B  an argument name in 2.0 that differs from 1.28's (keyword callers break)
  C  a 1.28 method or overload (by number of arguments) 2.0 doesn't have
  D  a property in one version that is a method in the other
  E  a public C++ function that has no binding of that name
  F  a C++ function with more overloads than the binding has signatures
  G  a default value in the header that differs from the binding's
  H  an argument that has a default in C++ and none in the binding
Each line is a candidate to read, not a finding: many are intended changes.
"""

from __future__ import annotations

import collections
import json
import os
import re
import sys
import xml.etree.ElementTree as ET

WORK = os.environ.get("BH_WORK") or os.path.join(
    os.path.dirname(
        os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    ),
    "geocal-build",
    "bug_hunt",
)
# C++ members that are not meant to be python methods of the same name.
NOT_BOUND_BY_NAME = {"print", "print_to_string", "serialize", "save", "load", "desc"}


def load(version: str) -> dict:
    with open(os.path.join(WORK, f"api_{version}.json")) as fh:
        return json.load(fh)


def norm_default(d: str | None) -> str | None:
    """A default value in a form that compares across C++, SWIG and nanobind."""
    if d is None:
        return None
    d = d.strip()
    if re.fullmatch(r"(std::)?shared_ptr\s*<.*>\s*\(\s*\)", d):
        return "none"
    if d in ('""', "''", "std::string()"):
        return ""
    d = d.strip("'\"")
    d = d.split("::")[-1].split(".")[-1] if re.fullmatch(r"[A-Za-z_][\w:.]*", d) else d
    low = d.lower()
    if low in ("true", "false"):
        return low
    if low in ("none", "null", "nullptr", "0l"):
        return {"0l": "0"}.get(low, "none")
    if re.fullmatch(r"std::shared_ptr<.*>\(\)|.*_ptr<.*>\(\)", d):
        return "none"
    try:
        return repr(float(d.rstrip("fFlL")))
    except ValueError:
        return d.replace(" ", "")


def names(sig: list) -> list[str]:
    return [a[0] for a in sig]


def section(title: str, rows: list[str]) -> None:
    print(f"\n== {title}: {len(rows)}")
    for r in rows:
        print("  " + r)


def cxx_classes(xmldir: str) -> dict:
    """{class name: {function name: [[(type, name, default), ...], ...]}} of the
    public functions each class declares itself (constructors under __init__)."""
    res: dict = {}
    index = ET.parse(os.path.join(xmldir, "index.xml"))
    for comp in index.getroot().findall("compound"):
        if comp.get("kind") not in ("class", "struct"):
            continue
        full = comp.findtext("name") or ""
        if not full.startswith("GeoCal::") or "<" in full or full.count("::") != 1:
            continue
        cname = full.split("::")[1]
        refid = comp.get("refid")
        tree = ET.parse(os.path.join(xmldir, f"{refid}.xml"))
        funcs: dict = collections.defaultdict(list)
        for sec in tree.iter("sectiondef"):
            if not (sec.get("kind") or "").startswith("public"):
                continue
            for m in sec.findall("memberdef"):
                # With INLINE_INHERITED_MEMB an inherited member keeps its base's id.
                if m.get("kind") != "function" or not (m.get("id") or "").startswith(
                    refid + "_"
                ):
                    continue
                name = m.findtext("name") or ""
                if name.startswith(("operator", "~")):
                    continue
                params = []
                for p in m.findall("param"):
                    t = (
                        "".join(p.find("type").itertext())
                        if p.find("type") is not None
                        else ""
                    )
                    dv = p.find("defval")
                    dflt = "".join(dv.itertext()).strip() if dv is not None else None
                    params.append((t.strip(), p.findtext("declname") or "", dflt))
                if name == cname:
                    if (
                        len(params) == 1
                        and cname in params[0][0]
                        and "&" in params[0][0]
                    ):
                        continue  # copy constructor
                    name = "__init__"
                if params not in funcs[name]:
                    funcs[name].append(params)
        res[cname] = dict(funcs)
    return res


def main() -> None:
    new, old = load("2.0"), load("1.28")
    a_rows, b_rows, c_rows, d_rows = [], [], [], []
    for cname in sorted(set(new) & set(old)):
        nm, om = new[cname]["members"], old[cname]["members"]
        for name in sorted(om):
            o = om[name]
            if name not in nm:
                # Names only: Phase 6's API snapshot already compared them.
                continue
            n = nm[name]
            kinds = {o["kind"], n["kind"]}
            if "property" in kinds and kinds & {"method", "static"}:
                d_rows.append(f"{cname}.{name}: 1.28 {o['kind']}, 2.0 {n['kind']}")
                continue
            if not o.get("sigs") or not n.get("sigs"):
                continue
            by_arity = collections.defaultdict(list)
            for s in n["sigs"]:
                by_arity[len(s)].append(s)
            # 2.0 signatures also match with trailing defaults left out.
            for osig in o["sigs"]:
                cands = by_arity.get(len(osig), [])
                if not cands:
                    longer = [
                        s
                        for s in n["sigs"]
                        if len(s) > len(osig)
                        and all(a[2] is not None for a in s[len(osig) :])
                    ]
                    if not longer:
                        c_rows.append(
                            f"{cname}.{name}({', '.join(names(osig))}): no 2.0 signature with {len(osig)} arguments"
                        )
                    continue
                same = [s for s in cands if names(s) == names(osig)]
                if not same:
                    close = min(
                        cands,
                        key=lambda s: sum(
                            x != y for x, y in zip(names(s), names(osig))
                        ),
                    )
                    diff = [
                        f"{x}->{y}" for x, y in zip(names(osig), names(close)) if x != y
                    ]
                    b_rows.append(f"{cname}.{name}: {', '.join(diff)}")
                    same = [close]
                for (an, _, od), (_, _, nd) in zip(osig, same[0]):
                    if norm_default(od) != norm_default(nd):
                        a_rows.append(
                            f"{cname}.{name}: {an} default 1.28 {od!r}, 2.0 {nd!r}"
                        )
    section("A. default value changed between 1.28 and 2.0", sorted(set(a_rows)))
    section("B. argument name changed between 1.28 and 2.0", sorted(set(b_rows)))
    section(
        "C. 1.28 overload with no 2.0 signature of that length", sorted(set(c_rows))
    )
    section("D. property in one version, method in the other", sorted(set(d_rows)))

    if len(sys.argv) < 2:
        return
    cxx = cxx_classes(sys.argv[1])
    e_rows, f_rows, g_rows, h_rows = [], [], [], []
    for cname in sorted(set(cxx) & set(new)):
        members = new[cname]["members"]
        for name, overloads in sorted(cxx[cname].items()):
            if name in NOT_BOUND_BY_NAME:
                continue
            if name not in members:
                e_rows.append(
                    f"{cname}.{name}({'; '.join(', '.join(p[0] for p in o) for o in overloads)})"
                )
                continue
            m = members[name]
            if m["kind"] == "property":
                continue
            sigs = m.get("sigs") or []
            # A C++ overload is covered if some signature takes that many
            # arguments, counting ones a default can stand in for.
            for o in overloads:
                need = [p for p in o]
                ok = any(
                    len(s) == len(need)
                    or (
                        len(s) > len(need)
                        and all(a[2] is not None for a in s[len(need) :])
                    )
                    for s in sigs
                )
                if not ok and sigs:
                    f_rows.append(
                        f"{cname}.{name}({', '.join(p[0] for p in o)}): no binding signature with {len(need)} arguments (binding has {sorted({len(s) for s in sigs})})"
                    )
            if len(sigs) < len(overloads):
                kinds = collections.Counter(len(o) for o in overloads)
                for n_arg, k in kinds.items():
                    have = sum(1 for s in sigs if len(s) == n_arg)
                    if have and have < k:
                        types = [
                            ", ".join(p[0] for p in o)
                            for o in overloads
                            if len(o) == n_arg
                        ]
                        f_rows.append(
                            f"{cname}.{name}: {k} C++ overloads with {n_arg} arguments, {have} bound: ({') | ('.join(types)})"
                        )
            for o in overloads:
                cands = [s for s in sigs if len(s) == len(o)]
                if not cands:
                    continue
                s = max(
                    cands,
                    key=lambda s: sum(
                        x[0].lower() == y[1].lower() for x, y in zip(s, o)
                    ),
                )
                for (an, _, bd), (_, _, cd) in zip(s, o):
                    if (
                        cd is not None
                        and bd is not None
                        and norm_default(cd) != norm_default(bd)
                    ):
                        g_rows.append(
                            f"{cname}.{name}: {an} default in the header {cd!r}, in the binding {bd!r}"
                        )
            # Every number of arguments C++ accepts (through its defaults)
            # should be accepted from python too.
            for o in overloads:
                required = sum(1 for p in o if p[2] is None)
                for k in range(required, len(o)):
                    ok = any(
                        len(s) == k
                        or (len(s) > k and all(a[2] is not None for a in s[k:]))
                        for s in sigs
                    )
                    if not ok and sigs:
                        h_rows.append(
                            f"{cname}.{name}: C++ can be called with {k} arguments ({o[k][1]} = {o[k][2]}), python can't"
                        )
                        break
    section("E. public C++ function with no binding of that name", sorted(set(e_rows)))
    section("F. more C++ overloads than binding signatures", sorted(set(f_rows)))
    section("G. default value differs between header and binding", sorted(set(g_rows)))
    section(
        "H. argument with a default in C++ that python must give", sorted(set(h_rows))
    )


if __name__ == "__main__":
    main()

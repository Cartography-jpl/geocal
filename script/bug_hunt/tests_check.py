"""Step F10: tests that check nothing, tests that can pass without running,
and the loosest tolerances.

Usage: python tests_check.py [REPO]

Prints four lists, each to be read:
  NOCHECK   a python test function with no assert, raises, approx or
            assert_* call (and no call to a helper whose name starts with
            "check" or "assert"); a C++ test case with no BOOST_ check.
  RETURN    a C++ test case with a bare "return;" (before the end): it
            counts as passed when it leaves early.
  SKIP      python tests skipped without a condition (pytest.mark.skip, or
            pytest.skip at the top of the test), and xfail marks.
  LOOSE     BOOST_CHECK_CLOSE with a tolerance (a percentage) of 1 or more,
            pytest.approx / assert_allclose with rel or abs of 1e-2 or more.
"""

import ast
import os
import re
import sys

REPO = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "../..")
REPO = os.path.abspath(REPO)
CHECK = re.compile(r"\bassert\b|raises|approx|assert_|\bcheck\w*\(|compare\w*\(|\bwarns\b|\bfail\(")
out = {"NOCHECK": [], "RETURN": [], "SKIP": [], "LOOSE": []}
ntest = {"py": 0, "cxx": 0}

for root, _, files in os.walk(os.path.join(REPO, "python/tests")):
    for f in sorted(files):
        if not f.endswith(".py"):
            continue
        p = os.path.join(root, f)
        with open(p, errors="replace") as fh:
            src = fh.read()
        rel = os.path.relpath(p, REPO)
        try:
            tree = ast.parse(src)
        except SyntaxError:
            continue
        lines = src.splitlines()
        for node in ast.walk(tree):
            if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)) and node.name.startswith("test"):
                ntest["py"] += 1
                body = "\n".join(lines[node.lineno - 1 : node.end_lineno])
                deco = "\n".join(lines[(node.decorator_list[0].lineno - 1 if node.decorator_list else node.lineno - 1) : node.lineno])
                if not CHECK.search(body):
                    out["NOCHECK"].append(f"{rel}:{node.lineno} {node.name} ({node.end_lineno - node.lineno} lines)")
                if re.search(r"mark\.skip\b(?!if)", deco) or re.search(r"mark\.xfail", deco):
                    out["SKIP"].append(f"{rel}:{node.lineno} {node.name}: {deco.strip().splitlines()[0][:110]}")
                first = [s for s in node.body if not (isinstance(s, ast.Expr) and isinstance(s.value, ast.Constant))][:1]
                if first and "pytest.skip(" in ast.get_source_segment(src, first[0]) and not isinstance(first[0], ast.If):
                    out["SKIP"].append(f"{rel}:{node.lineno} {node.name}: skips at once")
        for i, ln in enumerate(lines, 1):
            m = re.search(r"(?:rel|abs|rtol|atol|rel_tol|abs_tol)\s*=\s*([0-9.eE+-]+)", ln)
            if m and ("approx" in ln or "allclose" in ln or "isclose" in ln):
                try:
                    if float(m.group(1)) >= 1e-2:
                        out["LOOSE"].append((float(m.group(1)), f"{rel}:{i} {ln.strip()[:120]}"))
                except ValueError:
                    pass

CASE = re.compile(r"BOOST_(?:AUTO|FIXTURE)_TEST_CASE\s*\(\s*(\w+)")
for root, _, files in os.walk(os.path.join(REPO, "lib")):
    for f in sorted(files):
        if not f.endswith("_test.cc"):
            continue
        p = os.path.join(root, f)
        with open(p, errors="replace") as fh:
            src = fh.read()
        rel = os.path.relpath(p, REPO)
        for m in CASE.finditer(src):
            i = src.find("{", m.end())
            depth, j = 1, i + 1
            while j < len(src) and depth:
                depth += {"{": 1, "}": -1}.get(src[j], 0)
                j += 1
            body = src[i:j]
            ntest["cxx"] += 1
            line = src.count("\n", 0, m.start()) + 1
            if not re.search(r"BOOST_(CHECK|REQUIRE|TEST|FAIL|ERROR|WARN)|check_\w+\(|compare\w*\(", body):
                out["NOCHECK"].append(f"{rel}:{line} {m.group(1)} ({body.count(chr(10))} lines)")
            r = re.search(r"^\s*return;\s*$", body, re.M)
            if r:
                before = body[: r.start()]
                cond = before.rstrip().splitlines()[-1].strip() if before.strip() else ""
                nchk = len(re.findall(r"BOOST_(CHECK|REQUIRE)", before))
                out["RETURN"].append(f"{rel}:{line} {m.group(1)}: return after {nchk} checks; {cond[:90]}")
        for k, ln in enumerate(src.splitlines(), 1):
            m = re.search(r"BOOST_(?:CHECK|REQUIRE)_CLOSE(?:_FRACTION)?\s*\(.*,\s*([0-9.eE+-]+)\s*\)\s*;", ln)
            if m:
                try:
                    v = float(m.group(1))
                    if v >= 1.0 and "FRACTION" not in ln or v >= 1e-2 and "FRACTION" in ln:
                        out["LOOSE"].append((v, f"{rel}:{k} {ln.strip()[:120]}"))
                except ValueError:
                    pass

print(f"{ntest['py']} python tests, {ntest['cxx']} C++ test cases")
for k in ("NOCHECK", "RETURN", "SKIP"):
    print(f"\n{k}: {len(out[k])}")
    for x in out[k]:
        print("  ", x)
print(f"\nLOOSE: {len(out['LOOSE'])}")
for v, x in sorted(out["LOOSE"], key=lambda t: -t[0]):
    print(f"   {v:g}  {x}")

"""Step F8: the usage text of each program of python/bin against its code.

Usage: python bin_usage.py [BINDIR]

For a program that uses docopt_simple: every option (--foo-bar) and
argument (<name>) of the usage text is looked for as args.foo_bar (or
"foo_bar" in args) in the code, and every args.NAME in the code is looked
for in the text. Printed: options the code never reads, and names the code
reads that the text doesn't have (docopt_simple raises AttributeError for
those, or returns nothing). Candidates to read, not findings.
"""

import os
import re
import sys

R = os.path.dirname(os.path.abspath(__file__))
B = sys.argv[1] if len(sys.argv) > 1 else os.path.join(R, "../../python/bin")
IGNORE = {"help", "version", "h", "v"}
nprog = 0
for p in sorted(os.listdir(B)):
    f = os.path.join(B, p)
    if not os.path.isfile(f):
        continue
    with open(f, errors="replace") as fh:
        src = fh.read()
    m = re.search(r"usage\s*=\s*(?:r|f)?('''|\"\"\")(.*?)\1", src, re.S)
    if not m or "docopt_simple" not in src:
        continue
    nprog += 1
    text = m.group(2)
    code = src[: m.start()] + src[m.end() :]
    opts = {o.replace("-", "_") for o in re.findall(r"(?<![\w-])--([a-zA-Z][\w-]*)", text)}
    args = {a.replace("-", "_") for a in re.findall(r"<([a-zA-Z][\w-]*)>", text)}
    used = set(re.findall(r"\bargs\.([a-zA-Z_]\w*)", code)) | set(re.findall(r"[\"'](\w+)[\"']\s+in\s+args\b", code)) | set(re.findall(r"getattr\(args,\s*[\"'](\w+)[\"']", code))
    never = sorted((opts | args) - used - IGNORE)
    unknown = sorted(used - opts - args - IGNORE - {"args", "pickle", "get"})
    # an argument handed on whole (args passed to a function) may be read there
    whole = bool(re.search(r"[(,]\s*args\s*[,)]", code))
    if never or unknown:
        print(f"{p}:{' (args is passed on whole)' if whole else ''}")
        if never:
            print("    in the usage text, never read:", " ".join(never))
        if unknown:
            print("    read by the code, not in the usage text:", " ".join(unknown))
print(f"{nprog} programs with docopt_simple")

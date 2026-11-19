"""Make the factory's index: which class can be had from which root object.

Usage (through py.sh, and through py128.sh for geocal 1.28):
    python factory_index.py           make $BH_WORK/factory_index_<version>.json
    python factory_index.py --one L   print the objects reachable from root L

Each root is walked in its own process, since reading a property of a real
object can crash; a root that crashes or takes too long is reported and its
objects left out. Then prints, per bound class, how many objects there are,
and lists the classes with none.
"""

import concurrent.futures
import json
import os
import shutil
import subprocess
import sys
import tempfile

DEPTH = 3
PER_CLASS = 8


def walk_one(label):
    import factory

    o = factory.root_object(label)
    seen = set()
    todo = [(o, [])]
    while todo:
        o, path = todo.pop(0)
        print(f"OBJ\t{type(o).__name__}\t{json.dumps(path)}", flush=True)
        if len(path) >= DEPTH:
            continue
        for n, v in factory.children(o):
            # One object per class and depth below a root is enough.
            key = (type(v).__name__, len(path) + 1)
            if key in seen:
                continue
            seen.add(key)
            todo.append((v, path + [n]))


def main():
    import factory

    here = os.path.dirname(os.path.abspath(__file__))
    found = {}
    bad = []

    def one(label):
        # Its own directory: a root may copy a file it writes to.
        d = tempfile.mkdtemp(prefix="fi_", dir=".")
        try:
            p = subprocess.run(
                [
                    sys.executable,
                    os.path.join(here, "factory_index.py"),
                    "--one",
                    label,
                ],
                capture_output=True,
                text=True,
                timeout=180,
                check=False,
                cwd=d,
            )
            rc, out = p.returncode, p.stdout
        except subprocess.TimeoutExpired as e:
            rc, out = (
                "timeout",
                (e.stdout or b"").decode(errors="replace")
                if isinstance(e.stdout, bytes)
                else (e.stdout or ""),
            )
        shutil.rmtree(d, ignore_errors=True)
        return (
            label,
            rc,
            [l.split("\t") for l in out.splitlines() if l.startswith("OBJ\t")],
        )

    labels = [r[0] for r in factory.roots()]
    with concurrent.futures.ThreadPoolExecutor(
        int(os.environ.get("BH_JOBS", "6"))
    ) as ex:
        results = list(ex.map(one, labels))
    for label, rc, lines in results:
        if rc != 0:
            bad.append((label, rc, len(lines)))
        for _, cname, path in lines:
            found.setdefault(cname, []).append([label, json.loads(path)])
    for cname, lst in found.items():
        # Shallow first, and a root named for the class before the others.
        lst.sort(key=lambda e, cname=cname: (len(e[1]), cname not in e[0], e[0]))
        del lst[PER_CLASS:]
    os.makedirs(os.path.dirname(factory.INDEX), exist_ok=True)
    with open(factory.INDEX, "w") as fh:
        json.dump(found, fh, indent=1, sort_keys=True)
    classes = factory.bound_classes()
    none = []
    for n in sorted(classes):
        k = len(found.get(n, []))
        if k == 0:
            try:
                classes[n]()
                print(f"{n:<45} default constructor only")
            except factory.BaseExc:
                none.append(n)
                print(f"{n:<45} NONE")
        else:
            print(f"{n:<45} {k}")
    with_object = sum(1 for n in classes if found.get(n))
    print(
        f"\nversion {factory.VERSION}: {len(classes)} classes, {with_object} with an object"
        f" from the factory, {len(none)} with none at all"
    )
    if factory.TABLE_ERROR:
        print("TEST TABLE NOT USED: " + factory.TABLE_ERROR)
    for label, rc, k in bad:
        print(f"ROOT FAILED: {label} ({rc}) after {k} objects")


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    if len(sys.argv) > 2 and sys.argv[1] == "--one":
        walk_one(sys.argv[2])
    else:
        main()

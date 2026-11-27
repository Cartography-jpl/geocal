#!/usr/bin/env python
"""Make the geocal wheel (Phase 9 of claude_notes/cpp_modernization_and_library_plan.md).

    make_wheel.py --prefix PREFIX --python-dir SRC/python --out DIR

Builds the pure python geocal wheel from SRC/python with pip, then adds the
compiled module geocal_cxx (from PREFIX's site-packages, as "make install"
put it there) and the python/bin scripts, and marks the wheel as a platform
wheel for this python. The result still links to libgeocal.so and the
libraries of the environment it was built in: "auditwheel repair" (step 3 of
Phase 9) copies those in. "make wheel" runs this.

Only the standard library is used (no "wheel" package needed).
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import io
import stat
import subprocess
import sys
import sysconfig
import tempfile
import zipfile
from pathlib import Path


def _record_hash(data: bytes) -> str:
    d = base64.urlsafe_b64encode(hashlib.sha256(data).digest()).rstrip(b"=")
    return f"sha256={d.decode()},{len(data)}"


def _platform_tag(stable_abi: str | None = None) -> str:
    """The wheel tag: for this python (cp314-cp314-linux_x86_64), or with
    stable_abi (the oldest python, e.g. cp313) for the stable ABI
    (cp313-abi3-linux_x86_64), which every newer python takes too."""
    impl = f"cp{sys.version_info.major}{sys.version_info.minor}"
    plat = sysconfig.get_platform().replace("-", "_").replace(".", "_")
    if stable_abi:
        return f"{stable_abi}-abi3-{plat}"
    return f"{impl}-{impl}-{plat}"


def make_wheel(
    prefix: Path, python_dir: Path, out: Path, stable_abi: str | None = None
) -> Path:
    site = (
        prefix
        / "lib"
        / f"python{sys.version_info.major}.{sys.version_info.minor}"
        / "site-packages"
    )
    cxx = site / "geocal_cxx"
    if not (cxx / "__init__.py").exists():
        raise RuntimeError(f"No installed geocal_cxx in {site}: run make install first")
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(
            [
                sys.executable,
                "-m",
                "pip",
                "wheel",
                "--no-deps",
                "--no-build-isolation",
                "-q",
                "-w",
                tmp,
                str(python_dir),
            ],
            check=True,
        )
        (pure,) = Path(tmp).glob("geocal-*.whl")
        name, version = pure.name.split("-")[:2]
        distinfo = f"{name}-{version}.dist-info"
        data = f"{name}-{version}.data"
        tag = _platform_tag(stable_abi)
        files: dict[str, bytes] = {}
        with zipfile.ZipFile(pure) as z:
            for n in z.namelist():
                if n.endswith("/RECORD"):
                    continue
                files[n] = z.read(n)
        # The compiled module, its stub and helpers (not the libtool .la or caches).
        for f in sorted(cxx.rglob("*")):
            if f.is_dir() or "__pycache__" in f.parts or f.suffix == ".la":
                continue
            files[f"geocal_cxx/{f.relative_to(cxx)}"] = f.read_bytes()
        # The python programs (the files with a #! line, not bin.am and the
        # like). "#!python" is the wheel convention: pip replaces it with the
        # installing python and makes the program executable (it doesn't for
        # "#! /usr/bin/env python", which it installs as is, not executable).
        for f in sorted((python_dir / "bin").iterdir()):
            if not f.is_file():
                continue
            b = f.read_bytes()
            if b[:2] != b"#!":
                continue
            first, _, rest = b.partition(b"\n")
            if b"python" in first:
                b = b"#!python\n" + rest
            files[f"{data}/scripts/{f.name}"] = b
        wheel_meta = files[f"{distinfo}/WHEEL"].decode()
        lines = [
            ln
            for ln in wheel_meta.splitlines()
            if not ln.startswith(("Root-Is-Purelib", "Tag"))
        ]
        lines += ["Root-Is-Purelib: false", f"Tag: {tag}"]
        files[f"{distinfo}/WHEEL"] = ("\n".join(lines) + "\n").encode()
        record = io.StringIO()
        for n, b in files.items():
            record.write(f"{n},{_record_hash(b)}\n")
        record.write(f"{distinfo}/RECORD,,\n")
        files[f"{distinfo}/RECORD"] = record.getvalue().encode()
        res = out / f"{name}-{version}-{tag}.whl"
        with zipfile.ZipFile(res, "w", zipfile.ZIP_DEFLATED) as z:
            for n, b in files.items():
                info = zipfile.ZipInfo(n)
                info.compress_type = zipfile.ZIP_DEFLATED
                # Scripts and shared libraries executable, the rest readable.
                executable = n.startswith(f"{data}/scripts/") or n.endswith(".so")
                # The file type bits too (S_IFREG), as the wheel tool writes
                # them: pip makes a file executable only from a full st_mode.
                info.external_attr = (
                    stat.S_IFREG | (0o755 if executable else 0o644)
                ) << 16
                z.writestr(info, b)
    return res


def main() -> None:
    p = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    p.add_argument(
        "--prefix", required=True, type=Path, help="install prefix with geocal_cxx"
    )
    p.add_argument(
        "--python-dir",
        required=True,
        type=Path,
        help="geocal's python/ source directory",
    )
    p.add_argument(
        "--out", required=True, type=Path, help="directory to write the wheel to"
    )
    p.add_argument(
        "--stable-abi",
        metavar="PYTAG",
        help="the module was built for the stable ABI (configure "
        "--with-python-stable-abi) of this oldest python, e.g. cp313: tag the "
        "wheel PYTAG-abi3",
    )
    a = p.parse_args()
    print(make_wheel(a.prefix, a.python_dir, a.out, a.stable_abi))


if __name__ == "__main__":
    main()

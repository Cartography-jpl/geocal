#!/usr/bin/env python
"""Repair the geocal wheel: copy its libraries in (Phase 9 step 3 of
claude_notes/cpp_modernization_and_library_plan.md).

    repair_wheel.py WHEEL --out DIR [--plat manylinux_2_28_x86_64] [--no-strip]

"auditwheel repair" can't do this for geocal: it takes only manylinux tags,
and the gcc 16 build needs a newer libstdc++ and libgcc_s (GLIBCXX_3.4.36,
GCC_13.0.0) than any target system has; it also never copies libstdc++. So
this does what it does, plus that:

* copies every library the compiled module needs (its whole closure, found
  with ldd), except glibc's own (libc, libm, libpthread, ...), into
  geocal.libs/ in the wheel, including libgeocal, libstdc++, libgcc_s and
  libgomp;
* gives each copy a name of its own (libhdf5.so.310 -> libhdf5-<hash>.so.310,
  the hash from its contents), so it can't be confused with a library of
  the same name another package loads (h5py's HDF5, the system's libstdc++
  that numpy loads): two libstdc++ in one process work when their names
  differ (framework's container test, 2026-11-17);
* points every NEEDED entry at those names and sets the RPATHs ($ORIGIN in
  geocal.libs/, $ORIGIN/../geocal.libs for the module), with patchelf;
* copies GDAL's and PROJ's data (share/gdal, share/proj) and the chosen GDAL
  plugins (with their libraries, renamed the same way) into geocal_cxx/,
  and adds geocal_cxx/_wheel_env.py, imported first by geocal_cxx, which
  points GDAL_DATA, PROJ_DATA and GDAL_DRIVER_PATH at them unless they are
  already set (steps 4 and 5);
* changes every STB_GNU_UNIQUE symbol in those files to STB_GLOBAL. The
  dynamic linker merges unique symbols by name across the whole process,
  whatever library defines them, so with a C++ extension of another
  package loaded first (matplotlib, scipy: the system's gcc 8 libstdc++ on
  RHEL 8), geocal's gcc 16 libstdc++ took the system's locale facet ids
  (std::num_put<char>::id, ...) and crashed writing an archive. As plain
  global symbols they resolve inside geocal's own libraries (python loads
  extension modules RTLD_LOCAL), where the usual first-definition rule
  still gives one copy of each (the Boost.Serialization singletons shared
  by libgeocal and the module);
* checks that nothing needs a newer glibc than the tag allows, and retags
  the wheel.

Needs patchelf, ldd and objdump (all in the pixi environment).
"""

from __future__ import annotations

import argparse
import base64
import hashlib
import io
import re
import shutil
import stat
import subprocess
import tempfile
import zipfile
from pathlib import Path

# glibc's libraries (exact sonames): every system has its own, and they must
# not be copied. Libraries of other packages that share a name stem (conda's
# libnsl.so.3, libxcrypt's libcrypt.so.2) are copied.
SYSTEM_SONAMES = {
    "ld-linux-x86-64.so.2",
    "libc.so.6",
    "libm.so.6",
    "libmvec.so.1",
    "libpthread.so.0",
    "libdl.so.2",
    "librt.so.1",
    "libutil.so.1",
    "libresolv.so.2",
    "libnsl.so.1",
    "libanl.so.1",
    "libcrypt.so.1",
    "libBrokenLocale.so.1",
}

LIBDIR = "geocal.libs"
# The GDAL plugins put in the wheel: what geocal's tests and users read.
DEFAULT_PLUGINS = "vicar,HDF5,netCDF,JP2OpenJPEG,HDF4"

WHEEL_ENV = '''"""Set up GDAL and PROJ for the geocal wheel (written by script/repair_wheel.py).

Their data and the GDAL plugins are inside the wheel, beside this file. A
variable that is already set is left alone.
"""

import os
from pathlib import Path

_here = Path(__file__).parent
for _var, _sub in (
    ("GDAL_DATA", "share/gdal"),
    ("PROJ_DATA", "share/proj"),
    ("GDAL_DRIVER_PATH", "gdalplugins"),
):
    if _var not in os.environ and (_here / _sub).is_dir():
        os.environ[_var] = str(_here / _sub)
'''


def _record_hash(data: bytes) -> str:
    d = base64.urlsafe_b64encode(hashlib.sha256(data).digest()).rstrip(b"=")
    return f"sha256={d.decode()},{len(data)}"


def _run(*cmd: str) -> str:
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


def _closure(elf: Path) -> dict[str, Path]:
    """soname -> path of every library elf needs, directly or not (ldd)."""
    res: dict[str, Path] = {}
    for line in _run("ldd", str(elf)).splitlines():
        m = re.match(r"\s*(\S+) => (\S+) \(", line)
        if m:
            res[m.group(1)] = Path(m.group(2)).resolve()
        elif "not found" in line:
            raise RuntimeError(f"ldd {elf}: {line.strip()}")
    return res


def _needed(elf: Path) -> list[str]:
    return _run("patchelf", "--print-needed", str(elf)).split()


def _new_name(soname: str, path: Path) -> str:
    h = hashlib.sha256(path.read_bytes()).hexdigest()[:8]
    stem, _, rest = soname.partition(".so")
    return f"{stem}-{h}.so{rest}"


def _unset_gnu_unique(elf: Path) -> int:
    """Change the STB_GNU_UNIQUE symbols of elf's dynamic symbol table to
    STB_GLOBAL, in place. Returns how many were changed."""
    from elftools.elf.elffile import ELFFile
    from elftools.elf.sections import SymbolTableSection

    stb_global, stb_gnu_unique = 1, 10  # STB_GNU_UNIQUE is STB_LOOS (10)
    with elf.open("rb") as f:
        e = ELFFile(f)
        dynsym = e.get_section_by_name(".dynsym")
        if not isinstance(dynsym, SymbolTableSection):
            return 0
        offset, entsize, count = (
            dynsym["sh_offset"],
            dynsym["sh_entsize"],
            dynsym.num_symbols(),
        )
    n = 0
    with elf.open("r+b") as f:
        for i in range(count):
            # st_info is at byte 4 of an Elf32_Sym or Elf64_Sym (after st_name).
            off = offset + i * entsize + 4
            f.seek(off)
            info = f.read(1)[0]
            if info >> 4 == stb_gnu_unique:
                f.seek(off)
                f.write(bytes([(stb_global << 4) | (info & 0xF)]))
                n += 1
    return n


def _max_glibc(elf: Path) -> tuple[int, int]:
    best = (0, 0)
    for v in re.findall(r"GLIBC_(\d+)\.(\d+)", _run("objdump", "-T", str(elf))):
        best = max(best, (int(v[0]), int(v[1])))
    return best


def repair(wheel: Path, out: Path, plat: str, strip: bool, plugins: list[str]) -> Path:
    m = re.match(r"manylinux_(\d+)_(\d+)_", plat)
    if not m:
        raise RuntimeError(f"Expected a manylinux_X_Y_arch tag, not {plat}")
    glibc_max = (int(m.group(1)), int(m.group(2)))
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        with zipfile.ZipFile(wheel) as z:
            z.extractall(root)
        modules = sorted(root.glob("geocal_cxx/*.so"))
        if not modules:
            raise RuntimeError(f"No compiled module in {wheel}")
        # The libraries to copy, by soname.
        libs: dict[str, Path] = {}
        for mod in modules:
            for soname, path in _closure(mod).items():
                if soname not in SYSTEM_SONAMES:
                    libs[soname] = path
        gdal = next((p for s, p in libs.items() if s.startswith("libgdal.so")), None)
        if gdal is None:
            raise RuntimeError("The module doesn't link libgdal")
        prefix = gdal.parent.parent
        # GDAL's and PROJ's data, and the plugins (loaded at run time, so
        # ldd doesn't see them) with their own libraries.
        cxx = root / "geocal_cxx"
        for sub in ("gdal", "proj"):
            shutil.copytree(prefix / "share" / sub, cxx / "share" / sub)
        plugdir = cxx / "gdalplugins"
        plugdir.mkdir()
        plugin_files = []
        for name in plugins:
            src = prefix / "lib" / "gdalplugins" / f"gdal_{name}.so"
            if not src.exists():
                raise RuntimeError(f"No GDAL plugin {src}")
            dest = plugdir / src.name
            shutil.copyfile(src, dest)
            dest.chmod(0o755)
            plugin_files.append(dest)
            for soname, path in _closure(src).items():
                if soname not in SYSTEM_SONAMES:
                    libs[soname] = path
        if (prefix / "lib" / "gdalplugins" / "drivers.ini").exists():
            shutil.copyfile(
                prefix / "lib" / "gdalplugins" / "drivers.ini", plugdir / "drivers.ini"
            )
        (cxx / "_wheel_env.py").write_text(WHEEL_ENV)
        init = cxx / "__init__.py"
        init.write_text(
            "from . import _wheel_env  # noqa: F401  (first: sets up GDAL and PROJ)\n"
            + init.read_text()
        )
        names = {s: _new_name(s, p) for s, p in libs.items()}
        libdir = root / LIBDIR
        libdir.mkdir()
        copies = []
        for soname, path in sorted(libs.items()):
            dest = libdir / names[soname]
            shutil.copyfile(path, dest)
            dest.chmod(0o755)
            copies.append(dest)
        for elf in copies + modules + plugin_files:
            if strip:
                subprocess.run(["strip", "--strip-unneeded", str(elf)], check=True)
            args: list[str] = []
            for n in _needed(elf):
                if n in names:
                    args += ["--replace-needed", n, names[n]]
            if args:
                subprocess.run(["patchelf", *args, str(elf)], check=True)
            if elf in modules:
                rpath = f"$ORIGIN/../{LIBDIR}"
            elif elf in plugin_files:
                rpath = f"$ORIGIN/../../{LIBDIR}"
            else:
                rpath = "$ORIGIN"
                subprocess.run(
                    ["patchelf", "--set-soname", elf.name, str(elf)], check=True
                )
            subprocess.run(["patchelf", "--remove-rpath", str(elf)], check=True)
            subprocess.run(
                ["patchelf", "--force-rpath", "--set-rpath", rpath, str(elf)],
                check=True,
            )
        for elf in copies + modules + plugin_files:
            _unset_gnu_unique(elf)
        # Everything must load with what the tag promises.
        too_new = [
            (e.name, _max_glibc(e))
            for e in copies + modules + plugin_files
            if _max_glibc(e) > glibc_max
        ]
        if too_new:
            raise RuntimeError(f"Needs a newer glibc than {plat} allows: {too_new}")
        for mod in modules + plugin_files:
            missing = [
                ln for ln in _run("ldd", str(mod)).splitlines() if "not found" in ln
            ]
            if missing:
                raise RuntimeError(f"After repair, {mod.name} can't find: {missing}")
        # The new WHEEL tag and RECORD.
        (distinfo,) = root.glob("*.dist-info")
        wheel_meta = (distinfo / "WHEEL").read_text()
        old_tag = re.search(r"^Tag: (\S+)$", wheel_meta, re.MULTILINE)
        if not old_tag:
            raise RuntimeError("No Tag in WHEEL")
        py_tag = "-".join(old_tag.group(1).split("-")[:2])
        new_tag = f"{py_tag}-{plat}"
        (distinfo / "WHEEL").write_text(
            re.sub(r"^Tag: \S+$", f"Tag: {new_tag}", wheel_meta, flags=re.MULTILINE)
        )
        files = sorted(p for p in root.rglob("*") if p.is_file() and p.name != "RECORD")
        record = io.StringIO()
        for f in files:
            record.write(
                f"{f.relative_to(root).as_posix()},{_record_hash(f.read_bytes())}\n"
            )
        record.write(f"{distinfo.name}/RECORD,,\n")
        (distinfo / "RECORD").write_text(record.getvalue())
        name, version = wheel.name.split("-")[:2]
        out.mkdir(parents=True, exist_ok=True)
        res = out / f"{name}-{version}-{new_tag}.whl"
        with zipfile.ZipFile(res, "w", zipfile.ZIP_DEFLATED) as z:
            for f in files + [distinfo / "RECORD"]:
                n = f.relative_to(root).as_posix()
                info = zipfile.ZipInfo(n)
                info.compress_type = zipfile.ZIP_DEFLATED
                executable = (
                    n.startswith(f"{LIBDIR}/") or n.endswith(".so") or "/scripts/" in n
                )
                # The file type bits too (S_IFREG): pip makes a file executable
                # only from a full st_mode, as the wheel tool writes it.
                info.external_attr = (
                    stat.S_IFREG | (0o755 if executable else 0o644)
                ) << 16
                z.writestr(info, f.read_bytes())
    return res


def main() -> None:
    p = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    p.add_argument("wheel", type=Path, help="the wheel make_wheel.py wrote")
    p.add_argument(
        "--out",
        required=True,
        type=Path,
        help="directory to write the repaired wheel to",
    )
    p.add_argument(
        "--plat",
        default="manylinux_2_28_x86_64",
        help="platform tag (default manylinux_2_28_x86_64)",
    )
    p.add_argument(
        "--no-strip",
        action="store_true",
        help="don't strip the libraries (keeps symbols, much larger)",
    )
    p.add_argument(
        "--plugins",
        default=DEFAULT_PLUGINS,
        help=f"comma separated GDAL plugins to include (gdal_NAME.so; default {DEFAULT_PLUGINS})",
    )
    a = p.parse_args()
    plugins = [x for x in a.plugins.split(",") if x]
    print(repair(a.wheel, a.out, a.plat, not a.no_strip, plugins))


if __name__ == "__main__":
    main()

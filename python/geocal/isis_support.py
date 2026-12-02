from __future__ import annotations

import json
import os
import re
import subprocess
from typing import Any

import numpy as np
from geocal_cxx import GdalRasterImage, SpiceKernelList, gdal_driver_name

from .priority_handle_set import GeoCalPriorityHandleSet


def setup_isis() -> None:
    """Set up ISISROOT and ISISDATA environment variables with defaults,
    if not already set"""
    if "ISISROOT" not in os.environ:
        if os.path.exists("/opt/isis"):
            os.environ["ISISROOT"] = "/opt/isis"
        else:
            raise RuntimeError("Need to set ISISROOT environment variable")
    if "ISISDATA" not in os.environ:
        if os.path.exists("/opt/afids/data/isisdata"):
            os.environ["ISISDATA"] = "/opt/afids/data/isisdata"
        else:
            raise RuntimeError("Need to set ISISDATA environment variable")


def _run_spiceinit(cube: str | os.PathLike[str], web: bool = True) -> None:
    """Run ISIS spiceinit on a cube. With web=True this uses the ISIS SPICE
    web service; if that fails (e.g. no network access to it), raise an
    error that says so, rather than a bare CalledProcessError (candidate K17)."""
    cmd = [f"{os.environ['ISISROOT']}/bin/spiceinit", f"from={cube}"]
    if web:
        cmd.append("web=true")
    try:
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
    except subprocess.CalledProcessError as e:
        if not web:
            raise
        raise RuntimeError(
            f"spiceinit web=true failed for {cube} (exit {e.returncode}). This uses "
            "the ISIS SPICE web service, so it needs network access to it. Without "
            "that, download the mission's kernels into $ISISDATA and run spiceinit "
            "without web=true."
        ) from e


def read_kernel_from_isis(
    fname: str | os.PathLike[str], Skip_load: bool = True
) -> SpiceKernelList:
    """This takes a ISIS cube file which has had spiceinit run on it,
    and determines the kernels listed in the file. Returned as a
    SpiceKernelList, which has *not* been loaded yet."""
    f = GdalRasterImage(str(fname))
    d = json.loads(f.metadata_list("json:ISIS3")[0])
    return SpiceKernelList(kernel_list_from_isis_label(d), Skip_load)


def kernel_list_from_isis_label(d: dict[str, Any]) -> list[str]:
    """The kernel file names in the Kernels group of an ISIS cube's label
    (d is the label as a dictionary, as GDAL's "json:ISIS3" metadata gives it).

    A list value can start with "Table", which says the data were attached to
    the cube as a table by spiceinit; that entry isn't a file and is skipped.
    Every other entry is a kernel, including the first when it isn't "Table"
    (finding 157: the first entry was always dropped, which lost e.g.
    pck00009.tpc from TargetAttitudeShape)."""
    keylist = [
        "LeapSecond",
        "TargetAttitudeShape",
        "TargetPosition",
        "InstrumentPointing",
        "Instrument",
        "SpacecraftClock",
        "InstrumentPosition",
        "InstrumentAddendum",
    ]
    kd = d["IsisCube"]["Kernels"]
    klist: list[str] = []
    for k in keylist:
        t = kd[k]
        if t == "Null":
            continue
        tlist = t if isinstance(t, list) else [t]
        klist.extend(str(v) for v in tlist if str(v).lower() != "table")
    return klist


def _isis_label_text(fname: str | os.PathLike[str]) -> str:
    """The attached label of an ISIS cube: the text from the start of the
    file to the line "End"."""
    with open(fname, "rb") as fh:
        data = b""
        while True:
            chunk = fh.read(65536)
            data += chunk
            m = re.search(rb"(?m)^End\s*$", data)
            if m:
                return data[: m.start()].decode("latin-1")
            if not chunk:
                raise RuntimeError(f"No end of the ISIS label found in {fname}")


def read_isis_table(
    fname: str | os.PathLike[str], table_name: str
) -> dict[str, np.ndarray]:
    """Read the ISIS table table_name (e.g., HRSC's "LineScanTimes")
    attached to the cube fname. Returns a dictionary from each field name to
    an array of its values (one row per record; a field of size n > 1 gives
    a records x n array). Double, Real, Integer and Text fields are
    supported. A missing table raises a KeyError."""
    lbl = _isis_label_text(fname)
    for m in re.finditer(
        r"(?ms)^\s*Object\s*=\s*Table\s*$(.*?)^\s*End_Object\s*$", lbl
    ):
        body = m.group(1)
        top = re.sub(r"(?ms)^\s*Group\s*=\s*Field\s*$.*?^\s*End_Group\s*$", "", body)
        kv = {
            k.lower(): v.strip().strip('"')
            for k, v in re.findall(r"(?m)^\s*(\w+)\s*=\s*(.*?)\s*$", top)
        }
        if kv.get("name") != table_name:
            continue
        order = "<" if kv.get("byteorder", "Lsb").lower() == "lsb" else ">"
        fields: list[tuple[Any, ...]] = []
        for g in re.findall(
            r"(?ms)^\s*Group\s*=\s*Field\s*$(.*?)^\s*End_Group\s*$", body
        ):
            gkv = {
                k.lower(): v.strip().strip('"')
                for k, v in re.findall(r"(?m)^\s*(\w+)\s*=\s*(.*?)\s*$", g)
            }
            typ = {"double": "f8", "real": "f4", "integer": "i4", "text": "S"}.get(
                gkv["type"].lower()
            )
            if typ is None:
                raise RuntimeError(
                    f"ISIS table {table_name} field {gkv['name']} has type {gkv['type']}, which we don't read"
                )
            size = int(gkv.get("size", "1"))
            if typ == "S":
                fields.append((gkv["name"], f"S{size}"))
            elif size == 1:
                fields.append((gkv["name"], order + typ))
            else:
                fields.append((gkv["name"], order + typ, (size,)))
        dt = np.dtype(fields)
        nrec = int(kv["records"])
        with open(fname, "rb") as fh:
            # StartByte is 1 based
            fh.seek(int(kv["startbyte"]) - 1)
            raw = fh.read(dt.itemsize * nrec)
        if len(raw) != dt.itemsize * nrec:
            raise RuntimeError(f"ISIS table {table_name} in {fname} is cut off")
        rec = np.frombuffer(raw, dtype=dt, count=nrec)
        return {f[0]: np.array(rec[f[0]]) for f in fields}
    raise KeyError(f"No ISIS table {table_name} in {fname}")


def find_isis_kernel_file(f: str) -> str:
    """This finds a single ISIS kernel file. See find_isis_kernel, which
    is probably the function you actually want to be using."""
    setup_isis()
    if os.path.exists(f):
        return f
    spice_cache_dir = os.environ.get("SPICECACHE", os.path.expanduser("~/.spice_cache"))
    sublist = [
        (
            r"\$base",
            f"{os.environ['ISISDATA']}/base",
            f"{spice_cache_dir}/base",
            "base_usgs:",
            "https://naif.jpl.nasa.gov/pub/naif/generic_kernels",
        ),
        (
            r"\$mro",
            f"{os.environ['ISISDATA']}/mro",
            f"{spice_cache_dir}/mro",
            "mro_usgs:",
            "https://naif.jpl.nasa.gov/pub/naif/MRO",
        ),
        (
            r"\$lro",
            f"{os.environ['ISISDATA']}/lro",
            f"{spice_cache_dir}/lro",
            "lro_usgs:",
            "https://naif.jpl.nasa.gov/pub/naif/LRO",
        ),
        (
            r"\$mex",
            f"{os.environ['ISISDATA']}/mex",
            f"{spice_cache_dir}/mex",
            "mex_usgs:",
            "https://naif.jpl.nasa.gov/pub/naif/MEX",
        ),
        (
            r"\$mgs",
            f"{os.environ['ISISDATA']}/mgs",
            f"{spice_cache_dir}/mgs",
            "mgs_usgs:",
            "https://naif.jpl.nasa.gov/pub/naif/MGS",
        ),
    ]
    for r, s, _, _, _ in sublist:
        t = re.sub(r, s, f)
        if os.path.exists(t):
            return t
    for r, _, s, s2, s3 in sublist:
        t, c = re.subn(r, s, f)
        if c == 0:
            continue
        if os.path.exists(t):
            return t
        t2 = re.sub(r, s2, f)
        t3 = re.sub(r, s3, f)
        subprocess.run(["mkdir", "-p", os.path.dirname(t)], check=True)
        # Some times this fails to download, even without an error. So
        # we just check if the file gets downloaded or not
        subprocess.run(
            [
                "rclone",
                "copy",
                f"--config={os.environ['ISISDATA']}/rclone.conf",
                t2,
                os.path.dirname(t),
            ],
            stdout=subprocess.DEVNULL,
            check=False,
        )
        if os.path.exists(t):
            return t
        # If we didn't get it from ISIS, try downloading directly from
        # the JPL NAIF site. -f makes an HTTP error (e.g., 404) a failure,
        # rather than saving the server's error page as the kernel (finding 157)
        res = subprocess.run(
            ["curl", "-fsSL", t3, "-o", t], stdout=subprocess.DEVNULL, check=False
        )
        if res.returncode != 0 or not os.path.exists(t):
            if os.path.exists(t):
                os.remove(t)
            raise RuntimeError(
                f"Can't find kernel {f}: not in ISISDATA, and downloading {t3} failed (curl exit status {res.returncode})"
            )
        return t
    raise RuntimeError(f"Can't find kernel {f}")


def find_isis_kernel(klist: SpiceKernelList, Skip_load: bool = True) -> SpiceKernelList:
    """This takes a SpiceKernelList which might have various
    variables like $base or $mro that spiceinit uses. We then
    try to find that file on the system (in ISISDATA or SPICECACHE).
    If it isn't already on the system, we download it from the ISIS
    server.

    By default we don't actually load the kernels."""
    return SpiceKernelList(
        [find_isis_kernel_file(k) for k in klist.kernel_list], Skip_load
    )


class PdsToIsisHandleSet(GeoCalPriorityHandleSet):
    """Handle set for pds to isis.

    Note this is a bit of overkill, we have little more than a
    switch on INSTRUMENT_ID. But since we already have the machinery
    here, go ahead and put this in place. If nothing else, it allows
    downstream programs to add handles for new instruments.
    """

    def handle_h(
        self,
        h: Any,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
        pds_fname2: str | os.PathLike[str] | None,
    ) -> tuple[bool, str | os.PathLike[str] | None]:
        return h.pds_to_isis(fin, pds_fname, isis_fname, pds_fname2=pds_fname2)


class CtxPdsToIsis:
    """The data format is described at https://pds-imaging.jpl.nasa.gov/data/mro/mars_reconnaissance_orbiter/ctx/mrox_0001/document/ctxsis.pdf if you
    need information about the labels."""

    def pds_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
        pds_fname2: str | os.PathLike[str] | None = None,
    ) -> tuple[bool, str | os.PathLike[str] | None]:
        if fin["INSTRUMENT_ID"] != "CTX":
            return (False, None)
        setup_isis()
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/mroctx2isis",
                f"from={pds_fname}",
                f"to={isis_fname}",
            ],
            check=True,
        )
        _run_spiceinit(isis_fname)
        return (True, isis_fname)


PdsToIsisHandleSet.add_default_handle(CtxPdsToIsis())


class HrscPdsToIsis:
    def pds_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
        pds_fname2: str | os.PathLike[str] | None = None,
    ) -> tuple[bool, str | os.PathLike[str] | None]:
        if fin["INSTRUMENT_ID"] != "HRSC":
            return (False, None)
        setup_isis()
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/hrsc2isis",
                f"from={pds_fname}",
                f"to={isis_fname}",
            ],
            check=True,
        )
        # spiceinit doesn't currently work with Hrsc over the web. Instead
        # we need to have the kernels local.
        if False:
            _run_spiceinit(isis_fname)
        else:
            if not os.path.exists(f"{os.environ['ISISDATA']}/mex/kernels/ck"):
                raise RuntimeError(
                    "HRSC kernels currently can't be handled by spiceinit over the web. Make sure you have separately downloaded the HRSC mex kernels from ISIS. Looking for the directory $ISISDATA/mex/kernels/ck"
                )
            subprocess.run(
                [f"{os.environ['ISISROOT']}/bin/spiceinit", f"from={isis_fname}"],
                check=True,
                stdout=subprocess.DEVNULL,
            )
        return (True, isis_fname)


PdsToIsisHandleSet.add_default_handle(HrscPdsToIsis())


class LroPdsToIsis:
    """The data format is described at http://pds.lroc.asu.edu/data/LRO-L-LROC-2-EDR-V1.0/LROLRC_0001/DOCUMENT/LROCSIS.PDF if you need information about the labels."""

    def pds_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
        pds_fname2: str | os.PathLike[str] | None = None,
    ) -> tuple[bool, str | os.PathLike[str] | None]:
        if fin["INSTRUMENT_ID"] != "LROC":
            return (False, None)

        # Interestingly there isn't any direct indication of NAC vs
        # WAC. You would think that there would be a basic instrument
        # id or something like that, but there isn't. Instead we look for
        # the field 'INSTRUMENT_MODE_ID', it is present for WAC but
        # not for NAC
        d = json.loads(fin.metadata_list("json:PDS")[0])
        setup_isis()
        if "INSTRUMENT_MODE_ID" in d:
            self.pds_wac_to_isis(fin, pds_fname, isis_fname)
        else:
            if fin["PRODUCT_TYPE"] == "EDR":
                self.pds_edr_nac_to_isis(fin, pds_fname, isis_fname)
            else:
                self.pds_cdr_nac_to_isis(fin, pds_fname, isis_fname)

        # Think we only need spiceinit on one file, we'll see if that
        # is enough
        _run_spiceinit(isis_fname)
        return (True, isis_fname)

    @staticmethod
    def _spiceinit(cube: str) -> None:
        """Run spiceinit on a WAC cube. The WAC camera model segfaults
        in ISIS (3.x) when spiceinit is asked to use the web but we don't
        have the LRO kernels in $ISISDATA/lro, so use the local kernels when
        we have them."""
        have_local = os.path.exists(f"{os.environ['ISISDATA']}/lro/kernels")
        _run_spiceinit(cube, web=not have_local)

    def pds_wac_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
    ) -> None:
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/lrowac2isis",
                f"from={pds_fname}",
                f"to={isis_fname}",
            ],
            check=True,
        )
        t = os.path.splitext(isis_fname)[0]
        self._spiceinit(f"{t}.vis.even.cub")
        # For now, run spiceinit on the other cubes. Not sure if
        # we need this long term, but do for now
        self._spiceinit(f"{t}.vis.odd.cub")
        self._spiceinit(f"{t}.uv.even.cub")
        self._spiceinit(f"{t}.uv.odd.cub")
        # Apply cal (should we be doing this?)
        if False:
            subprocess.run(
                [
                    f"{os.environ['ISISROOT']}/bin/lrowaccal",
                    f"from={t}.uv.odd.cub",
                    f"to={t}.uv.odd.cal.cub",
                ],
                check=True,
                stdout=subprocess.DEVNULL,
            )
            subprocess.run(
                [
                    f"{os.environ['ISISROOT']}/bin/lrowaccal",
                    f"from={t}.uv.even.cub",
                    f"to={t}.uv.even.cal.cub",
                ],
                check=True,
                stdout=subprocess.DEVNULL,
            )
            subprocess.run(
                [
                    f"{os.environ['ISISROOT']}/bin/lrowaccal",
                    f"from={t}.vis.odd.cub",
                    f"to={t}.vis.odd.cal.cub",
                ],
                check=True,
                stdout=subprocess.DEVNULL,
            )
            subprocess.run(
                [
                    f"{os.environ['ISISROOT']}/bin/lrowaccal",
                    f"from={t}.vis.even.cub",
                    f"to={t}.vis.even.cal.cub",
                ],
                check=True,
                stdout=subprocess.DEVNULL,
            )

        # Not sure exactly how to handle this. lrowac2isis produces 4
        # output files, not just one. For now leave as 4 and we'll
        # possibly figure out how to combine this. We return
        # create a symbolic link for one of the files, just so we
        # have a pointer to is.
        try:
            os.remove(isis_fname)
        except FileNotFoundError:
            pass
        if False:
            os.symlink(os.path.basename(f"{t}.vis.even.cal.cub"), isis_fname)
        else:
            # The link and the cube are in the same directory, and a
            # relative target is resolved against the link's directory
            # (candidate K17), so use the bare name
            os.symlink(os.path.basename(f"{t}.vis.even.cub"), isis_fname)

    def pds_edr_nac_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
    ) -> None:
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/lronac2isis",
                f"from={pds_fname}",
                f"to={isis_fname}",
            ],
            check=True,
        )

    def pds_cdr_nac_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
    ) -> None:
        raise RuntimeError(
            "We don't currently support CDR format for NAC. Not sure if ISIS supports this, we'll need to dig a bit to see."
        )
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/pds2isis",
                f"from={pds_fname}",
                f"to={isis_fname}",
            ],
            check=True,
        )


PdsToIsisHandleSet.add_default_handle(LroPdsToIsis())


class DummyPdsToIsis:
    """Degenerate case of file already being a isis file"""

    def pds_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
        pds_fname2: str | os.PathLike[str] | None = None,
    ) -> tuple[bool, str | os.PathLike[str] | None]:
        if gdal_driver_name(str(pds_fname)) != "ISIS3":
            return (False, None)
        # Degenerate case of output file being the same as input
        if not os.path.exists(isis_fname):
            # Absolute target: a relative one would be resolved against
            # isis_fname's directory (candidate K17)
            os.symlink(os.path.abspath(pds_fname), isis_fname)
        elif not os.path.samefile(pds_fname, isis_fname):
            raise RuntimeError(
                f"File {isis_fname} already exists when trying to import {pds_fname}"
            )
        return (True, isis_fname)


PdsToIsisHandleSet.add_default_handle(DummyPdsToIsis(), priority_order=1000)


class HirisePdsToIsis:
    """Documentation in HiRISE format is at https://hirise-pds.lpl.arizona.edu/PDS/DOCUMENT/HIRISE_EDR_SIS.PDF"""

    def pds_to_isis(
        self,
        fin: GdalRasterImage,
        pds_fname: str | os.PathLike[str],
        isis_fname: str | os.PathLike[str],
        pds_fname2: str | os.PathLike[str] | None = None,
    ) -> tuple[bool, str | os.PathLike[str] | None]:
        if (
            fin["INSTRUMENT_ID"] != "HIRISE" and fin["INSTRUMENT_ID"] != '"HIRISE"'
        ) or pds_fname2 is None:
            return (False, None)
        setup_isis()
        fbase, _ = os.path.splitext(isis_fname)
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/hi2isis",
                f"from={pds_fname}",
                f"to={fbase}_f1.cub",
            ],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/hi2isis",
                f"from={pds_fname2}",
                f"to={fbase}_f2.cub",
            ],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        _run_spiceinit(f"{fbase}_f1.cub")
        _run_spiceinit(f"{fbase}_f2.cub")
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/hical",
                f"from={fbase}_f1.cub",
                f"to={fbase}_f1_cal.cub",
            ],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/hical",
                f"from={fbase}_f2.cub",
                f"to={fbase}_f2_cal.cub",
            ],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        subprocess.run(
            [
                f"{os.environ['ISISROOT']}/bin/histitch",
                f"from1={fbase}_f1_cal.cub",
                f"from2={fbase}_f2_cal.cub",
                f"to={isis_fname}",
            ],
            check=True,
            stdout=subprocess.DEVNULL,
        )
        # TODO We could possibly do cubenorm if desired. Perhaps as an option?
        return (True, isis_fname)


PdsToIsisHandleSet.add_default_handle(HirisePdsToIsis())


def pds_to_isis(
    pds_fname: str | os.PathLike[str],
    isis_fname: str | os.PathLike[str],
    pds_fname2: str | os.PathLike[str] | None = None,
) -> str | os.PathLike[str]:
    """Take a unprojected PDS file, and import it into an ISIS file - based
    on the instrument listed the PDS file.

    Note just to simplify processing, the file passed in can already be a ISIS
    file. In that case, we just create a symbolic link from the input to the
    output file."""
    f = GdalRasterImage(str(pds_fname))
    return PdsToIsisHandleSet.default_handle_set().handle(
        f, pds_fname, isis_fname, pds_fname2
    )


__all__ = [
    "PdsToIsisHandleSet",
    "find_isis_kernel",
    "find_isis_kernel_file",
    "kernel_list_from_isis_label",
    "pds_to_isis",
    "read_isis_table",
    "read_kernel_from_isis",
    "setup_isis",
]

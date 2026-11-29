"""Step F7: damaged copies of real files and strings given to the readers.

Usage:  asan.sh python damage.py [reader ...]      run (sanitizer build; py.sh
                                                   for the plain build)
        python damage.py --report DIR              what a run found
        py.sh python damage.py --case READER SOURCE CASE
            write that damaged file into the current directory and read it,
            in this process: for a small program of a finding

Each reader has sources (a test file, or a string made from a real
object) and a function that reads a file and gives a text summary of what
it read. Every source is first read undamaged, then in damaged copies:
cut short at several lengths; for text, numbers replaced by extremes,
counts changed, lines dropped and doubled; for binary, bits flipped,
integers overwritten, blocks zeroed; a few single bytes changed. The
damage is the same in every run (seeded by reader, source and case).

Each case is read in a forked child with a time limit, so a crash or a
hang costs one case. Outcomes:
  EXC    an exception (right; `named` says whether it names the file)
  OK     read without complaint; `same` says whether the summary is the
         undamaged one. A damaged count or number read without complaint
         is for reading
  CRASH  a signal or a sanitizer report (a finding)
  HANG   over the time limit (a finding)
Results: $BH_WORK/damage[_asan]/READER.I.jsonl, one line per case.
BH_JOBS processes, BH_TIMEOUT seconds a case (20, 60 under the sanitizer),
BH_CASES a multiplier for the number of random cases (1), BH_MEM_GB the
memory one read may take (4).
"""

import concurrent.futures as cf
import glob
import hashlib
import io
import json
import os
import random
import re
import resource
import shutil
import signal
import subprocess
import sys
import tempfile
import time

R = os.path.dirname(os.path.abspath(__file__))
ASAN = "libasan" in os.environ.get("LD_PRELOAD", "")
TIMEOUT = int(os.environ.get("BH_TIMEOUT", "60" if ASAN else "20"))
JOBS = int(os.environ.get("BH_JOBS", "6"))
MULT = float(os.environ.get("BH_CASES", "1"))
# Memory a read may take (GB): a damaged count can ask for any amount, and
# a few of those at once take the machine down.
MEM_GB = int(os.environ.get("BH_MEM_GB", "4"))
SIZE_CAP = 700_000  # larger sources are left out (each case copies the file)

# --------------------------------------------------------------------------
# The damage
# --------------------------------------------------------------------------

NUM = re.compile(rb"(?<![\w.])-?\d+(?:\.\d+)?(?:[eE][-+]?\d+)?(?![\w.])")
EXTREME = [
    b"0",
    b"-1",
    b"99999999999",
    b"1e308",
    b"nan",
    b"",
    b"2147483648",
    b"-0.0",
    b"1e-320",
    b"A",
    b"inf",
    b"4294967295",
]
COUNT = re.compile(rb"<(count|item_version|class_id|tracking_level|version)>(\d+)</")


def nrand(n):
    return max(1, int(n * MULT))


def cases(data, text, rng):
    """(case id, damaged bytes) for one source."""
    n = len(data)
    for at in sorted({0, 1, n // 10, n // 2, n * 9 // 10, n - 1}):
        if 0 <= at < n:
            yield f"trunc{at}", data[:at]
    if text:
        nums = list(NUM.finditer(data))
        for m in rng.sample(nums, min(len(nums), nrand(16))):
            rep = rng.choice(EXTREME)
            yield (
                f"num{m.start()}={rep.decode()}",
                data[: m.start()] + rep + data[m.end() :],
            )
        counts = list(COUNT.finditer(data))
        for m in rng.sample(counts, min(len(counts), nrand(6))):
            v = int(m.group(2))
            for rep in {-1, 0, v + 1, 2147483647} - {v}:
                yield (
                    f"{m.group(1).decode()}{m.start(2)}={rep}",
                    data[: m.start(2)] + str(rep).encode() + data[m.end(2) :],
                )
        lines = data.split(b"\n")
        if len(lines) > 2:
            for _ in range(nrand(4)):
                i = rng.randrange(len(lines))
                yield f"dropline{i}", b"\n".join(lines[:i] + lines[i + 1 :])
                yield f"dupline{i}", b"\n".join(lines[: i + 1] + lines[i:])
    else:
        for k in range(nrand(30)):
            at = rng.randrange(min(n, 512)) if k % 2 == 0 else rng.randrange(n)
            bit = 1 << rng.randrange(8)
            yield f"bit{at}.{bit}", data[:at] + bytes([data[at] ^ bit]) + data[at + 1 :]
        for _ in range(nrand(12)):
            at = rng.randrange(max(1, n - 4))
            rep = rng.choice(
                [
                    b"\xff\xff\xff\xff",
                    b"\xff\xff\xff\x7f",
                    b"\x00\x00\x00\x80",
                    b"\0\0\0\0",
                ]
            )
            yield f"int{at}={rep.hex()}", data[:at] + rep + data[at + 4 :]
        for _ in range(nrand(4)):
            at = rng.randrange(max(1, n - 64))
            yield f"zero{at}", data[:at] + b"\0" * 64 + data[at + 64 :]
    for _ in range(nrand(6)):
        at = rng.randrange(n)
        rep = rng.choice([b"\0", b"\xff", b" ", b"\n", b"9", b"-"])
        yield f"byte{at}={rep.hex()}", data[:at] + rep + data[at + 1 :]


# --------------------------------------------------------------------------
# The readers. Each: sources() gives (label, file name to use, bytes, is
# text); read(path) gives a summary. geocal is imported in the worker only.
# --------------------------------------------------------------------------


def summ(o):
    import numpy as np

    if isinstance(o, np.ndarray):
        with np.errstate(all="ignore"):
            return f"array{o.shape} {o.dtype} sum={np.nansum(o.astype(float))!r}"
    if isinstance(o, (list, tuple)):
        return "[" + ",".join(summ(x) for x in o[:20]) + "]"
    r = [str(o)[:4000]]
    # More of what was read than the text shows: sizes, and an orbit's
    # positions at three times. An exception here is part of the summary
    # (a file that reads and then can't be used).
    for a in (
        "min_time",
        "max_time",
        "min_line",
        "max_line",
        "number_row",
        "number_col",
    ):
        if hasattr(o, a):
            try:
                r.append(f"{a}={getattr(o, a)}")
            except RuntimeError as e:
                r.append(f"{a}: {str(e)[:60]}")
    if hasattr(o, "position_ci") and hasattr(o, "min_time"):
        try:
            t0, t1 = o.min_time, o.max_time
            if 0 < t1 - t0 < 1e9:
                for f in (0.1, 0.5, 0.9):
                    r.append(
                        repr(
                            [
                                float(x)
                                for x in o.position_ci(t0 + (t1 - t0) * f).position
                            ]
                        )
                    )
        except RuntimeError as e:
            r.append("position: " + str(e)[:60])
    return " ".join(r)


def src_file(*names, cap=3_000_000):
    def f():
        import factory

        for nm in names:
            for p in sorted(glob.glob(factory.U + nm)):
                if os.path.getsize(p) <= cap:
                    with open(p, "rb") as fh:
                        d = fh.read()
                    yield os.path.relpath(p, factory.U), os.path.basename(p), d

    return f


def archive_sources():
    import factory

    for f in factory.archive_files():
        with open(factory.U + f, "rb") as fh:
            d = fh.read().replace(factory.TOKEN.encode(), factory.U.encode())
        if len(d) <= SIZE_CAP:
            yield f, "a.xml", d


def read_xml(p):
    import geocal_cxx

    o = geocal_cxx.serialize_read_generic(p)
    return summ(o) + "|" + str(len(geocal_cxx.serialize_write_string(o)))


def bin_sources():
    import factory
    import geocal_cxx

    for f in factory.archive_files():
        if os.path.getsize(factory.U + f) > SIZE_CAP:
            continue
        try:
            d = geocal_cxx.serialize_write_binary_string(factory.read_archive(f))
        except (RuntimeError, TypeError, ValueError, AttributeError) as e:
            print("no binary form:", f, str(e)[:100], file=sys.stderr)
            continue
        yield f, "a.bin", d if isinstance(d, bytes) else d.encode("latin-1")


def read_bin(p):
    import geocal_cxx

    o = geocal_cxx.serialize_read_binary_generic(p)
    return summ(o) + "|" + str(len(geocal_cxx.serialize_write_string(o)))


TIMES = [
    "2015-02-03T10:00:00Z",
    "1998-12-31T23:59:60Z",
    "2016-12-31T23:59:59.500000Z",
    "2030-06-01T00:00:00.123456Z",
    "1996-07-03T04:13:57.987654Z",
    "2003-01-01T11:11:11.12Z",
    "2015-02-03T10:00:00",
    "2015-034T10:00:00Z",
]


def time_sources():
    for i, s in enumerate(TIMES):
        yield f"time{i}", "t.txt", s.encode()


def read_time(p):
    import geocal

    with open(p, encoding="latin-1") as fh:
        t = geocal.Time.parse_time(fh.read())
    return repr(t.pgs) + " " + str(t)


TRE = [
    "RsmId",
    "RsmAdjustableParameterA",
    "RsmAdjustableParameterB",
    "RsmDirectCovarianceA",
    "RsmIndirectCovarianceB",
    "RsmGrid",
    "RsmMultiSection",
    "RsmRationalPolynomial",
]


def rsm_ids():
    """RsmId objects that have a TRE form (the factory's use a coordinate
    converter the TRE can't hold): a plain one and one with every field."""
    import factory
    import geocal

    igc = factory.instances("RpcImageGroundConnection")[0][1]
    rpc = igc.rpc
    r = geocal.Rsm(
        geocal.RsmRationalPolynomial(3, 3, 3, 3, 3, 3, 3, 3),
        geocal.GeodeticRadianConverter(),
    )
    hmin = rpc.height_offset - rpc.height_scale
    hmax = rpc.height_offset + rpc.height_scale
    r.fit(igc, hmin, hmax)
    r.fill_in_ground_domain_vertex(igc, hmin, hmax)
    yield r.rsm_id.tre_string()
    rid = r.rsm_id
    rid.timing = geocal.RsmIdTiming(2, 3, 0.1, 0.2)
    rid.image_sequence_identifier = "iseq"
    rid.sensor_identifier = "sena"
    rid.image_acquistion_time = geocal.Time.time_pgs(100.0)
    yield rid.tre_string()


def tre_sources():
    import factory

    for i, s in enumerate(rsm_ids()):
        yield f"RsmId.made{i}", "RsmId.tre", s.encode("latin-1")
    for c in TRE:
        for i, (_, o) in enumerate(factory.instances(c)):
            try:
                s = o.tre_string()
            except (RuntimeError, TypeError, ValueError, AttributeError) as e:
                print("no TRE form:", c, i, str(e)[:100], file=sys.stderr)
                continue
            if len(s) <= SIZE_CAP:
                yield f"{c}.{i}", c + ".tre", s.encode("latin-1")


def read_tre(p):
    import geocal

    with open(p, encoding="latin-1") as fh:
        o = getattr(geocal, os.path.basename(p)[:-4]).read_tre_string(fh.read())
    return summ(o) + "|" + str(len(o.tre_string()))


def des_sources():
    import factory

    for c in ("PosCsephb", "AttCsattb"):
        for i, (_, o) in enumerate(factory.instances(c)):
            f = io.BytesIO()
            o.des_write(f)
            yield f"{c}.{i}", c + ".des", f.getvalue()


def read_des(p):
    import geocal

    with open(p, "rb") as fh:
        o = getattr(geocal, os.path.basename(p)[:-4]).des_read(io.BytesIO(fh.read()))
    f = io.BytesIO()
    o.des_write(f)
    return summ(o) + "|" + str(len(f.getvalue()))


def image(o):
    r = [f"{o.number_line}x{o.number_sample}"]
    r.append(summ(o.read(0, 0, o.number_line, o.number_sample)))
    for a in ("has_map_info", "has_rpc"):
        r.append(str(getattr(o, a, None)))
    if getattr(o, "has_map_info", False):
        r.append(str(o.map_info))
    if getattr(o, "has_rpc", False):
        r.append(str(o.rpc))
    return " ".join(r)


def g(name):
    """A class of geocal by name, at call time."""

    def f(*a):
        import geocal

        return getattr(geocal, name)(*a)

    return f


def mk_time():
    import geocal

    return geocal.Time.parse_time("2015-02-03T10:00:00Z")


VIC = ("vicar.img", "2828r.img", "test_pixel_is_point.img", "test_pixel_is_area.img")
GD = ("dem_foot.tif", "rpc.tif", "rpc.ntf", "sample.ntf", "cib_sample.img", "egm96.img")
QB = "06JAN06033849-P1BS-005545519120_01_P001"
# name: (sources, read, text)
READERS = {
    "xml": (archive_sources, read_xml, True),
    "bin": (bin_sources, read_bin, False),
    "time": (time_sources, read_time, True),
    "tre": (tre_sources, read_tre, True),
    "des": (des_sources, read_des, True),
    "vicar_file": (src_file(*VIC), lambda p: summ(g("VicarFile")(p)), False),
    "vicar_raster": (src_file(*VIC), lambda p: image(g("VicarRasterImage")(p)), False),
    "vicar_lite": (
        src_file(*VIC),
        lambda p: image(g("VicarLiteRasterImage")(p)),
        False,
    ),
    "vicar_label": (
        src_file(*VIC),
        lambda p: image(g("VicarLiteRasterImage")(p)),
        True,
    ),
    "gdal": (src_file(*GD), lambda p: image(g("GdalRasterImage")(p)), False),
    "gdal_multi": (
        src_file("mul.tif"),
        lambda p: summ(
            [
                image(m.raster_image(i))
                for m in [g("GdalMultiBand")(p)]
                for i in range(m.number_band)
            ]
        ),
        False,
    ),
    "ibis": (src_file("argus.ibis"), lambda p: summ(g("IbisFile")(p)), False),
    "mspi_config": (
        src_file("mspi_config_file_test*.txt", "*.config", "mspi/*.config"),
        lambda p: summ(g("MspiConfigFile")(p)),
        True,
    ),
    "qb_att": (src_file(QB + ".ATT"), lambda p: summ(g("QuickBirdAttitude")(p)), True),
    "qb_eph": (src_file(QB + ".EPH"), lambda p: summ(g("QuickBirdEphemeris")(p)), True),
    "qb_imd": (src_file("*.IMD"), lambda p: summ(g("QuickBirdTimeTable")(p)), True),
    "hdf_orbit": (
        src_file("sample_orbit.h5"),
        lambda p: summ(g("HdfOrbit_Eci_TimeJ2000")(p)),
        False,
    ),
    "hdf_file": (src_file("sample_orbit.h5"), lambda p: summ(g("HdfFile")(p)), False),
    "argus_orbit": (src_file("argus.csv"), lambda p: summ(g("ArgusOrbit")(p)), True),
    "pos_export": (
        src_file("s251_sbet_subset.txt"),
        lambda p: summ(g("PosExportOrbit")(p, mk_time())),
        True,
    ),
    "json_shelve": (
        src_file("golden/python/*.json"),
        lambda p: summ(g("read_shelve")(p)),
        True,
    ),
    "ikonos": (
        src_file("418524_meta.txt"),
        lambda p: summ(vars(g("IkonosReflectance")(p))),
        True,
    ),
    "spot": (
        src_file("spot6_multi_meta.xml", "spot6_pan_meta.xml"),
        lambda p: summ(vars(g("SpotReflectance")(p, None))),
        True,
    ),
    "dprep_eph": (
        src_file("AM1EPHN0*"),
        lambda p: summ(vars(g("DprepEphemerisFile")(p))),
        False,
    ),
    "dprep_att": (
        src_file("AM1ATTNF*"),
        lambda p: summ(vars(g("DprepAttitudeFile")(p))),
        False,
    ),
}

# --------------------------------------------------------------------------
# The worker: one reader, the sources with index % n == i
# --------------------------------------------------------------------------


def seed(*a):
    return int(hashlib.sha1("|".join(a).encode()).hexdigest()[:12], 16)


def one(read, fname, data, top):
    """Read one (damaged) file in a forked child."""
    d = tempfile.mkdtemp(prefix="c_", dir=top)
    p = os.path.join(d, fname)
    with open(p, "wb") as fh:
        fh.write(data)
    rfd, wfd = os.pipe()
    errf = os.path.join(d, "stderr")
    pid = os.fork()
    if pid == 0:
        try:
            os.close(rfd)
            fd = os.open(errf, os.O_WRONLY | os.O_CREAT)
            os.dup2(fd, 2)
            os.dup2(fd, 1)
            os.chdir(d)
            if not ASAN:  # the sanitizer has its own limit, set in drive()
                resource.setrlimit(resource.RLIMIT_AS, (MEM_GB << 30, MEM_GB << 30))
            try:
                r = {"out": "OK", "detail": read(p).replace(d, "")}
            except BaseException as e:  # noqa: BLE001  every exception is a result
                m = str(e).replace(d + "/", "")
                r = {
                    "out": "EXC",
                    "detail": type(e).__name__ + ": " + m[:300],
                    "named": fname in m,
                }
            os.write(wfd, json.dumps(r).encode())
        finally:
            os._exit(0)
    os.close(wfd)
    t0 = time.time()
    st = None
    while time.time() - t0 < TIMEOUT:
        w, st = os.waitpid(pid, os.WNOHANG)
        if w:
            break
        st = None
        time.sleep(0.005)
    if st is None:
        os.kill(pid, signal.SIGKILL)
        os.waitpid(pid, 0)
        res = {"out": "HANG", "detail": f"over {TIMEOUT} s"}
    else:
        with os.fdopen(rfd, "rb") as fh:
            txt = fh.read()
        rfd = None
        err = ""
        if os.path.exists(errf):
            with open(errf, errors="replace") as fh:
                err = fh.read()
        san = re.search(
            r"(ERROR: AddressSanitizer[^\n]*|[^\n]*runtime error:[^\n]*)", err
        )
        if os.WIFSIGNALED(st) or san or not txt:
            frames = re.findall(r"#\d+ 0x\w+ in ([^\n]*)", err)
            ours = [f for f in frames if "GeoCal" in f or "geocal" in f][:3]
            # The sanitizer's memory limit (drive()) is this probe's own:
            # the plain build raises bad_alloc there.
            big = san and re.search(
                r"out of memory|allocation-size-too-big|requested allocation size",
                san.group(1),
            )
            res = {
                "out": "BIGALLOC" if big else "CRASH",
                "detail": (san.group(1) if san else f"signal {os.WTERMSIG(st)}")[:300],
                "where": ours or frames[:3],
            }
        else:
            res = json.loads(txt)
    if rfd is not None:
        os.close(rfd)
    shutil.rmtree(d, ignore_errors=True)
    return res


def worker(name, i, n, out):
    sys.path.insert(0, R)
    sources, read, text = READERS[name]
    top = tempfile.mkdtemp(prefix="damage_")
    # The factory writes scratch copies of the archives in the current
    # directory: each worker needs its own, or the shards race.
    os.chdir(top)
    with open(out, "w") as log:

        def put(**k):
            log.write(json.dumps(k) + "\n")
            log.flush()

        try:
            srcs = list(sources())
        except Exception as e:  # noqa: BLE001  a class this build doesn't have
            put(
                reader=name,
                source="-",
                case="sources",
                out="NOSOURCE",
                detail=str(e)[:300],
            )
            srcs = []
        for k, (label, fname, data) in enumerate(srcs):
            if k % n != i:
                continue
            ref = one(read, fname, data, top)
            put(reader=name, source=label, case="orig", size=len(data), **ref)
            if ref["out"] != "OK":
                continue
            rng = random.Random(seed(name, label))
            for cid, bad in cases(data, text, rng):
                if bad == data:
                    continue
                r = one(read, fname, bad, top)
                if r["out"] == "OK":
                    r["same"] = r["detail"] == ref["detail"]
                    r["detail"] = r["detail"][:200]
                put(reader=name, source=label, case=cid, **r)
        put(reader=name, source="-", case="DONE", out="DONE")
    shutil.rmtree(top, ignore_errors=True)


def run_case(name, source, cid):
    sys.path.insert(0, R)
    sources, read, text = READERS[name]
    for label, fname, data in sources():
        if label != source:
            continue
        bad = (
            dict(cases(data, text, random.Random(seed(name, label))))[cid]
            if cid != "orig"
            else data
        )
        with open(fname, "wb") as fh:
            fh.write(bad)
        print("wrote", fname, len(bad), "bytes", flush=True)
        print(read(os.path.abspath(fname)))
        return
    sys.exit("no such source")


# --------------------------------------------------------------------------
# The driver and the report
# --------------------------------------------------------------------------


def drive(names):
    sys.path.insert(0, R)
    import factory

    out = os.path.join(factory.WORK, "damage" + ("_asan" if ASAN else ""))
    os.makedirs(out, exist_ok=True)
    jobs = []
    for nm in names:
        n = JOBS if nm in ("xml", "bin") else 1
        jobs += [(nm, i, n) for i in range(n)]

    env = dict(os.environ, OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1")
    if ASAN:
        env["ASAN_OPTIONS"] = (
            env.get("ASAN_OPTIONS", "")
            + f":max_allocation_size_mb={MEM_GB * 500}:hard_rss_limit_mb={MEM_GB * 1000}"
        )

    def run(j):
        nm, i, n = j
        f = os.path.join(out, f"{nm}.{i}.jsonl")
        p = subprocess.run(
            [sys.executable, __file__, "--worker", nm, str(i), str(n), f],
            capture_output=True,
            text=True,
            check=False,
            env=env,
        )
        with open(f) as fh:
            lines = fh.read().splitlines()
        done = bool(lines) and '"DONE"' in lines[-1]
        return nm, i, len(lines), done, p.stderr[-500:] if not done else ""

    with cf.ThreadPoolExecutor(JOBS) as ex:
        for fut in cf.as_completed([ex.submit(run, j) for j in jobs]):
            nm, i, nl, done, err = fut.result()
            print("ok  " if done else "UNFINISHED", nm, i, nl, err, flush=True)


def report(d):
    rows = []
    for f in sorted(glob.glob(d + "/*.jsonl")):
        with open(f) as fh:
            rows += [json.loads(x) for x in fh if x.strip()]
    readers = sorted({r["reader"] for r in rows})
    print(
        f"{'reader':14}{'sources':>8}{'cases':>7}{'EXC':>7}{'named':>7}{'OK same':>8}{'OK diff':>8}{'CRASH':>7}{'HANG':>6}{'BIGALLOC':>9}"
    )
    for nm in readers:
        rr = [
            r
            for r in rows
            if r["reader"] == nm and r["case"] not in ("orig", "DONE", "sources")
        ]
        src = {r["source"] for r in rows if r["reader"] == nm and r["case"] == "orig"}

        def c(f, rr=rr):
            return sum(1 for r in rr if f(r))

        print(
            f"{nm:14}{len(src):8}{len(rr):7}{c(lambda r: r['out'] == 'EXC'):7}"
            f"{c(lambda r: r['out'] == 'EXC' and r.get('named')):7}"
            f"{c(lambda r: r['out'] == 'OK' and r.get('same')):8}"
            f"{c(lambda r: r['out'] == 'OK' and not r.get('same')):8}"
            f"{c(lambda r: r['out'] == 'CRASH'):7}{c(lambda r: r['out'] == 'HANG'):6}"
            f"{c(lambda r: r['out'] == 'BIGALLOC'):9}"
        )
    for r in rows:
        if r["case"] == "orig" and r["out"] != "OK":
            print("ORIG FAILS", r["reader"], r["source"], r["out"], r["detail"][:150])
        if r["out"] == "NOSOURCE":
            print("NOSOURCE", r["reader"], r["detail"][:150])
    done = {r["reader"] for r in rows if r["case"] == "DONE"}
    print("unfinished readers:", sorted(set(readers) - done))
    print("\nCRASH and HANG, by place:")
    by = {}
    for r in rows:
        if r["out"] in ("CRASH", "HANG"):
            k = (r["reader"], r["out"], r["detail"][:80], tuple(r.get("where", []))[:1])
            by.setdefault(k, []).append(f"{r['source']} {r['case']}")
    for k, v in sorted(by.items()):
        print(f"  {len(v):4} {k[0]} {k[1]} {k[2]}")
        for w in k[3]:
            print("         in", w[:160])
        print("         e.g.", "; ".join(v[:3]))
    if "--ok" in sys.argv:
        print("\nRead without complaint and different (text damage only):")
        for r in rows:
            if (
                r["out"] == "OK"
                and not r.get("same")
                and r["case"][:3] in ("num", "cou", "ite", "cla", "tra", "ver")
            ):
                print(
                    f"  {r['reader']} {r['source']} {r['case']}: {r['detail'][:100]!r}"
                )
    if "--exc" in sys.argv:
        print("\nException texts, counted:")
        cnt = {}
        for r in rows:
            if r["out"] == "EXC":
                k = (r["reader"], re.sub(r"\d+", "N", r["detail"])[:110])
                cnt[k] = cnt.get(k, 0) + 1
        for k, v in sorted(cnt.items(), key=lambda x: -x[1]):
            print(f"  {v:5} {k[0]}: {k[1]}")


if __name__ == "__main__":
    a = sys.argv[1:]
    if a[:1] == ["--worker"]:
        worker(a[1], int(a[2]), int(a[3]), a[4])
    elif a[:1] == ["--report"]:
        report(a[1])
    elif a[:1] == ["--case"]:
        run_case(a[1], a[2], a[3])
    else:
        drive(a or list(READERS))

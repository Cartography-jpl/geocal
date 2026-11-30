# Finding 67 (fix plan 2, P9): program options that were accepted and
# ignored. A static check that every option and argument in a program's usage
# text is read by its code, and runs of the programs whose options were fixed.
import os
import re
import subprocess
import sys
from pathlib import Path

import pytest
from fixtures.require_check import require_serialize, require_vicar
from fixtures.run_bin_program import bin_dir, bin_env, run_bin

import geocal

# Names in a usage text that the code doesn't read, and why that is fine.
_NOT_READ = {
    # Which form of the command line was used is told by the arguments
    "abachd": {"no_ms", "subset"},
    "gdal_to_erdas": {"multiple_band"},
    "shelve_image": {"subset"},
    "write_image": {"subset"},
    # Options of rsm_project, in an example command in the usage text
    "mars_generate_rsm": {
        "grid_spacing",
        "map_info",
        "number_process",
        "process_number_line",
        "process_number_sample",
        "verbose",
    },
    "pomm_generate_model": {
        "grid_spacing",
        "map_info",
        "number_process",
        "process_number_line",
        "process_number_sample",
        "verbose",
        "web",
    },
}


def _usage_programs():
    res = []
    for f in sorted(bin_dir.iterdir()):
        if not f.is_file() or f.suffix in (".pdf", ".am"):
            continue
        src = f.read_text(errors="replace")
        if "docopt_simple" in src and re.search(r"usage\s*=", src):
            res.append(f.name)
    return res


@pytest.mark.parametrize("prog", _usage_programs())
def test_usage_options_read(prog):
    """Every --option and <argument> of the usage text is read as
    args.NAME (or "NAME" in args) somewhere in the program."""
    src = (bin_dir / prog).read_text(errors="replace")
    m = re.search(r"usage\s*=\s*(?:r|f)?('''|\"\"\")(.*?)\1", src, re.DOTALL)
    assert m, "no usage text found"
    text = m.group(2)
    code = src[: m.start()] + src[m.end() :]
    names = {
        o.replace("-", "_")
        for o in re.findall(r"(?<![\w-])--([a-zA-Z][\w-]*)", text)
        + re.findall(r"<([a-zA-Z][\w-]*)>", text)
    }
    used = (
        set(re.findall(r"\bargs\.([a-zA-Z_]\w*)", code))
        | set(re.findall(r"[\"'](\w+)[\"']\s+in\s+args\b", code))
        | set(re.findall(r"getattr\(args,\s*[\"'](\w+)[\"']", code))
    )
    never = names - used - {"help", "version"} - _NOT_READ.get(prog, set())
    assert not never, f"{prog}: in the usage text, never read: {sorted(never)}"


def _abachd_usage():
    src = (bin_dir / "abachd").read_text()
    return re.search(r"usage\s*=\s*'''(.*?)'''", src, re.DOTALL).group(1)


def test_abachd_pre_ms_subset():
    """abachd --pre-ms --subset: the pre-event multispectral file is
    args.pre_ms (it was read into <pres_ms>, so not used)."""
    args = geocal.docopt_simple(
        _abachd_usage(),
        argv=[
            "--pre-ms",
            "--subset",
            "1",
            "2",
            "3",
            "4",
            "pre_pan.ntf",
            "pre_ms.ntf",
            "post_pan.ntf",
            "out",
        ],
    )
    assert args.pre_ms == "pre_ms.ntf"
    assert args.post_pan == "post_pan.ntf"
    assert args.start_line == 1


def test_mars_nest_thr_res():
    """mars_nest --thr-res is passed on (it was always 10)."""
    src = (bin_dir / "mars_nest").read_text()
    assert "thr_res=args.thr_res" in src
    assert "thr_res=10.0" not in src


def _fake_program(dirname, name):
    """A program that records its arguments in <name>.args and fails."""
    d = Path(dirname)
    d.mkdir(exist_ok=True)
    f = d / name
    f.write_text(
        f"#!{sys.executable}\n"
        "import sys\n"
        f"open({str(Path(os.getcwd()) / (name + '.args'))!r}, 'w')"
        ".write('\\n'.join(sys.argv[1:]))\n"
        "sys.exit(1)\n"
    )
    f.chmod(0o755)
    return d


def test_rsm_tiepoint_grid_spacing(isolated_dir):
    """rsm_tiepoint --grid-spacing goes to rsm_project (it was never read)."""
    d = _fake_program("fake_bin", "rsm_project")
    env = bin_env()
    env["PATH"] = os.pathsep.join([str(d.absolute()), env["PATH"]])
    for opt, expect in (
        ([], "--grid-spacing=1"),
        (["--grid-spacing=10"], "--grid-spacing=10"),
    ):
        r = subprocess.run(
            [sys.executable, str(bin_dir / "rsm_tiepoint"), *opt]
            + ["img1.img", "dem.xml", "ref.img", "tpcol.xml"],
            env=env,
            capture_output=True,
            text=True,
            check=False,
        )
        # The fake rsm_project fails, so rsm_tiepoint does too
        assert r.returncode != 0
        assert expect in Path("rsm_project.args").read_text().split("\n")


@pytest.fixture
def improve_data(isolated_dir, stereo_unit_test_data):
    from rsm_improve_test import make_improve_data

    return make_improve_data(stereo_unit_test_data, False)


@require_serialize
@require_vicar
def test_rsm_improve_verbose(improve_data):
    """rsm_improve --verbose (never read; sba was always verbose)."""
    r = run_bin("rsm_improve", "img1.img", "dem.xml", "tp.xml", "out.img")
    assert "Chisq" not in r.stderr
    r = run_bin("rsm_improve", "--verbose", "img1.img", "dem.xml", "tp.xml", "out.img")
    assert "Chisq" in r.stderr


@require_serialize
@require_vicar
def test_rsm_improve_in_place(improve_data):
    """rsm_improve with the output the same file as the input updates it
    (it removed the input first, finding 153's sibling)."""
    from rsm_improve_test import check_improved

    igc, dem, tpcol = improve_data
    run_bin("rsm_improve", "img1.img", "dem.xml", "tp.xml", "img1.img")
    check_improved(igc, dem, tpcol, "img1.img", 0.01)

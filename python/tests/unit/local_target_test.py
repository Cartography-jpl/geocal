import os
import subprocess

import pytest
from fixtures.require_check import require_rsync

from geocal import (
    GeneratedOutLocalTarget,
    InLocalTarget,
    OutLocalTarget,
    OutTempDirLocalTarget,
    OutTempLocalTarget,
    XmlLocalTarget,
    makedirs_p,
)


@pytest.fixture(scope="function")
def input_local_data(isolated_dir):
    """Generate some input test data so we can check that it works."""
    fname = os.path.abspath("./test_input/temp.txt")
    makedirs_p(os.path.dirname(fname))
    with open(fname, "w") as fh:
        print("hi there", file=fh)
    yield fname


@require_rsync
def test_input_local_target(input_local_data):
    """Test a local input file target"""
    ldir = os.path.abspath("./local_directory")
    assert os.path.exists(input_local_data)
    assert not os.path.exists(ldir + input_local_data)
    ft = InLocalTarget(input_local_data, ldir)
    assert ft.exists()
    assert ft.filename() == input_local_data
    assert ft.local_filename() == ldir + input_local_data
    assert os.path.exists(input_local_data)
    assert not os.path.exists(ldir + input_local_data)
    ft.prepare()
    assert os.path.exists(ldir + input_local_data)
    ft.finish()
    assert ft.exists()
    assert os.path.exists(input_local_data)
    assert os.path.exists(ldir + input_local_data)
    ft.remove()
    assert os.path.exists(input_local_data)
    assert not os.path.exists(ldir + input_local_data)


@require_rsync
def test_input_local_target_error(input_local_data):
    """Test a local input file target when an error occurs"""
    ldir = os.path.abspath("./local_directory")
    assert os.path.exists(input_local_data)
    assert not os.path.exists(ldir + input_local_data)
    ft = InLocalTarget(input_local_data, ldir)
    assert ft.exists()
    assert ft.filename() == input_local_data
    assert ft.local_filename() == ldir + input_local_data
    assert os.path.exists(input_local_data)
    assert not os.path.exists(ldir + input_local_data)
    ft.prepare()
    assert os.path.exists(ldir + input_local_data)
    ft.finish_error()
    assert ft.exists()
    assert os.path.exists(input_local_data)
    assert os.path.exists(ldir + input_local_data)


@require_rsync
def test_output_local_target(isolated_dir):
    """Test local output file target"""
    fname = os.path.abspath("./test_output/temp.txt")
    assert not os.path.exists("./test_output")
    ft = OutLocalTarget(fname, "./local_directory")
    assert not ft.exists()
    with open(ft.local_filename(), "w") as fh:
        print("hi there", file=fh)
    assert os.path.exists("./local_directory" + fname + ".generating")
    assert not os.path.exists(fname)
    assert not ft.exists()
    ft.finish()
    assert os.path.exists("./local_directory" + fname)
    assert os.path.exists(fname)
    assert ft.exists()
    ft.remove()
    assert not os.path.exists("./local_directory" + fname)
    assert not os.path.exists(fname)


@require_rsync
def test_output_local_target_error(isolated_dir):
    """Test a local output file target when an error occurs"""
    fname = os.path.abspath("./test_output/temp.txt")
    assert not os.path.exists("./test_output")
    ft = OutLocalTarget(fname, "./local_directory")
    assert not ft.exists()
    with open(ft.local_filename(), "w") as fh:
        print("hi there", file=fh)
    assert os.path.exists("./local_directory" + fname + ".generating")
    assert not os.path.exists(fname)
    assert not ft.exists()
    ft.finish_error()
    assert os.path.exists("./local_directory" + fname + ".error")
    assert os.path.exists(fname + ".error")
    assert not ft.exists()


@require_rsync
def test_output_temp_local_target(isolated_dir):
    """Test local output file target"""
    fname = os.path.abspath("./test_output/temp.txt")
    assert not os.path.exists("./test_output")
    ft = OutTempLocalTarget(fname, "./local_directory")
    assert not ft.exists()
    with open(ft.local_filename(), "w") as fh:
        print("hi there", file=fh)
    assert os.path.exists("./local_directory" + fname + ".generating")
    assert not os.path.exists(fname)
    assert not ft.exists()
    ft.finish()
    assert os.path.exists("./local_directory" + fname)
    # Check that real file never is created
    assert not os.path.exists(fname)
    assert ft.exists()
    ft.remove_temporary()
    assert not os.path.exists("./local_directory" + fname)
    assert not ft.exists()
    with open(ft.local_filename(), "w") as fh:
        print("hi there", file=fh)
    assert os.path.exists("./local_directory" + fname + ".generating")
    ft.remove()
    assert not os.path.exists("./local_directory" + fname + ".generating")


@require_rsync
def test_output_temp_dir_local_target(isolated_dir):
    """Test local output file target"""
    fname = os.path.abspath("./test_output/dir")
    bname = "./local_directory/" + os.path.dirname(os.path.dirname(fname))
    assert not os.path.exists(bname + "/test_output/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_error/dir/test.txt")
    ft = OutTempDirLocalTarget("test_output/dir", "./local_directory")
    assert not ft.exists()
    makedirs_p(ft.local_filename())
    with open(ft.local_filename() + "/test.txt", "w") as fh:
        print("hi there", file=fh)
    assert not os.path.exists(bname + "/test_output/dir/test.txt")
    assert os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_error/dir/test.txt")
    assert not ft.exists()
    ft.finish()
    assert os.path.exists(bname + "/test_output/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_error/dir/test.txt")
    assert ft.exists()
    ft.remove_temporary()
    assert not os.path.exists(bname + "/test_output/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_error/dir/test.txt")
    assert not ft.exists()


@require_rsync
def test_output_temp_dir_local_target_error(isolated_dir):
    """Test local output file target"""
    fname = os.path.abspath("./test_output/dir")
    bname = "./local_directory/" + os.path.dirname(os.path.dirname(fname))
    assert not os.path.exists(bname + "/test_output/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_error/dir/test.txt")
    ft = OutTempDirLocalTarget("test_output/dir", "./local_directory")
    assert not ft.exists()
    makedirs_p(ft.local_filename())
    with open(ft.local_filename() + "/test.txt", "w") as fh:
        print("hi there", file=fh)
    assert not os.path.exists(bname + "/test_output/dir/test.txt")
    assert os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_error/dir/test.txt")
    assert not ft.exists()
    ft.finish_error()
    assert not os.path.exists(bname + "/test_output/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert os.path.exists(bname + "/test_output_error/dir/test.txt")
    assert not ft.exists()
    ft.remove_temporary()
    assert not os.path.exists(bname + "/test_output/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_generating/dir/test.txt")
    assert not os.path.exists(bname + "/test_output_error/dir/test.txt")
    assert not ft.exists()


# This was copied over from MSPI. We can't actually do this test here since
# we don't have all the support stuff. I'll leave this here, but we really
# need some other test here.
# from .l1b2_igc_task import L1b2IgcTask
# from geocal import read_shelve
# def test_xml_local_target(task_with_l1b1_test,
#                          test_version_info, test_target_info, cache_result):
# We have a number of sequences and view here. Just pick the
# first one to run.
#    views = test_target_info.views(test_target_info.sequence_numbers()[0])
#    tsk = L1b2IgcTask(views, test_version_info, cache_result=cache_result)
#    tsk.run_pipeline(skip_cleanup_on_error=True)
#    igc_fname = tsk.igc.filename()
#    ft = XmlLocalTarget(igc_fname, "./local_directory")
#    igc = read_shelve(ft.filename())
#    ft.prepare()
#    igc = read_shelve(ft.local_filename())


def _write(fname, text="hi there"):
    makedirs_p(os.path.dirname(os.path.abspath(fname)))
    with open(fname, "w") as fh:
        print(text, file=fh)


def test_in_local_target_no_local_directory(input_local_data):
    """Without a local directory, this acts like a plain file target"""
    ft = InLocalTarget(input_local_data, None)
    assert ft.local_filename() == input_local_data
    assert ft.filename() == input_local_data
    ft.prepare()
    assert ft.exists()
    assert not ft.error_exists()
    # Removing doesn't remove the real file, since local name == real name
    ft.remove()
    assert os.path.exists(input_local_data)
    # Missing file
    ft2 = InLocalTarget(input_local_data + ".missing", None)
    assert not ft2.exists()


def test_in_local_target_error_exists(input_local_data):
    ft = InLocalTarget(input_local_data, None)
    assert not ft.error_exists()
    _write(input_local_data + ".error")
    assert ft.error_exists()


@require_rsync
def test_in_local_target_prepare_idempotent(input_local_data):
    """Preparing again doesn't overwrite an existing local copy"""
    ldir = os.path.abspath("./local_directory")
    ft = InLocalTarget(input_local_data, ldir)
    ft.prepare()
    _write(ft.local_filename(), "changed")
    ft.prepare()
    with open(ft.local_filename()) as fh:
        assert fh.read().strip() == "changed"


@require_rsync
def test_in_local_target_follows_links(input_local_data):
    """A link in the source is copied as the real file"""
    link = os.path.abspath("./link.txt")
    os.symlink(input_local_data, link)
    ft = InLocalTarget(link, os.path.abspath("./local_directory"))
    ft.prepare()
    assert os.path.isfile(ft.local_filename())
    assert not os.path.islink(ft.local_filename())
    with open(ft.local_filename()) as fh:
        assert fh.read().strip() == "hi there"


@require_rsync
def test_in_local_target_missing_file(isolated_dir):
    """Preparing a file that doesn't exist is an error"""
    ft = InLocalTarget("./not_there.txt", os.path.abspath("./local_directory"))
    assert not ft.exists()
    with pytest.raises(subprocess.CalledProcessError):
        ft.prepare()


def test_out_local_target_no_local_directory(isolated_dir):
    fname = os.path.abspath("./test_output/temp.txt")
    ft = OutLocalTarget(fname, None)
    assert ft.local_filename() == fname + ".generating"
    _write(ft.local_filename())
    assert not ft.exists()
    ft.finish()
    assert ft.exists()
    assert not os.path.exists(fname + ".generating")
    with open(fname) as fh:
        assert fh.read().strip() == "hi there"
    ft.remove()
    assert not ft.exists()


def test_out_local_target_no_local_directory_error(isolated_dir):
    fname = os.path.abspath("./test_output/temp.txt")
    ft = OutLocalTarget(fname, None)
    # No file generated, silently ignored
    ft.finish_error()
    assert not ft.error_exists()
    _write(ft.local_filename())
    ft.finish_error()
    assert ft.error_exists()
    assert not ft.exists()
    ft.remove()
    assert not ft.error_exists()


@require_rsync
def test_out_local_target_error_without_file(isolated_dir):
    ft = OutLocalTarget(os.path.abspath("./test_output/temp.txt"), "./local_directory")
    ft.finish_error()
    assert not ft.error_exists()


@require_rsync
def test_out_local_target_remove_error(isolated_dir):
    fname = os.path.abspath("./test_output/temp.txt")
    ft = OutLocalTarget(fname, "./local_directory")
    _write(ft.local_filename())
    ft.finish_error()
    assert ft.error_exists()
    ft.remove()
    assert not ft.error_exists()
    assert not os.path.exists("./local_directory" + fname + ".error")


@require_rsync
def test_out_local_target_extension(isolated_dir):
    ft = OutLocalTarget(
        os.path.abspath("./test_output/temp.txt"),
        "./local_directory",
        generating_extension=".tmp",
    )
    assert ft.local_filename().endswith("temp.txt.tmp")


def test_out_temp_local_target_error(isolated_dir):
    fname = os.path.abspath("./test_output/temp.txt")
    ft = OutTempLocalTarget(fname, "./local_directory")
    assert ft.filename() == fname
    # Nothing generated yet, finish_error ignores this
    ft.finish_error()
    assert not ft.error_exists()
    _write(ft.local_filename())
    ft.finish_error()
    assert ft.error_exists()
    assert not ft.exists()
    ft.remove_temporary()
    assert not ft.error_exists()


def test_out_temp_dir_local_target_misc(isolated_dir):
    ft = OutTempDirLocalTarget("test_output/dir", "./local_directory")
    assert ft.filename() == "test_output_dir".replace(
        "test_output_dir", os.path.dirname(os.path.abspath("test_output/dir")) + "_dir"
    )
    makedirs_p(ft.local_filename())
    _write(ft.local_filename() + "/test.txt")
    ft.finish()
    assert ft.exists()
    assert not ft.error_exists()
    ft.remove()
    assert not ft.exists()
    assert not os.path.exists(ft.local_filename())
    # finish_error when nothing was generated is ignored
    ft.finish_error()
    assert not ft.exists()


def test_generated_out_local_target_no_local_directory(isolated_dir):
    fname = os.path.abspath("./test_output/stem.dat")
    ft = GeneratedOutLocalTarget(fname, None)
    assert ft.filename() == fname
    assert ft.local_filename() == os.path.abspath("./test_output/stem_generating.dat")
    assert not ft.exists()
    _write(ft.local_filename())
    ft.finish()
    assert ft.exists()
    assert not os.path.exists(ft.local_filename())
    ft.remove()
    assert not ft.exists()


def test_generated_out_local_target_error_no_local_directory(isolated_dir):
    fname = os.path.abspath("./test_output/stem.dat")
    ft = GeneratedOutLocalTarget(fname, None, generating_name="gen.tmp")
    assert ft.local_filename() == "gen.tmp"
    # Missing file is ignored
    ft.finish_error()
    assert not ft.error_exists()
    ft = GeneratedOutLocalTarget(fname, None)
    _write(ft.local_filename())
    ft.finish_error()
    assert ft.error_exists()
    ft.remove()
    assert not ft.error_exists()


@require_rsync
def test_generated_out_local_target(isolated_dir):
    fname = os.path.abspath("./test_output/stem.dat")
    ldir = os.path.abspath("./local_directory")
    ft = GeneratedOutLocalTarget(fname, ldir)
    assert ft.local_filename() == ldir + os.path.abspath(
        "./test_output/stem_generating.dat"
    )
    _write(ft.local_filename())
    assert not ft.exists()
    ft.finish()
    assert ft.exists()
    assert os.path.exists(ldir + fname)
    ft.remove()
    assert not ft.exists()
    assert not os.path.exists(ldir + fname)
    # Error path
    _write(ft.local_filename())
    ft.finish_error()
    assert ft.error_exists()
    assert os.path.exists(ldir + fname + ".error")
    ft.remove()
    assert not ft.error_exists()
    assert not os.path.exists(ldir + fname + ".error")


def _write_xml(fname, referenced):
    with open(fname, "w") as fh:
        fh.write("<root>\n")
        fh.writelines(f"  <item>{r}</item>\n" for r in referenced)
        fh.write("  <other>not a file</other>\n  <rel>./missing.dat</rel>\n</root>\n")


def test_xml_local_target_no_local_directory(isolated_dir):
    _write_xml("a.xml", [])
    ft = XmlLocalTarget("a.xml", None)
    assert ft.local_filename() == ft.filename() == os.path.abspath("a.xml")
    ft.prepare()
    assert ft.exists()
    assert not ft.error_exists()
    ft.remove()
    assert not ft.exists()


@require_rsync
def test_xml_local_target(isolated_dir):
    """The xml file and the files it refers to are copied locally"""
    makedirs_p("data/sub")
    _write("data/sub/support.dat", "support")
    _write("data/other.dat", "other")
    _write_xml("data/a.xml", ["./sub/support.dat", "../data/other.dat"])
    ldir = os.path.abspath("./local_directory")
    ft = XmlLocalTarget("data/a.xml", ldir)
    cwd = os.getcwd()
    ft.prepare()
    # Directory is restored after prepare
    assert os.getcwd() == cwd
    assert os.path.exists(ft.local_filename())
    assert ft.local_filename() == ldir + os.path.abspath("data/a.xml")
    assert os.path.exists(ldir + os.path.abspath("data/sub/support.dat"))
    assert os.path.exists(ldir + os.path.abspath("data/other.dat"))
    # The missing file and the plain string are ignored, no error
    assert not os.path.exists(ldir + os.path.abspath("data/missing.dat"))
    ft.remove()
    assert not os.path.exists("data/a.xml")
    assert os.path.exists("data/sub/support.dat")

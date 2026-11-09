import functools
from pathlib import Path

from fixtures.require_check import require_serialize
from fixtures.run_bin_program import run_bin

import geocal


def _make_job():
    # Job is a function with no arguments, written in a shelve file as
    # job_<index>. Here it writes a file we can check.
    return functools.partial(Path.write_text, Path("job_output.txt"), "job ran")


@require_serialize
def test_shelve_job_run_command_line(isolated_dir):
    geocal.write_shelve("jobs.db:job_3", _make_job())
    r = run_bin("shelve_job_run", "jobs.db", "3")
    assert "Starting job 3 from jobs.db" in r.stdout
    assert "Done with job 3 from jobs.db" in r.stdout
    assert Path("job_output.txt").read_text() == "job ran"


@require_serialize
def test_shelve_job_run_environment(isolated_dir, monkeypatch):
    """Under torque the file and index come from the environment"""
    geocal.write_shelve("jobs.db:job_2", _make_job())
    monkeypatch.setenv("SHELVE_DATABASE_FILE", "jobs.db")
    monkeypatch.setenv("PBS_ARRAYID", "2")
    r = run_bin("shelve_job_run")
    assert "Starting job 2 from jobs.db" in r.stdout
    assert Path("job_output.txt").read_text() == "job ran"


@require_serialize
def test_shelve_job_run_missing_job(isolated_dir):
    geocal.write_shelve("jobs.db:job_1", _make_job())
    r = run_bin("shelve_job_run", "jobs.db", "7", check=False)
    assert r.returncode != 0
    assert not Path("job_output.txt").exists()

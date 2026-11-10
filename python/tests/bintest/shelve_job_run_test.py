import functools
import pickle
from pathlib import Path

from fixtures.require_check import require_serialize
from fixtures.run_bin_program import run_bin


def _write_job(index):
    Path("jobs").mkdir(exist_ok=True)
    with open(f"jobs/job_{index}.pkl", "wb") as fh:
        pickle.dump(_make_job(), fh)


def _make_job():
    # Job is a function with no arguments, pickled in a job directory as
    # job_<index>.pkl. Here it writes a file we can check.
    return functools.partial(Path.write_text, Path("job_output.txt"), "job ran")


@require_serialize
def test_shelve_job_run_command_line(isolated_dir):
    _write_job(3)
    r = run_bin("shelve_job_run", "jobs", "3")
    assert "Starting job 3 from jobs" in r.stdout
    assert "Done with job 3 from jobs" in r.stdout
    assert Path("job_output.txt").read_text() == "job ran"


@require_serialize
def test_shelve_job_run_environment(isolated_dir, monkeypatch):
    """Under torque the file and index come from the environment"""
    _write_job(2)
    monkeypatch.setenv("SHELVE_JOB_DIR", "jobs")
    monkeypatch.setenv("PBS_ARRAYID", "2")
    r = run_bin("shelve_job_run")
    assert "Starting job 2 from jobs" in r.stdout
    assert Path("job_output.txt").read_text() == "job ran"


@require_serialize
def test_shelve_job_run_old_environment_name(isolated_dir, monkeypatch):
    _write_job(2)
    monkeypatch.setenv("SHELVE_DATABASE_FILE", "jobs")
    monkeypatch.setenv("PBS_ARRAYID", "2")
    run_bin("shelve_job_run")
    assert Path("job_output.txt").read_text() == "job ran"


@require_serialize
def test_shelve_job_run_missing_job(isolated_dir):
    _write_job(1)
    r = run_bin("shelve_job_run", "jobs", "7", check=False)
    assert r.returncode != 0
    assert not Path("job_output.txt").exists()

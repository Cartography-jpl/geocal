from pathlib import Path

from fixtures.run_bin_program import run_bin

import geocal


def test_job_database_check_and_run(isolated_dir):
    """Queue a job, then run the program that checks the queue and runs it"""
    jdb = geocal.JobDatabase("jobs.db")
    jid = jdb.add_job(
        "job_dir",
        "user",
        "key",
        "queue.log",
        ["sh", "-c", "echo hello from job"],
        start_if_available=False,
    )
    assert jdb[jid]["status"] == "queued"
    jdb.close()
    run_bin("job_database_check_and_run", "jobs.db", "run.log")
    jdb = geocal.JobDatabase("jobs.db")
    assert jdb[jid]["status"] == "success"
    # The output of the job goes to job.log in the working directory
    assert Path("job_dir/job.log").read_text().strip() == "hello from job"
    log = Path("run.log").read_text()
    assert "checking for job to run" in log
    assert f"Job {jid} ran successfully" in log
    assert "done" in log


def test_job_database_check_and_run_failure(isolated_dir):
    """A job that fails should be marked as a failure, but the program itself
    still exits normally."""
    jdb = geocal.JobDatabase("jobs.db")
    jid = jdb.add_job(
        "job_dir", "user", "key", "queue.log", ["false"], start_if_available=False
    )
    jdb.close()
    run_bin("job_database_check_and_run", "jobs.db", "run.log")
    jdb = geocal.JobDatabase("jobs.db")
    assert jdb[jid]["status"] == "failure"
    assert f"Job {jid} failed" in Path("run.log").read_text()


def test_job_database_check_and_run_empty(isolated_dir):
    """With nothing queued, the program just logs and exits"""
    geocal.JobDatabase("jobs.db").close()
    run_bin("job_database_check_and_run", "jobs.db", "run.log")
    assert "done" in Path("run.log").read_text()

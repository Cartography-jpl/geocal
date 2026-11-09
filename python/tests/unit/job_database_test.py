import os
import pickle
import signal

import pytest

from geocal import JobDatabase, job_database


def test_job_database(isolated_dir):
    jdb = JobDatabase("test.db")
    for jid in list(jdb.keys()):
        del jdb[jid]
    jid = jdb.add_job(
        "job_database_dir",
        "user",
        "key",
        "job_database.log",
        ["ls"],
        start_if_available=False,
    )
    assert jdb.check_and_run()
    assert jdb[jid]["status"] == "success"
    assert jdb.get_by_key("key")["status"] == "success"


def test_handle_running_job(isolated_dir):
    jdb = JobDatabase("test.db")
    for jid in list(jdb.keys()):
        del jdb[jid]
    jid_running = jdb.add_job(
        "job_database_dir",
        "user",
        "key",
        "job_database.log",
        ["ls"],
        start_if_available=False,
    )
    jdb.set_status(jid_running, "running")
    _ = jdb.add_job(
        "job_database_dir",
        "user",
        "key",
        "job_database.log",
        ["ls"],
        start_if_available=False,
    )
    assert not jdb.check_and_run()


def test_handle_interrupted_job(isolated_dir):
    jdb = JobDatabase("test.db")
    for jid in list(jdb.keys()):
        del jdb[jid]
    jid_running = jdb.add_job(
        "job_database_dir",
        "user",
        "key",
        "job_database.log",
        ["ls"],
        start_if_available=False,
    )
    jdb.set_status(jid_running, "running")
    # Fake a PID no longer running
    jdb.db.execute("update job_status set pid=-1 where job_id=?", (jid_running,))
    jdb.db.commit()
    jid_could_run = jdb.add_job(
        "job_database_dir",
        "user",
        "key",
        "job_database.log",
        ["ls"],
        start_if_available=False,
    )
    assert jdb.check_and_run()
    assert jdb[jid_running]["status"] == "interrupted"
    assert jdb[jid_could_run]["status"] == "success"


def test_handle_failed_job(isolated_dir):
    jdb = JobDatabase("test.db")
    for jid in list(jdb.keys()):
        del jdb[jid]
    jid = jdb.add_job(
        "job_database_dir",
        "user",
        "key",
        "job_database.log",
        ["ls", "--bad-argument"],
        start_if_available=False,
    )
    assert jdb.check_and_run()
    assert jdb[jid]["status"] == "failure"


_abcd_data = "/raid10/sba_gold/mali_cosi/"
require_abcd_data = pytest.mark.skipif(
    not os.path.exists(_abcd_data), reason=f"need WorldView data in {_abcd_data}"
)


@require_abcd_data
def test_abcd_job(isolated_dir):
    jdb = JobDatabase("test.db")
    jdb.abcd_job(
        "mali_cosi_sub",
        "user",
        "key",
        "job_database.log",
        "/raid10/sba_gold/mali_cosi/12MAR10105443-P1BS-052683561010_04_P007.NTF",
        "/raid10/sba_gold/mali_cosi/13FEB26104346-P1BS-500058150010_01_P002.NTF",
        number_process=24,
        subset=[10000, 10000, 1000, 1000],
    )


@require_abcd_data
def test_abcd_no_imd_job(isolated_dir):
    """copied data local, but don't have IMD file. Make sure we still work."""
    jdb = JobDatabase("test.db")
    jdb.abcd_job(
        "mali_cosi_sub",
        "user",
        "key",
        "job_database.log",
        "12MAR10105443-P1BS-052683561010_04_P007.NTF",
        "13FEB26104346-P1BS-500058150010_01_P002.NTF",
        number_process=24,
        subset=[10000, 10000, 1000, 1000],
    )


def _job_cmd(jdb, jid):
    return pickle.loads(jdb[jid]["job_to_run"])


def test_add_job_log_and_fields(isolated_dir):
    jdb = JobDatabase("test.db")
    jid = jdb.add_job(
        "rel_dir", "me", "k1", "log.txt", ["echo", "hi"], start_if_available=False
    )
    r = jdb[jid]
    assert r["working_directory"] == os.path.abspath("rel_dir")
    assert r["user"] == "me"
    assert r["key"] == "k1"
    assert r["status"] == "queued"
    assert r["pid"] is None
    assert r["job_start_time"] is None
    assert _job_cmd(jdb, jid) == ["echo", "hi"]
    with open("log.txt") as fh:
        assert f"Added job {jid} to the job queue" in fh.read()
    assert jid in list(jdb.keys())


def test_check_and_run_output(isolated_dir):
    """Output of the job goes to job.log in the working directory"""
    jdb = JobDatabase("test.db")
    jid = jdb.add_job(
        "wd", "u", "k", "log.txt", ["echo", "hello job"], start_if_available=False
    )
    assert jdb.check_and_run()
    with open("wd/job.log") as fh:
        assert fh.read().strip() == "hello job"
    # pid and start time cleared at finish
    assert jdb[jid]["pid"] is None
    # Nothing left in the queue
    assert not jdb.check_and_run()


def test_jobs_run_in_order(isolated_dir):
    jdb = JobDatabase("test.db")
    ids = [
        jdb.add_job(
            f"wd{i}", "u", f"k{i}", "log.txt", ["true"], start_if_available=False
        )
        for i in range(3)
    ]
    for n, jid in enumerate(ids):
        assert jdb.check_and_run()
        assert [jdb[j]["status"] for j in ids] == ["success"] * (n + 1) + ["queued"] * (
            2 - n
        )
    assert not jdb.check_and_run()


def test_missing_job():
    jdb = JobDatabase(":memory:")
    with pytest.raises(KeyError):
        jdb[5]
    with pytest.raises(KeyError):
        jdb.get_by_key("nothing")


def test_delete_job(isolated_dir):
    jdb = JobDatabase("test.db")
    jid = jdb.add_job("wd", "u", "k", "log.txt", ["true"], start_if_available=False)
    del jdb[jid]
    assert jid not in list(jdb.keys())
    with pytest.raises(KeyError):
        jdb[jid]


def test_set_status(isolated_dir):
    jdb = JobDatabase("test.db")
    jid = jdb.add_job("wd", "u", "k", "log.txt", ["true"], start_if_available=False)
    jdb.set_status(jid, "running")
    r = jdb[jid]
    assert r["status"] == "running"
    assert r["pid"] == os.getpid()
    assert r["job_start_time"] is not None
    jdb.set_status(jid, "failure")
    r = jdb[jid]
    assert r["status"] == "failure"
    assert r["pid"] is None
    assert r["job_start_time"] is None


def test_running_job_with_live_pid_blocks(isolated_dir):
    """A running job whose process exists (this one) means nothing starts"""
    jdb = JobDatabase("test.db")
    j1 = jdb.add_job("wd", "u", "k1", "log.txt", ["true"], start_if_available=False)
    j2 = jdb.add_job("wd", "u", "k2", "log.txt", ["true"], start_if_available=False)
    jdb.set_status(j1, "running")
    assert not jdb.check_and_run()
    assert jdb[j1]["status"] == "running"
    assert jdb[j2]["status"] == "queued"


def test_persistent(isolated_dir):
    """Data survives closing and reopening"""
    jdb = JobDatabase("test.db")
    jid = jdb.add_job("wd", "u", "k", "log.txt", ["true"], start_if_available=False)
    jdb.close()
    assert jdb.db is None
    jdb.close()
    jdb2 = JobDatabase("test.db")
    assert jdb2[jid]["key"] == "k"


def test_signal_handler_marks_interrupted(isolated_dir):
    """The handler installed while a job runs marks the job as interrupted"""
    jdb = JobDatabase("test.db")
    jid = jdb.add_job(
        "wd", "u", "k", "log.txt", ["sleep", "0"], start_if_available=False
    )
    jdb.set_status(jid, "running")
    # Pretend we are in the middle of running this job
    job_database.db_save = jdb.db
    job_database.job_id_save = jid
    try:
        job_database._signal_handle(signal.SIGTERM, None)
        assert jdb[jid]["status"] == "interrupted"
        assert jdb[jid]["pid"] is None
        job_database.db_save = None
        # Without a database it does nothing
        job_database._signal_handle(signal.SIGTERM, None)
    finally:
        job_database.db_save = None
        job_database.job_id_save = None


def test_signal_handlers_restored(isolated_dir):
    before = {
        s: signal.getsignal(s)
        for s in (signal.SIGHUP, signal.SIGINT, signal.SIGQUIT, signal.SIGTERM)
    }
    jdb = JobDatabase("test.db")
    jdb.add_job("wd", "u", "k", "log.txt", ["true"], start_if_available=False)
    assert jdb.check_and_run()
    for s, h in before.items():
        assert signal.getsignal(s) == h


def test_abcd_job_command(isolated_dir):
    jdb = JobDatabase("test.db")
    # Pan only
    jid = jdb.abcd_job(
        "wd", "u", "k1", "log.txt", "pre.ntf", "post.ntf", start_if_available=False
    )
    cmd = _job_cmd(jdb, jid)
    assert cmd[0] == "abachd"
    assert "--no-ms" in cmd
    assert "--diagnostic" in cmd
    assert "--verbose" in cmd
    assert "--resolution=0.500000" in cmd
    assert "--number-process=1" in cmd
    assert cmd[-3:] == ["pre.ntf", "post.ntf", "wd"]
    assert not any(c.startswith("--dem-file") for c in cmd)
    assert "--subset" not in cmd
    # Pre ms
    jid = jdb.abcd_job(
        "wd",
        "u",
        "k2",
        "log.txt",
        "pre.ntf",
        "post.ntf",
        pre_ms="prems.ntf",
        subset=[1, 2, 3, 4],
        resolution=2.0,
        number_process=4,
        dem_file="dem.img",
        start_if_available=False,
    )
    cmd = _job_cmd(jdb, jid)
    assert "--pre-ms" in cmd
    assert "--no-ms" not in cmd
    i = cmd.index("--subset")
    assert cmd[i + 1 : i + 5] == ["1", "2", "3", "4"]
    assert "--resolution=2.000000" in cmd
    assert "--number-process=4" in cmd
    assert "--dem-file=dem.img" in cmd
    assert cmd[-4:] == ["pre.ntf", "prems.ntf", "post.ntf", "wd"]
    # Post ms
    jid = jdb.abcd_job(
        "wd",
        "u",
        "k3",
        "log.txt",
        "pre.ntf",
        "post.ntf",
        post_ms="postms.ntf",
        start_if_available=False,
    )
    cmd = _job_cmd(jdb, jid)
    assert "--no-ms" not in cmd
    assert "--pre-ms" not in cmd
    assert cmd[-4:] == ["pre.ntf", "post.ntf", "postms.ntf", "wd"]

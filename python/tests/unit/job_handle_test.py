import os
import sys
import time

import pytest

from geocal import JobDependent, JobHandle


class Sleeper(JobHandle):
    """Job that writes a file after a delay, and exits with the given code"""

    def __init__(self, fname=None, delay=0.0, exit_code=0):
        super().__init__()
        self.fname = fname
        self.delay = delay
        self.exit_code = exit_code

    def run(self):
        time.sleep(self.delay)
        if self.fname:
            with open(self.fname, "w") as fh:
                fh.write("done\n")
        sys.exit(self.exit_code)


class Dependent(JobDependent):
    def __init__(self, depend_on, fname, require=None):
        super().__init__(depend_on)
        self.fname = fname
        self.require = require

    def run(self):
        # Record whether the file we depend on was there when we started
        with open(self.fname, "w") as fh:
            fh.write("yes" if self.require and os.path.exists(self.require) else "no")


@pytest.fixture(autouse=True)
def clean_pool():
    """Make sure we start and end without any left over jobs"""
    JobHandle.pool.clear()
    yield
    for p in list(JobHandle.pool.values()):
        if p.is_alive():
            p.terminate()
    JobHandle.pool.clear()


def test_job_ids_increase():
    a = JobHandle()
    b = JobHandle()
    assert b.job_id == a.job_id + 1
    assert a.daemon
    assert not a.is_done


def test_run_and_wait_all(isolated_dir):
    jobs = [Sleeper(f"out{i}.txt", 0.05) for i in range(3)]
    for j in jobs:
        j.start()
    assert len(JobHandle.pool) == 3
    JobHandle.wait_all_done()
    assert len(JobHandle.pool) == 0
    for i in range(3):
        assert os.path.exists(f"out{i}.txt")
    assert all(j.is_done for j in jobs)


def test_join(isolated_dir):
    j = Sleeper("out.txt", 0.05)
    j.start()
    j.join()
    assert j.is_done
    assert os.path.exists("out.txt")
    # Joining again does nothing
    j.join()


def test_join_failure():
    j = Sleeper(None, 0.0, exit_code=3)
    j.start()
    with pytest.raises(RuntimeError, match="Child process failed"):
        j.join()


def test_wait_failure():
    j = Sleeper(None, 0.0, exit_code=1)
    j.start()
    with pytest.raises(RuntimeError, match="Child process failed"):
        JobHandle.wait_all_done()


def test_done_observer():
    seen = []

    class Watcher(JobHandle):
        def process_is_done(self, process):
            seen.append(process)

    w = Watcher()
    j = Sleeper(None, 0.0)
    j.add_done_observer(w)
    j.start()
    JobHandle.wait_all_done()
    assert seen == [j]


def test_pool_limit(isolated_dir, monkeypatch):
    """With maxpool jobs running, starting another waits for one to finish"""
    monkeypatch.setattr(JobHandle, "maxpool", 1)
    j1 = Sleeper("o1.txt", 0.2)
    j1.start()
    j2 = Sleeper("o2.txt", 0.0)
    # Constructing j2 blocked until j1 had finished
    assert os.path.exists("o1.txt")
    assert j1.is_done
    j2.start()
    JobHandle.wait_all_done()
    assert os.path.exists("o2.txt")


def test_job_dependent(isolated_dir):
    first = Sleeper("first.txt", 0.1)
    second = Dependent([first], "second.txt", require="first.txt")
    first.start()
    assert not second.is_alive()
    JobHandle.wait_all_done()
    # Starting is triggered by first finishing, then wait for second too
    JobHandle.wait_all_done()
    with open("second.txt") as fh:
        assert fh.read() == "yes"


def test_job_dependent_two_parents(isolated_dir):
    a = Sleeper("a.txt", 0.05)
    b = Sleeper("b.txt", 0.3)
    Dependent([a, b], "c.txt", require="b.txt")
    a.start()
    b.start()
    JobHandle.wait_all_done()
    JobHandle.wait_all_done()
    # c only ran after both finished
    with open("c.txt") as fh:
        assert fh.read() == "yes"


def test_run_if_needed(isolated_dir):
    # File exists: marked done, not started
    with open("exists.txt", "w") as fh:
        fh.write("x")
    d = Dependent([], "d1.txt")
    d.run_if_needed("exists.txt")
    assert d.is_done
    assert not d.is_alive()
    assert not os.path.exists("d1.txt")
    # File missing: runs
    d2 = Dependent([], "d2.txt")
    d2.run_if_needed("missing.txt")
    JobHandle.wait_all_done()
    assert os.path.exists("d2.txt")
    # None also means run
    d3 = Dependent([], "d3.txt")
    d3.run_if_needed(None)
    JobHandle.wait_all_done()
    assert os.path.exists("d3.txt")

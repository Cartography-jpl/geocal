import os

from geocal import TempDir, in_tempdir, run_in_tempdir


def test_tempdir():
    t = TempDir(prefix="tdtest")
    name = t.name
    assert os.path.isdir(name)
    assert name in str(t)
    with open(os.path.join(name, "f"), "w") as fh:
        fh.write("x")
    t.dissolve()
    assert not os.path.exists(name)
    assert str(t) == "dissolved temporary directory"
    t.dissolve()  # second dissolve is harmless


def test_tempdir_context_manager():
    with TempDir() as t:
        name = t.name
        assert os.path.isdir(name)
    assert not os.path.exists(name)


def test_in_tempdir():
    cwd = os.getcwd()
    with in_tempdir() as t:
        assert os.path.realpath(os.getcwd()) == os.path.realpath(t.name)
    assert os.getcwd() == cwd
    assert not os.path.exists(t.name)


def test_run_in_tempdir():
    cwd = os.getcwd()
    seen = []

    @run_in_tempdir()
    def f(x):
        seen.append(os.getcwd())
        return x + 1

    assert f(1) == 2
    assert f(2) == 3
    assert seen[0] != seen[1]
    assert not os.path.exists(seen[0])
    assert os.getcwd() == cwd

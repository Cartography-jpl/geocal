import os
import pickle

import pytest

from geocal import docopt_simple

usage = """
Usage: my_test [options] <in1> <in2> <out>
       my_test -h | --help
       my_test --version

This is a simple test.

Options:
  -h --help
     Print out help
  --my-int=n
     A integer argument [default: 1]
  --my_underscore
     A argument with a underscore
  --my-string=s
     A string argument [default: ]
  --my-float=f
     A float argument
  -v --version
     Print program version
"""


def test_docopt_simple():
    """Test of docopt_simple"""
    d = docopt_simple(usage, argv=["a1", "a2", "o3"])
    assert "in1" in d
    assert "foo" not in d
    assert d.in1 == "a1"
    assert d.in2 == "a2"
    assert d.out == "o3"
    assert not d.my_underscore
    d2 = docopt_simple(usage, argv=["--my_underscore", "a1", "a2", "o3"])
    assert d2.my_underscore
    assert d.my_string == ""
    d2 = docopt_simple(usage, argv=["--my-string=foo", "a1", "a2", "o3"])
    assert d2.my_string == "foo"
    assert d.my_int == 1
    d2 = docopt_simple(usage, argv=["--my-int=+10", "a1", "a2", "o3"])
    assert d2.my_int == 10
    d2 = docopt_simple(usage, argv=["--my-int=-21", "a1", "a2", "o3"])
    assert d2.my_int == -21
    d2 = docopt_simple(usage, argv=["--my-float=1.2", "a1", "a2", "o3"])
    assert d2.my_float == 1.2
    d2 = docopt_simple(usage, argv=["--my-float=+1.2", "a1", "a2", "o3"])
    assert d2.my_float == 1.2
    d2 = docopt_simple(usage, argv=["--my-float=-1.2", "a1", "a2", "o3"])
    assert d2.my_float == -1.2
    d2 = docopt_simple(usage, argv=["--my-float=-1.", "a1", "a2", "o3"])
    assert d2.my_float == -1.0
    d2 = docopt_simple(usage, argv=["--my-float=.3", "a1", "a2", "o3"])
    assert d2.my_float == 0.3
    d2 = docopt_simple(usage, argv=["--my-float=1e3", "a1", "a2", "o3"])
    assert d2.my_float == 1e3


def test_docopt_simple_pickle():
    """Test of docopt_simple pickling"""
    d = docopt_simple(usage, argv=["a1", "a2", "o3"])
    t = pickle.dumps(d, pickle.HIGHEST_PROTOCOL)
    d2 = pickle.loads(t)
    assert d2.in1 == "a1"
    assert d2.in2 == "a2"
    assert d2.out == "o3"


def test_getattr_key_forms():
    """Attributes are found as name, <name>, --name or --name with - for _"""
    d = docopt_simple(usage, argv=["a1", "a2", "o3"])
    assert d.in1 == "a1"  # <in1>
    assert d.my_int == 1  # --my-int
    assert "my_int" in d
    assert "my-int" in d  # --my-int directly
    assert "help" in d
    with pytest.raises(AttributeError):
        _ = d.not_there


def test_bad_arguments_exit():
    with pytest.raises(SystemExit):
        docopt_simple(usage, argv=["only_one"])


def test_help_and_version(capsys):
    with pytest.raises(SystemExit):
        docopt_simple(usage, argv=["--help"])
    assert "This is a simple test." in capsys.readouterr().out
    with pytest.raises(SystemExit):
        docopt_simple(usage, argv=["--version"], version="my_test 1.2")
    assert "my_test 1.2" in capsys.readouterr().out


def test_pickle_round_trip():
    d = docopt_simple(usage, argv=["--my-int=5", "a1", "a2", "o3"])
    d2 = pickle.loads(pickle.dumps(d))
    assert d2.my_int == 5
    assert d2.out == "o3"


class _FakeVicarArgument(dict):
    """Stand in for VicarArgument: unknown keys raise like zvpstat failing"""

    def __init__(self, argv):
        super().__init__({"nah": "5", "flag": "n", "name": "abc", "empty": ""})

    def __getitem__(self, key):
        if key not in self:
            raise RuntimeError("Call to zvpstat failed")
        return super().__getitem__(key)


def test_docopt_simple_vicar(monkeypatch, isolated_dir):
    import sys

    mod = sys.modules["geocal.docopt_simple"]
    monkeypatch.setattr(mod, "VicarArgument", _FakeVicarArgument)
    d = mod.DocOptSimpleVicar(["prog"], {"number_of_ah": "nah"})
    assert "number_of_ah" in d
    assert "name" in d
    assert "missing" not in d
    assert d.number_of_ah == "5"
    assert d.name == "abc"
    # "" and "n" are false
    assert d.flag is False
    assert d.empty is False
    d2 = pickle.loads(pickle.dumps(d))
    assert d2.number_of_ah == "5"
    assert d2.long_name_to_vicar == {"number_of_ah": "nah"}

    # Other runtime errors propagate
    class Bad(_FakeVicarArgument):
        def __getitem__(self, key):
            raise RuntimeError("something else")

    monkeypatch.setattr(mod, "VicarArgument", Bad)
    with pytest.raises(RuntimeError, match="something else"):
        _ = "x" in mod.DocOptSimpleVicar(["prog"], None)


def test_docopt_simple_detects_vicar(monkeypatch, isolated_dir):
    """With only the program name in argv and a .pdf next to it, we use the
    VICAR interface"""
    import sys

    mod = sys.modules["geocal.docopt_simple"]
    monkeypatch.setattr(mod, "VicarArgument", _FakeVicarArgument)
    with open("myprog.pdf", "w") as fh:
        fh.write("")
    monkeypatch.setattr(sys, "argv", [os.path.abspath("myprog")])
    d = docopt_simple(usage, long_name_to_vicar={"a_long_name": "name"})
    assert isinstance(d, mod.DocOptSimpleVicar)
    assert d.a_long_name == "abc"
    # No pdf: we get normal parsing and an error since args are missing
    monkeypatch.setattr(sys, "argv", [os.path.abspath("other")])
    with pytest.raises(SystemExit):
        docopt_simple(usage)

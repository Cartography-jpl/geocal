import copy

from geocal import GeoCalPriorityHandleSet


class PriorityHandleSet1(GeoCalPriorityHandleSet):
    """Test class 1"""


class PriorityHandleSet2(GeoCalPriorityHandleSet):
    """Test class 2"""


def test_priority_set():
    PriorityHandleSet1.add_default_handle("h1")
    PriorityHandleSet1.add_default_handle("h2")
    PriorityHandleSet1.add_default_handle("h1_p10", priority_order=10)
    PriorityHandleSet2.add_default_handle("p2h1_p100", priority_order=100)
    PriorityHandleSet2.add_default_handle("p2h1")
    PriorityHandleSet2.add_default_handle("p2h2")
    PriorityHandleSet2.add_default_handle("p2h1_p10", priority_order=10)
    p2 = copy.copy(PriorityHandleSet2.default_handle_set())
    p2.add_handle("p2h1_p1000", priority_order=1000)
    if False:
        for h, p in PriorityHandleSet1.default_handle_set():
            print(h, p)
    i1 = iter(PriorityHandleSet1.default_handle_set())
    assert next(i1)[0] == "h1_p10"
    assert next(i1)[0] in ("h1", "h2")
    assert next(i1)[0] in ("h1", "h2")
    assert len(PriorityHandleSet1.default_handle_set()) == 3

    i2 = iter(PriorityHandleSet2.default_handle_set())
    assert next(i2)[0] == "p2h1_p100"
    assert next(i2)[0] == "p2h1_p10"
    assert next(i2)[0] in ("p2h1", "p2h2")
    assert next(i2)[0] in ("p2h1", "p2h2")
    assert len(PriorityHandleSet2.default_handle_set()) == 4

    i3 = iter(p2)
    assert next(i3)[0] == "p2h1_p1000"
    assert next(i3)[0] == "p2h1_p100"
    assert next(i3)[0] == "p2h1_p10"
    assert next(i3)[0] in ("p2h1", "p2h2")
    assert next(i3)[0] in ("p2h1", "p2h2")
    assert len(p2) == 5


class _Handler(GeoCalPriorityHandleSet):
    """Handle set that handles integers divisible by the handle."""

    def handle_h(self, h, *args, **keywords):
        v = args[0]
        if v % h == 0:
            return True, f"{h}:{v}"
        return False, None


def test_handle_dispatch():
    import pytest

    s = _Handler()
    s.add_handle(2, priority_order=1)
    s.add_handle(3, priority_order=1)
    s.add_handle(5, priority_order=10)
    # Highest priority wins even though lower priority handles also match
    assert s.handle(10) == "5:10"
    assert s.handle(4) == "2:4"
    assert s.handle(9) == "3:9"
    # Two handles at the same level both want it
    with pytest.raises(RuntimeError, match="Multiple handles"):
        s.handle(6)
    # Nobody wants it
    with pytest.raises(RuntimeError, match="No handle was found"):
        s.handle(7)
    assert (5, 10) in s
    assert (5, 1) not in s
    s.discard_handle(5)
    s.discard_handle(99)  # ok if not there
    assert (5, 10) not in s
    assert len(s) == 2
    s.clear()
    assert len(s) == 0


def test_handle_h_not_implemented():
    import pytest

    s = GeoCalPriorityHandleSet()
    s.add_handle("x")
    with pytest.raises(NotImplementedError):
        s.handle(1)


def test_discard_default_handle():
    class PHS3(GeoCalPriorityHandleSet):
        pass

    PHS3.add_default_handle("a")
    assert len(PHS3.default_handle_set()) == 1
    PHS3.discard_default_handle("a")
    assert len(PHS3.default_handle_set()) == 0

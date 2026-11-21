import gc
import pickle

import pytest
from fixtures.require_check import require_serialize

from geocal import (
    KeplerOrbit,
    Orbit,
    Time,
    read_shelve,
    serialize_read_generic_string,
    serialize_write_string,
    write_shelve,
)


class PythonOrbit(Orbit):
    def __init__(self):
        tm = Time.time_j2000(100.0)
        super().__init__(tm, tm + 10)
        self.korb = KeplerOrbit()

    def orbit_data(self, T):
        return self.korb.orbit_data(T)

    def desc(self):
        return "PythonOrbit"


@require_serialize
def test_director_serialize(isolated_dir):
    orb = PythonOrbit()
    print(orb)
    write_shelve("orb.xml", orb)
    orb2 = read_shelve("orb.xml")
    print(orb2.min_time)


@require_serialize
def test_director_pickle():
    orb = PythonOrbit()
    t = pickle.dumps(orb)
    orb2 = pickle.loads(t)
    print(orb2.min_time)


# --- reading a python subclass from an archive that fails partway
# (review pass 2 §3.13, fixed in cxx-python-skeleton and copied back) ---


class CountedOrbit(PythonOrbit):
    deleted = 0

    def __init__(self):
        super().__init__()
        self.note = "hello"

    def __del__(self):
        type(self).deleted += 1


@require_serialize
def test_read_fails_after_python_object():
    """The C++ data after the python part is damaged: the python object was
    made and owns its C++ object, but nothing claims it. It is freed when the
    read ends, not kept forever."""
    import geocal_cxx._bindings as b

    data = serialize_write_string(CountedOrbit())
    gc.collect()
    before = CountedOrbit.deleted
    bad = data.replace(
        b"<time_pgs>2.20881650816072732e+08</time_pgs>", b"<time_pgs>x</time_pgs>"
    )
    assert bad != data
    with pytest.raises(RuntimeError):
        serialize_read_generic_string(bad)
    assert b._pending_director_count() == 0
    gc.collect()
    assert CountedOrbit.deleted == before + 1
    # And the next read works
    assert serialize_read_generic_string(data).note == "hello"
    assert b._pending_director_count() == 0


@require_serialize
def test_read_state_restore_fails(monkeypatch):
    """The python state can't be restored (here director_loads gives
    something that isn't a dict). The read raises; python never owned the
    C++ object, which is destroyed, and the memory is left to Boost."""
    import geocal_cxx._bindings as b
    import geocal_cxx._nanobind_support as support

    data = serialize_write_string(CountedOrbit())
    real = support.director_loads

    def bad_loads(d: bytes) -> tuple[type, int]:
        cls, _ = real(d)
        return cls, 5

    monkeypatch.setattr(support, "director_loads", bad_loads)
    with pytest.raises(TypeError):
        serialize_read_generic_string(data)
    assert b._pending_director_count() == 0
    monkeypatch.setattr(support, "director_loads", real)
    assert serialize_read_generic_string(data).note == "hello"


@require_serialize
def test_pickle_python_subclass_leaves_nothing_pending():
    import geocal_cxx._bindings as b

    orb = pickle.loads(pickle.dumps(CountedOrbit()))
    assert orb.note == "hello"
    assert b._pending_director_count() == 0

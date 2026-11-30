"""Candidate F196: WithParameterNested and WithParameterShare can't be
pickled in 2.0; 1.28 pickled them.

Run: py.sh python candidates/f196_with_parameter_nested_pickle.py
(also py128.sh FILE)

Both classes are serializable in C++ (GEOCAL_EXPORT_KEY,
with_parameter.h:186, :187) and are registered (register_type), but their
bindings (with_parameter_nb.cc:200, :294) have no
cxx_python_rules_nb::pickle_serialization(c), which the WithParameter
binding has (:193). A sweep of every class the factory can make, pickled
in both versions, found no other class that 1.28 pickled and 2.0 doesn't
(QuickBirdTimeTable fails in both).
"""

import pickle

import geocal


def cam():
    return geocal.QuaternionCamera(
        geocal.Quaternion_double(1, 0, 0, 0),
        1,
        10,
        1e-3,
        1e-3,
        100.0,
        geocal.FrameCoordinate(0, 5),
    )


for cls in (geocal.WithParameterNested, geocal.WithParameterShare):
    w = cls()
    w.add_object(cam())
    try:
        w2 = pickle.loads(pickle.dumps(w))
        print(f"{cls.__name__}: pickles, parameter {list(w2.parameter)}")
    except Exception as e:  # noqa: BLE001
        print(f"{cls.__name__}: {type(e).__name__}: {str(e).splitlines()[0][:100]}")

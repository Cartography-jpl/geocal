"""The names of the SWIG bindings, for loading old pickles.

Before GeoCal 2.0 the bindings were the package geocal_swig, and a pickle of
a C++ object (also inside a .json or .db shelve) names a function of the
module its class was in, e.g. geocal_swig.kepler_orbit._new_from_serialization.
This package makes geocal_swig.<module>.<name> resolve onto geocal_cxx, so
those files still load (cpp_modernization_and_library_plan.md, Phase 6
"Pickles and shelves"). Nothing else should import it. New pickles name
geocal_cxx."""

from geocal_cxx._nanobind_support import install_swig_names

install_swig_names("geocal_swig", "geocal_cxx")


def __getattr__(name: str) -> object:
    # A name at the top of the old package (from geocal_swig import X).
    import geocal_cxx

    return getattr(geocal_cxx, name)

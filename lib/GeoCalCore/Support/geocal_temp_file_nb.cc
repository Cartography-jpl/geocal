// Python bindings for geocal_temp_file.h (converted from geocal_temp_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_temp_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_temp_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GeoCalTempFile");
    nb::class_<GeoCalTempFile> c(m, "GeoCalTempFile", doc(), nb::dynamic_attr(),
                                 nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<GeoCalTempFile>(); }));
    c.def_prop_ro("temp_fname",
                  nb::overload_cast<>(&GeoCalTempFile::temp_fname, nb::const_),
                  doc("temp_fname"));
    cxx_python_rules_nb::register_type<GeoCalTempFile>();
  }
}

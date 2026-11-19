// Python bindings for location_to_file.h (converted from location_to_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "location_to_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_location_to_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::LocationToFile");
    nb::class_<LocationToFile> c(m, "LocationToFile", doc(), nb::dynamic_attr(),
                                 nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<LocationToFile>(); }));
    c.def("add", &LocationToFile::add, "x1"_a, "y1"_a, "x2"_a, "y2"_a,
          "fname"_a, doc("add"));
    c.def("find", &LocationToFile::find, "x"_a, "y"_a, doc("find"));
    c.def("find_region", &LocationToFile::find_region, "x"_a, "y"_a,
          "num_x_pixel"_a, "num_y_pixel"_a, doc("find_region"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<LocationToFile>();
  }
}

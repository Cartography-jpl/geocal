// Python bindings for simple_dem.h (converted from simple_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "simple_dem.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_simple_dem(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::SimpleDemT<GeoCal::Geodetic>");
    nb::class_<SimpleDemT<Geodetic>, Dem> c(m, "SimpleDem", doc());
    c.def(nb::new_([](double H) {
            return std::make_shared<SimpleDemT<Geodetic>>(H);
          }),
          "H"_a = 0);
    c.def("distance_to_surface", &SimpleDemT<Geodetic>::distance_to_surface,
          "Gp"_a, doc("distance_to_surface"));
    c.def("height_reference_surface",
          &SimpleDemT<Geodetic>::height_reference_surface, "Gp"_a,
          doc("height_reference_surface"));
    c.def("surface_point", &SimpleDemT<Geodetic>::surface_point, "Gp"_a,
          doc("surface_point"));
    c.def_prop_rw(
        "h", nb::overload_cast<>(&SimpleDemT<Geodetic>::h, nb::const_),
        [](SimpleDemT<Geodetic>& self, const double& v) { self.h(v); },
        doc("h"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SimpleDemT<Geodetic>>();
  }
}

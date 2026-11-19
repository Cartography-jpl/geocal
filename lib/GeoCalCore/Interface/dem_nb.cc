// Python bindings for dem.h (converted from dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "dem.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Dem");
    nb::class_<Dem> c(m, "Dem", doc(), nb::dynamic_attr(),
                      nb::is_weak_referenceable());
    c.def("distance_to_surface", &Dem::distance_to_surface, "Gp"_a,
          doc("distance_to_surface"));
    c.def("height_reference_surface", &Dem::height_reference_surface, "Gp"_a,
          doc("height_reference_surface"));
    c.def("intersect", &Dem::intersect, "Cf"_a, "Lv"_a, "Resolution"_a,
          "Max_height"_a = 9000, doc("intersect"));
    c.def("intersect_start_length", &Dem::intersect_start_length, "Cf"_a,
          "Lv"_a, "Resolution"_a, "Start_length"_a,
          doc("intersect_start_length"));
    c.def(
        "height_range",
        [](const Dem& self, const GroundCoordinate& Ulc,
           const GroundCoordinate& Lrc, double H_pad) {
          double out0{};
          double out1{};
          self.height_range(Ulc, Lrc, out0, out1, H_pad);
          return nb::make_tuple(out0, out1);
        },
        "Ulc"_a, "Lrc"_a, "H_pad"_a = 10.0, doc("height_range"));
    c.def("surface_point", &Dem::surface_point, "Gp"_a, doc("surface_point"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<Dem>();
  }
}

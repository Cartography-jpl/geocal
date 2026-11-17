// Python bindings for spice_dem.h (converted from spice_dem.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "spice_dem.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_spice_dem(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SpiceDem");
    nb::class_<SpiceDem, Dem> c(m, "SpiceDem", doc());
    c.def(nb::new_([](int Naif_code, const Time& Tm) {
            return std::make_shared<SpiceDem>(Naif_code, Tm);
          }),
          "Naif_code"_a, "Tm"_a);
    c.def(nb::new_([](int Naif_code, const Time& Tm,
                      const std::vector<std::string>& Kernel_list) {
            return std::make_shared<SpiceDem>(Naif_code, Tm, Kernel_list);
          }),
          "Naif_code"_a, "Tm"_a, "Kernel_list"_a);
    c.def("distance_to_surface", &SpiceDem::distance_to_surface, "Gp"_a,
          doc("distance_to_surface"));
    c.def("height_reference_surface",
          nb::overload_cast<const GroundCoordinate&>(
              &SpiceDem::height_reference_surface, nb::const_),
          "Gp"_a, doc("height_reference_surface"));
    c.def("surface_point",
          nb::overload_cast<const GroundCoordinate&>(&SpiceDem::surface_point,
                                                     nb::const_),
          "Gp"_a, doc("surface_point"));
    c.def_prop_ro("kernel_list",
                  nb::overload_cast<>(&SpiceDem::kernel_list, nb::const_),
                  doc("kernel_list"));
    c.def_prop_ro("naif_code",
                  nb::overload_cast<>(&SpiceDem::naif_code, nb::const_),
                  doc("naif_code"));
    c.def_prop_ro("time", nb::overload_cast<>(&SpiceDem::time, nb::const_),
                  doc("time"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SpiceDem>();
  }
}

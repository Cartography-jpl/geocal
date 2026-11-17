// Python bindings for refraction_sdp.h (converted from refraction_sdp.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "refraction_sdp.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_refraction_sdp(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RefractionSdp");
    nb::class_<RefractionSdp, Refraction> c(m, "RefractionSdp", doc());
    c.def(nb::new_([](double Altitude, double Latitude,
                      double Index_refraction_surface) {
            return std::make_shared<RefractionSdp>(Altitude, Latitude,
                                                   Index_refraction_surface);
          }),
          "Altitude"_a, "Latitude"_a, "Index_refraction_surface"_a = -1);
    c.def("surface_zenith", &RefractionSdp::surface_zenith, "Space_zenith"_a,
          doc("surface_zenith"));
    c.def("displacement", &RefractionSdp::displacement, "Space_zenith"_a,
          doc("displacement"));
    c.def("refraction_apply", &RefractionSdp::refraction_apply,
          "Spacecraft_pos"_a, "Gc_no_refraction"_a, doc("refraction_apply"));
    c.def("refraction_reverse", &RefractionSdp::refraction_reverse,
          "Spacecraft_pos"_a, "Gc_with_refraction"_a,
          doc("refraction_reverse"));
    c.def_prop_ro("altitude",
                  nb::overload_cast<>(&RefractionSdp::altitude, nb::const_),
                  doc("altitude"));
    c.def_prop_ro("latitude",
                  nb::overload_cast<>(&RefractionSdp::latitude, nb::const_),
                  doc("latitude"));
    c.def_prop_rw(
        "index_refraction_surface",
        nb::overload_cast<>(&RefractionSdp::index_refraction_surface,
                            nb::const_),
        [](RefractionSdp& self, const double& v) {
          self.index_refraction_surface(v);
        },
        doc("index_refraction_surface"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RefractionSdp>();
  }
}

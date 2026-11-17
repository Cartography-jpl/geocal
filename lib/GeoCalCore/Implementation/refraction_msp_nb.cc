// Python bindings for refraction_msp.h (converted from refraction_msp.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "refraction_msp.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_refraction_msp(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RefractionMsp");
    nb::class_<RefractionMsp, Refraction> c(m, "RefractionMsp", doc());
    c.def(nb::new_([](double Wavelength_micrometer, double Temperature_kelvin,
                      double Pressure_millibar) {
            return std::make_shared<RefractionMsp>(
                Wavelength_micrometer, Temperature_kelvin, Pressure_millibar);
          }),
          "Wavelength_micrometer"_a = 0.6, "Temperature_kelvin"_a = -1,
          "Pressure_millibar"_a = -1);
    c.def("refraction_apply", &RefractionMsp::refraction_apply,
          "Spacecraft_pos"_a, "Gc_no_refraction"_a, doc("refraction_apply"));
    c.def("refraction_reverse", &RefractionMsp::refraction_reverse,
          "Spacecraft_pos"_a, "Gc_with_refraction"_a,
          doc("refraction_reverse"));
    c.def("refraction_calc",
          nb::overload_cast<const GroundCoordinate&, const GroundCoordinate&,
                            bool>(&RefractionMsp::refraction_calc, nb::const_),
          "Spacecraft_pos"_a, "Gc_no_refraction"_a, "Forward_calc"_a = true,
          doc("refraction_calc"));
    c.def_prop_ro("wavelength",
                  nb::overload_cast<>(&RefractionMsp::wavelength, nb::const_),
                  doc("wavelength"));
    c.def_prop_ro("temperature",
                  nb::overload_cast<>(&RefractionMsp::temperature, nb::const_),
                  doc("temperature"));
    c.def_prop_ro("pressure",
                  nb::overload_cast<>(&RefractionMsp::pressure, nb::const_),
                  doc("pressure"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RefractionMsp>();
  }
}

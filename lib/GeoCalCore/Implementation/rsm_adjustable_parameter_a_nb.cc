// Python bindings for rsm_adjustable_parameter_a.h, rsm_id.h, coordinate_converter.h, image_ground_connection.h (converted from rsm_adjustable_parameter_a.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_adjustable_parameter_a.h"
#include "rsm_id.h"
#include "coordinate_converter.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_adjustable_parameter_a(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RsmAdjustableParameterA");
    nb::class_<RsmAdjustableParameterA, RsmAdjustableParameter> c(
        m, "RsmAdjustableParameterA", doc());
    c.def(nb::new_([](const std::string& Image_identifier,
                      const std::string& Rsm_support_data_edition,
                      const std::string& Triangulation_id) {
            return std::make_shared<RsmAdjustableParameterA>(
                Image_identifier, Rsm_support_data_edition, Triangulation_id);
          }),
          "Image_identifier"_a = "", "Rsm_support_data_edition"_a = "fake-1",
          "Triangulation_id"_a = "");
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      const RsmId& Rsm_id, const std::string& Triangulation_id,
                      bool Activate_image_correction,
                      bool Activate_ground_rotation,
                      bool Activate_ground_correction) {
            return std::make_shared<RsmAdjustableParameterA>(
                *Igc, Rsm_id, Triangulation_id, Activate_image_correction,
                Activate_ground_rotation, Activate_ground_correction);
          }),
          "Igc"_a, "Rsm_id"_a, "Triangulation_id"_a = "",
          "Activate_image_correction"_a = false,
          "Activate_ground_rotation"_a = false,
          "Activate_ground_correction"_a = false);
    // Returns (Gc_adjusted, Lndelta, Smpdelta) (the output arguments were
    // lost, finding 114)
    c.def(
        "adjustment",
        [](const RsmAdjustableParameterA& self, const GroundCoordinate& Gc) {
          std::shared_ptr<GroundCoordinate> gc_adjusted;
          double lndelta{};
          double smpdelta{};
          self.adjustment(Gc, gc_adjusted, lndelta, smpdelta);
          return nb::make_tuple(gc_adjusted, lndelta, smpdelta);
        },
        "Gc"_a, doc("adjustment"));
    c.def("adjustment_with_derivative",
          &RsmAdjustableParameterA::adjustment_with_derivative, "Gc"_a,
          "Cf_adjusted"_a, "Lndelta"_a, "Smpdelta"_a,
          doc("adjustment_with_derivative"));
    c.def("tre_string", &RsmAdjustableParameterA::tre_string,
          doc("tre_string"));
    c.def_static("read_tre_string", &RsmAdjustableParameterA::read_tre_string,
                 "Tre_in"_a, doc("read_tre_string"));
    c.def("activate_image_correction",
          &RsmAdjustableParameterA::activate_image_correction,
          doc("activate_image_correction"));
    c.def("activate_ground_rotation",
          &RsmAdjustableParameterA::activate_ground_rotation,
          doc("activate_ground_rotation"));
    c.def("activate_ground_correction",
          &RsmAdjustableParameterA::activate_ground_correction,
          doc("activate_ground_correction"));
    c.def_prop_ro("parameter_name",
                  nb::overload_cast<>(&RsmAdjustableParameterA::parameter_name,
                                      nb::const_),
                  doc("parameter_name"));
    c.def_prop_rw(
        "coordinate_converter",
        nb::overload_cast<>(&RsmAdjustableParameterA::coordinate_converter,
                            nb::const_),
        [](RsmAdjustableParameterA& self,
           const std::shared_ptr<LocalRcConverter>& v) {
          self.coordinate_converter(v);
        },
        doc("coordinate_converter"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmAdjustableParameterA>();
  }
}

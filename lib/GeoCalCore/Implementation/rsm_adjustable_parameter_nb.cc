// Python bindings for rsm_adjustable_parameter.h, coordinate_converter.h (converted from rsm_adjustable_parameter.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_adjustable_parameter.h"
#include "coordinate_converter.h"
#include <utility>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_adjustable_parameter(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RsmAdjustableParameter");
    nb::class_<RsmAdjustableParameter> c(m, "RsmAdjustableParameter", doc(),
                                         nb::dynamic_attr(),
                                         nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"WithParameter"});
    // Returns (Gc_adjusted, Lndelta, Smpdelta) (the output arguments were
    // lost, finding 114)
    c.def(
        "adjustment",
        [](const RsmAdjustableParameter& self, const GroundCoordinate& Gc) {
          std::shared_ptr<GroundCoordinate> gc_adjusted;
          double lndelta{};
          double smpdelta{};
          self.adjustment(Gc, gc_adjusted, lndelta, smpdelta);
          return nb::make_tuple(gc_adjusted, lndelta, smpdelta);
        },
        "Gc"_a, doc("adjustment"));
    c.def("adjustment_with_derivative",
          &RsmAdjustableParameter::adjustment_with_derivative, "Gc"_a,
          "Cf_adjusted"_a, "Lndelta"_a, "Smpdelta"_a,
          doc("adjustment_with_derivative"));
    c.def("base_tre_string", &RsmAdjustableParameter::base_tre_string,
          doc("base_tre_string"));
    c.def(
        "base_read_tre_string",
        [](RsmAdjustableParameter& self, nb::object In) -> decltype(auto) {
          cxx_python_rules_nb::py_istream In_is(std::move(In));
          return self.base_read_tre_string(In_is);
        },
        "In"_a, doc("base_read_tre_string"));
    c.def("add_identity_gradient",
          &RsmAdjustableParameter::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_rw(
        "image_identifier",
        nb::overload_cast<>(&RsmAdjustableParameter::image_identifier,
                            nb::const_),
        [](RsmAdjustableParameter& self, const std::string& v) {
          self.image_identifier(v);
        },
        doc("image_identifier"));
    c.def_prop_rw(
        "rsm_support_data_edition",
        nb::overload_cast<>(&RsmAdjustableParameter::rsm_support_data_edition,
                            nb::const_),
        [](RsmAdjustableParameter& self, const std::string& v) {
          self.rsm_support_data_edition(v);
        },
        doc("rsm_support_data_edition"));
    c.def_prop_rw(
        "triangulation_id",
        nb::overload_cast<>(&RsmAdjustableParameter::triangulation_id,
                            nb::const_),
        [](RsmAdjustableParameter& self, const std::string& v) {
          self.triangulation_id(v);
        },
        doc("triangulation_id"));
    c.def_prop_rw(
        "naif_code",
        nb::overload_cast<>(&RsmAdjustableParameter::naif_code, nb::const_),
        [](RsmAdjustableParameter& self, const int& v) { self.naif_code(v); },
        doc("naif_code"));
    c.def_prop_ro("has_ground_coordinate_parameter",
                  nb::overload_cast<>(
                      &RsmAdjustableParameter::has_ground_coordinate_parameter,
                      nb::const_),
                  doc("has_ground_coordinate_parameter"));
    c.def("_v_parameter",
          nb::overload_cast<>(&RsmAdjustableParameter::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](RsmAdjustableParameter& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(
              &RsmAdjustableParameter::parameter_with_derivative, nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](RsmAdjustableParameter& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative")(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro("parameter_name",
                  nb::overload_cast<>(&RsmAdjustableParameter::parameter_name,
                                      nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&RsmAdjustableParameter::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](RsmAdjustableParameter& self, const blitz::Array<double, 1>& v) {
          self.parameter_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_subset",
        [](nb::handle self) { return self.attr("_v_parameter_subset")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_subset")(v);
        },
        doc("parameter_subset"));
    c.def("_v_parameter_with_derivative_subset",
          nb::overload_cast<>(
              &RsmAdjustableParameter::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](RsmAdjustableParameter& self, const ArrayAd<double, 1>& v) {
          self.parameter_with_derivative_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative_subset")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative_subset")(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro(
        "parameter_name_subset",
        nb::overload_cast<>(&RsmAdjustableParameter::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(&RsmAdjustableParameter::parameter_mask,
                                      nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmAdjustableParameter>();
  }
}

// Python bindings for rsm_adjustable_parameter_b.h, rsm_id.h, coordinate_converter.h, image_ground_connection.h (converted from rsm_adjustable_parameter_b.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_adjustable_parameter_b.h"
#include "rsm_id.h"
#include "coordinate_converter.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_adjustable_parameter_b(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmBParameterDesc");
    nb::class_<RsmBParameterDesc> c(m, "RsmBParameterDesc", doc(),
                                    nb::dynamic_attr(),
                                    nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"WithParameter"});
    c.def(nb::new_([]() { return std::make_shared<RsmBParameterDesc>(); }));
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      double H_min, double H_max) {
            return std::make_shared<RsmBParameterDesc>(*Igc, H_min, H_max);
          }),
          "Igc"_a, "H_min"_a, "H_max"_a);
    c.def("add_identity_gradient", &RsmBParameterDesc::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro(
        "number_parameter",
        nb::overload_cast<>(&RsmBParameterDesc::number_parameter, nb::const_),
        doc("number_parameter"));
    c.def_prop_rw(
        "coordinate_converter",
        nb::overload_cast<>(&RsmBParameterDesc::coordinate_converter,
                            nb::const_),
        [](RsmBParameterDesc& self,
           const std::shared_ptr<LocalRcConverter>& v) {
          self.coordinate_converter(v);
        },
        doc("coordinate_converter"));
    c.def_prop_ro("normalization_scale",
                  nb::overload_cast<>(&RsmBParameterDesc::normalization_scale,
                                      nb::const_),
                  doc("normalization_scale"));
    c.def_prop_ro("normalization_offset",
                  nb::overload_cast<>(&RsmBParameterDesc::normalization_offset,
                                      nb::const_),
                  doc("normalization_offset"));
    c.def_prop_ro(
        "using_basis",
        nb::overload_cast<>(&RsmBParameterDesc::using_basis, nb::const_),
        doc("using_basis"));
    c.def_prop_rw(
        "row_power",
        nb::overload_cast<>(&RsmBParameterDesc::row_power, nb::const_),
        [](RsmBParameterDesc& self, const blitz::Array<int, 2>& v) {
          self.row_power(v);
        },
        doc("row_power"));
    c.def_prop_rw(
        "col_power",
        nb::overload_cast<>(&RsmBParameterDesc::col_power, nb::const_),
        [](RsmBParameterDesc& self, const blitz::Array<int, 2>& v) {
          self.col_power(v);
        },
        doc("col_power"));
    c.def("_v_parameter",
          nb::overload_cast<>(&RsmBParameterDesc::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](RsmBParameterDesc& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&RsmBParameterDesc::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](RsmBParameterDesc& self, const ArrayAd<double, 1>& v) {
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
    c.def_prop_ro(
        "parameter_name",
        nb::overload_cast<>(&RsmBParameterDesc::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def(
        "_v_parameter_subset",
        nb::overload_cast<>(&RsmBParameterDesc::parameter_subset, nb::const_));
    c.def(
        "_v_parameter_subset",
        [](RsmBParameterDesc& self, const blitz::Array<double, 1>& v) {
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
    c.def(
        "_v_parameter_with_derivative_subset",
        nb::overload_cast<>(
            &RsmBParameterDesc::parameter_with_derivative_subset, nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](RsmBParameterDesc& self, const ArrayAd<double, 1>& v) {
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
    c.def_prop_ro("parameter_name_subset",
                  nb::overload_cast<>(&RsmBParameterDesc::parameter_name_subset,
                                      nb::const_),
                  doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&RsmBParameterDesc::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmBParameterDesc>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): RsmBParameterDesc; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RsmAdjustableParameterB");
    nb::class_<RsmAdjustableParameterB, RsmAdjustableParameter> c(
        m, "RsmAdjustableParameterB", doc());
    cxx_python_rules_nb::cxx_bases(c, {"RsmBParameterDesc"});
    c.def(nb::new_([](const std::string& Image_identifier,
                      const std::string& Rsm_support_data_edition,
                      const std::string& Triangulation_id) {
            return std::make_shared<RsmAdjustableParameterB>(
                Image_identifier, Rsm_support_data_edition, Triangulation_id);
          }),
          "Image_identifier"_a = "", "Rsm_support_data_edition"_a = "fake-1",
          "Triangulation_id"_a = "");
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      double H_min, double H_max, const RsmId& Rsm_id,
                      const std::string& Triangulation_id) {
            return std::make_shared<RsmAdjustableParameterB>(
                *Igc, H_min, H_max, Rsm_id, Triangulation_id);
          }),
          "Igc"_a, "H_min"_a, "H_max"_a, "Rsm_id"_a, "Triangulation_id"_a = "");
    // Returns (Gc_adjusted, Lndelta, Smpdelta) (the output arguments were
    // lost, finding 114)
    c.def(
        "adjustment",
        [](const RsmAdjustableParameterB& self, const GroundCoordinate& Gc) {
          std::shared_ptr<GroundCoordinate> gc_adjusted;
          double lndelta{};
          double smpdelta{};
          self.adjustment(Gc, gc_adjusted, lndelta, smpdelta);
          return nb::make_tuple(gc_adjusted, lndelta, smpdelta);
        },
        "Gc"_a, doc("adjustment"));
    c.def("adjustment_with_derivative",
          &RsmAdjustableParameterB::adjustment_with_derivative, "Gc"_a,
          "Cf_adjusted"_a, "Lndelta"_a, "Smpdelta"_a,
          doc("adjustment_with_derivative"));
    c.def("tre_string", &RsmAdjustableParameterB::tre_string,
          doc("tre_string"));
    c.def_static("read_tre_string", &RsmAdjustableParameterB::read_tre_string,
                 "Tre_in"_a, doc("read_tre_string"));
    c.def_prop_ro("number_parameter",
                  nb::overload_cast<>(
                      &RsmAdjustableParameterB::number_parameter, nb::const_),
                  doc("number_parameter"));
    c.def_prop_rw(
        "coordinate_converter",
        nb::overload_cast<>(&RsmAdjustableParameterB::coordinate_converter,
                            nb::const_),
        [](RsmAdjustableParameterB& self,
           const std::shared_ptr<LocalRcConverter>& v) {
          self.coordinate_converter(v);
        },
        doc("coordinate_converter"));
    c.def_prop_ro(
        "normalization_scale",
        nb::overload_cast<>(&RsmAdjustableParameterB::normalization_scale,
                            nb::const_),
        doc("normalization_scale"));
    c.def_prop_ro(
        "normalization_offset",
        nb::overload_cast<>(&RsmAdjustableParameterB::normalization_offset,
                            nb::const_),
        doc("normalization_offset"));
    c.def_prop_ro(
        "using_basis",
        nb::overload_cast<>(&RsmAdjustableParameterB::using_basis, nb::const_),
        doc("using_basis"));
    c.def_prop_rw(
        "row_power",
        nb::overload_cast<>(&RsmAdjustableParameterB::row_power, nb::const_),
        [](RsmAdjustableParameterB& self, const blitz::Array<int, 2>& v) {
          self.row_power(v);
        },
        doc("row_power"));
    c.def_prop_rw(
        "col_power",
        nb::overload_cast<>(&RsmAdjustableParameterB::col_power, nb::const_),
        [](RsmAdjustableParameterB& self, const blitz::Array<int, 2>& v) {
          self.col_power(v);
        },
        doc("col_power"));
    // Two Printable bases (RsmAdjustableParameter's and RsmBParameterDesc's).
    cxx_python_rules_nb::printable_via<RsmAdjustableParameter>(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmAdjustableParameterB>();
  }
}

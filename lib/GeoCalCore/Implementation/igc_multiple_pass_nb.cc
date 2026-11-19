// Python bindings for igc_multiple_pass.h (converted from igc_multiple_pass.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "igc_multiple_pass.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_multiple_pass(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): IgcCollection, WithParameterNested; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcMultiplePass");
    nb::class_<IgcMultiplePass> c(m, "IgcMultiplePass", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<IgcMultiplePass>(); }));
    c.def(nb::new_(
              [](const std::vector<std::shared_ptr<IgcCollection>>& Igc_list) {
                return std::make_shared<IgcMultiplePass>(Igc_list);
              }),
          "Igc_list"_a);
    c.def("add_igc", &IgcMultiplePass::add_igc, "Igccol"_a, doc("add_igc"));
    c.def("image_ground_connection", &IgcMultiplePass::image_ground_connection,
          "Image_index"_a, doc("image_ground_connection"));
    c.def("subset", &IgcMultiplePass::subset, "Index_set"_a, doc("subset"));
    c.def("desc", nb::overload_cast<>(&IgcMultiplePass::desc, nb::const_),
          doc("desc"));
    c.def("collinearity_residual", &IgcMultiplePass::collinearity_residual,
          "Image_index"_a, "Gc"_a, "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &IgcMultiplePass::collinearity_residual_jacobian, "Image_index"_a,
          "Gc"_a, "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    // IgcCollection's %rename: ground_coordinate (with a Dem) comes from the
    // base.
    c.def("__ground_coordinate", &IgcMultiplePass::ground_coordinate,
          "Image_index"_a, "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_dem",
          nb::overload_cast<int, const ImageCoordinate&, const Dem&>(
              &IgcMultiplePass::ground_coordinate_dem, nb::const_),
          "Image_index"_a, "Ic"_a, "D"_a, doc("ground_coordinate_dem"));
    c.def("dem", nb::overload_cast<int>(&IgcMultiplePass::dem, nb::const_),
          "Image_index"_a, doc("dem"));
    c.def("image_coordinate", &IgcMultiplePass::image_coordinate,
          "Image_index"_a, "Gc"_a, doc("image_coordinate"));
    c.def("image_coordinate_jac_parm",
          &IgcMultiplePass::image_coordinate_jac_parm, "Image_index"_a, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &IgcMultiplePass::image_coordinate_jac_parm_fd, "Image_index"_a,
          "Gc"_a, "Pstep"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("image_coordinate_jac_cf", &IgcMultiplePass::image_coordinate_jac_cf,
          "Image_index"_a, "Gc"_a, doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &IgcMultiplePass::image_coordinate_jac_cf_fd, "Image_index"_a, "Gc"_a,
          "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("title", &IgcMultiplePass::title, "Image_index"_a, doc("title"));
    c.def("image", nb::overload_cast<int>(&IgcMultiplePass::image, nb::const_),
          "Image_index"_a, doc("image"));
    c.def("add_identity_gradient", &IgcMultiplePass::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def("add_object", &IgcMultiplePass::add_object, "Obj"_a,
          doc("add_object"));
    c.def("clear_object", &IgcMultiplePass::clear_object, doc("clear_object"));
    c.def_prop_ro(
        "number_image",
        nb::overload_cast<>(&IgcMultiplePass::number_image, nb::const_),
        doc("number_image"));
    c.def("_v_parameter",
          nb::overload_cast<>(&IgcMultiplePass::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](IgcMultiplePass& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&IgcMultiplePass::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](IgcMultiplePass& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&IgcMultiplePass::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&IgcMultiplePass::parameter_subset, nb::const_));
    c.def(
        "_v_parameter_subset",
        [](IgcMultiplePass& self, const blitz::Array<double, 1>& v) {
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
              &IgcMultiplePass::parameter_with_derivative_subset, nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](IgcMultiplePass& self, const ArrayAd<double, 1>& v) {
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
                  nb::overload_cast<>(&IgcMultiplePass::parameter_name_subset,
                                      nb::const_),
                  doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&IgcMultiplePass::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The python methods of IgcCollection (a virtual base: not inherited).
    geocal_nb::igc_collection_extras(c);
    cxx_python_rules_nb::register_type<IgcMultiplePass>();
  }
}

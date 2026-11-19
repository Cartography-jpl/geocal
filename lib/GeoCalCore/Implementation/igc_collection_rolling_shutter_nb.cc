// Python bindings for igc_collection_rolling_shutter.h (converted from igc_collection_rolling_shutter.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "igc_collection_rolling_shutter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_collection_rolling_shutter(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): IgcCollection; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::IgcCollectionRollingShutter");
    nb::class_<IgcCollectionRollingShutter> c(m, "IgcCollectionRollingShutter",
                                              doc(), nb::dynamic_attr(),
                                              nb::is_weak_referenceable());
    c.def(nb::new_([](const std::vector<std::shared_ptr<RasterImage>>& Img_list,
                      const std::vector<std::shared_ptr<TimeTable>>& Tt_list,
                      const std::vector<std::string>& Title_list,
                      const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<Camera>& Cam,
                      const std::shared_ptr<Dem>& D) {
            return std::make_shared<IgcCollectionRollingShutter>(
                Img_list, Tt_list, Title_list, Orb, Cam, D);
          }),
          "Img_list"_a, "Tt_list"_a, "Title_list"_a, "Orb"_a, "Cam"_a, "D"_a);
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<Camera>& Cam,
                      const std::shared_ptr<Dem>& D) {
            return std::make_shared<IgcCollectionRollingShutter>(Orb, Cam, D);
          }),
          "Orb"_a, "Cam"_a, "D"_a);
    c.def("add_image", &IgcCollectionRollingShutter::add_image, "Img"_a.none(),
          "Tt"_a, "Title"_a, doc("add_image"));
    c.def("image_ground_connection",
          &IgcCollectionRollingShutter::image_ground_connection,
          "Image_index"_a, doc("image_ground_connection"));
    c.def("subset", &IgcCollectionRollingShutter::subset, "Index_set"_a,
          doc("subset"));
    c.def("desc",
          nb::overload_cast<>(&IgcCollectionRollingShutter::desc, nb::const_),
          doc("desc"));
    c.def("collinearity_residual",
          &IgcCollectionRollingShutter::collinearity_residual, "Image_index"_a,
          "Gc"_a, "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &IgcCollectionRollingShutter::collinearity_residual_jacobian,
          "Image_index"_a, "Gc"_a, "Ic_actual"_a,
          doc("collinearity_residual_jacobian"));
    // IgcCollection's %rename: ground_coordinate (with a Dem) comes from the
    // base.
    c.def("__ground_coordinate",
          &IgcCollectionRollingShutter::ground_coordinate, "Image_index"_a,
          "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_dem",
          nb::overload_cast<int, const ImageCoordinate&, const Dem&>(
              &IgcCollectionRollingShutter::ground_coordinate_dem, nb::const_),
          "Image_index"_a, "Ic"_a, "D"_a, doc("ground_coordinate_dem"));
    c.def("dem",
          nb::overload_cast<int>(&IgcCollectionRollingShutter::dem, nb::const_),
          "Image_index"_a, doc("dem"));
    c.def("image_coordinate", &IgcCollectionRollingShutter::image_coordinate,
          "Image_index"_a, "Gc"_a, doc("image_coordinate"));
    c.def("image_coordinate_jac_parm",
          &IgcCollectionRollingShutter::image_coordinate_jac_parm,
          "Image_index"_a, "Gc"_a, doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &IgcCollectionRollingShutter::image_coordinate_jac_parm_fd,
          "Image_index"_a, "Gc"_a, "Pstep"_a,
          doc("image_coordinate_jac_parm_fd"));
    c.def("image_coordinate_jac_cf",
          &IgcCollectionRollingShutter::image_coordinate_jac_cf,
          "Image_index"_a, "Gc"_a, doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &IgcCollectionRollingShutter::image_coordinate_jac_cf_fd,
          "Image_index"_a, "Gc"_a, "Step_size"_a,
          doc("image_coordinate_jac_cf_fd"));
    c.def("title", &IgcCollectionRollingShutter::title, "Image_index"_a,
          doc("title"));
    c.def(
        "image",
        nb::overload_cast<int>(&IgcCollectionRollingShutter::image, nb::const_),
        "Image_index"_a, doc("image"));
    c.def("add_identity_gradient",
          &IgcCollectionRollingShutter::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_rw(
        "orbit",
        nb::overload_cast<>(&IgcCollectionRollingShutter::orbit, nb::const_),
        [](IgcCollectionRollingShutter& self, const std::shared_ptr<Orbit>& v) {
          self.orbit(v);
        },
        doc("orbit"));
    c.def_prop_rw(
        "camera",
        nb::overload_cast<>(&IgcCollectionRollingShutter::camera, nb::const_),
        [](IgcCollectionRollingShutter& self,
           const std::shared_ptr<Camera>& v) { self.camera(v); },
        doc("camera"));
    c.def_prop_ro("number_image",
                  nb::overload_cast<>(
                      &IgcCollectionRollingShutter::number_image, nb::const_),
                  doc("number_image"));
    c.def("_v_parameter",
          nb::overload_cast<>(&IgcCollectionRollingShutter::parameter,
                              nb::const_));
    c.def(
        "_v_parameter",
        [](IgcCollectionRollingShutter& self,
           const blitz::Array<double, 1>& v) { self.parameter(v); },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(
              &IgcCollectionRollingShutter::parameter_with_derivative,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](IgcCollectionRollingShutter& self, const ArrayAd<double, 1>& v) {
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
                  nb::overload_cast<>(
                      &IgcCollectionRollingShutter::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&IgcCollectionRollingShutter::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](IgcCollectionRollingShutter& self,
           const blitz::Array<double, 1>& v) { self.parameter_subset(v); },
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
              &IgcCollectionRollingShutter::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](IgcCollectionRollingShutter& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&IgcCollectionRollingShutter::parameter_name_subset,
                            nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(
                      &IgcCollectionRollingShutter::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The python methods of IgcCollection (a virtual base: not inherited).
    geocal_nb::igc_collection_extras(c);
    cxx_python_rules_nb::register_type<IgcCollectionRollingShutter>();
  }
}

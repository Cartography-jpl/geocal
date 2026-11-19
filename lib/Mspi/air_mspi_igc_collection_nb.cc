// Python bindings for air_mspi_igc_collection.h (converted from air_mspi_igc_collection.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include <nanobind/stl/pair.h>
#include "air_mspi_igc_collection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_air_mspi_igc_collection(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): IgcCollection; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AirMspiIgcCollection");
    nb::class_<AirMspiIgcCollection> c(m, "AirMspiIgcCollection", doc(),
                                       nb::dynamic_attr(),
                                       nb::is_weak_referenceable());
    c.def(nb::new_([](const std::string& Master_config_file,
                      const std::string& Orbit_file_name,
                      const std::string& L1b1_table,
                      const std::string& Swath_to_use,
                      const std::string& Base_directory) {
            return std::make_shared<AirMspiIgcCollection>(
                Master_config_file, Orbit_file_name, L1b1_table, Swath_to_use,
                Base_directory);
          }),
          "Master_config_file"_a, "Orbit_file_name"_a, "L1b1_table"_a,
          "Swath_to_use"_a = "660-I", "Base_directory"_a = ".");
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<MspiCamera>& Cam,
                      const std::shared_ptr<MspiGimbal>& Gim,
                      const std::shared_ptr<Dem>& D,
                      const std::vector<std::string>& L1b1_file_name,
                      const std::string& Swath_to_use, int Dem_resolution,
                      const std::string& Base_directory) {
            return std::make_shared<AirMspiIgcCollection>(
                Orb, Cam, Gim, D, L1b1_file_name, Swath_to_use, Dem_resolution,
                Base_directory);
          }),
          "Orb"_a, "Cam"_a, "Gim"_a, "D"_a, "L1b1_file_name"_a,
          "Swath_to_use"_a = "660-I", "Dem_resolution"_a = 10,
          "Base_directory"_a = ".");
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<MspiCamera>& Cam,
                      const std::shared_ptr<MspiGimbal>& Gim,
                      const std::shared_ptr<Dem>& D,
                      const std::string& Master_config_file,
                      const std::vector<std::string>& L1b1_file_name,
                      const std::string& Swath_to_use, int Dem_resolution,
                      const std::string& Base_directory) {
            return std::make_shared<AirMspiIgcCollection>(
                Orb, Cam, Gim, D, Master_config_file, L1b1_file_name,
                Swath_to_use, Dem_resolution, Base_directory);
          }),
          "Orb"_a, "Cam"_a, "Gim"_a, "D"_a, "Master_config_file"_a,
          "L1b1_file_name"_a, "Swath_to_use"_a = "660-I",
          "Dem_resolution"_a = 10, "Base_directory"_a = ".");
    c.def("image_ground_connection",
          &AirMspiIgcCollection::image_ground_connection, "Image_index"_a,
          doc("image_ground_connection"));
    c.def("subset", &AirMspiIgcCollection::subset, "Index_set"_a,
          doc("subset"));
    c.def("have_config", &AirMspiIgcCollection::have_config, "Index"_a,
          "Keyword"_a, doc("have_config"));
    c.def("set_config_value", &AirMspiIgcCollection::set_config_value,
          "Index"_a, "Keyword"_a, "Value"_a, doc("set_config_value"));
    c.def("orbit", &AirMspiIgcCollection::orbit, "Index"_a, doc("orbit"));
    c.def("l1b1_file_name", &AirMspiIgcCollection::l1b1_file_name, "Index"_a,
          doc("l1b1_file_name"));
    c.def("set_orbit", &AirMspiIgcCollection::set_orbit, "Orb"_a,
          doc("set_orbit"));
    c.def("camera",
          nb::overload_cast<int>(&AirMspiIgcCollection::camera, nb::const_),
          "Index"_a, doc("camera"));
    c.def("set_camera", &AirMspiIgcCollection::set_camera, "Can"_a,
          doc("set_camera"));
    c.def("gimbal", &AirMspiIgcCollection::gimbal, "Index"_a, doc("gimbal"));
    c.def("set_gimbal", &AirMspiIgcCollection::set_gimbal, "Gim"_a,
          doc("set_gimbal"));
    c.def("time_table", &AirMspiIgcCollection::time_table, "Index"_a,
          doc("time_table"));
    c.def("number_band", &AirMspiIgcCollection::number_band, "Index"_a,
          doc("number_band"));
    c.def("band",
          nb::overload_cast<int>(&AirMspiIgcCollection::band, nb::const_),
          "Index"_a, doc("band"));
    c.def("band", nb::overload_cast<int, int>(&AirMspiIgcCollection::band),
          "Index"_a, "B"_a, doc("band"));
    c.def("min_l1b1_line", &AirMspiIgcCollection::min_l1b1_line, "Index"_a,
          doc("min_l1b1_line"));
    c.def("max_l1b1_line", &AirMspiIgcCollection::max_l1b1_line, "Index"_a,
          doc("max_l1b1_line"));
    c.def("view_number_to_image_index",
          &AirMspiIgcCollection::view_number_to_image_index, "View_number"_a,
          doc("view_number_to_image_index"));
    c.def("replace_view_config", &AirMspiIgcCollection::replace_view_config,
          "Master_config_file"_a, "L1b1_table"_a, doc("replace_view_config"));
    c.def("desc", nb::overload_cast<>(&AirMspiIgcCollection::desc, nb::const_),
          doc("desc"));
    c.def("collinearity_residual", &AirMspiIgcCollection::collinearity_residual,
          "Image_index"_a, "Gc"_a, "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &AirMspiIgcCollection::collinearity_residual_jacobian,
          "Image_index"_a, "Gc"_a, "Ic_actual"_a,
          doc("collinearity_residual_jacobian"));
    // IgcCollection's %rename: ground_coordinate (with a Dem) comes from the
    // base.
    c.def("__ground_coordinate", &AirMspiIgcCollection::ground_coordinate,
          "Image_index"_a, "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate_dem",
          nb::overload_cast<int, const ImageCoordinate&, const Dem&>(
              &AirMspiIgcCollection::ground_coordinate_dem, nb::const_),
          "Image_index"_a, "Ic"_a, "D"_a, doc("ground_coordinate_dem"));
    // IgcCollection::dem: AirMspiIgcCollection has a data member named dem.
    c.def("dem", &IgcCollection::dem, "Image_index"_a, doc("dem"));
    c.def("image_coordinate", &AirMspiIgcCollection::image_coordinate,
          "Image_index"_a, "Gc"_a, doc("image_coordinate"));
    c.def("image_coordinate_jac_parm",
          &AirMspiIgcCollection::image_coordinate_jac_parm, "Image_index"_a,
          "Gc"_a, doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &AirMspiIgcCollection::image_coordinate_jac_parm_fd, "Image_index"_a,
          "Gc"_a, "Pstep"_a, doc("image_coordinate_jac_parm_fd"));
    c.def("image_coordinate_jac_cf",
          &AirMspiIgcCollection::image_coordinate_jac_cf, "Image_index"_a,
          "Gc"_a, doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &AirMspiIgcCollection::image_coordinate_jac_cf_fd, "Image_index"_a,
          "Gc"_a, "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("title", &AirMspiIgcCollection::title, "Image_index"_a, doc("title"));
    c.def("image",
          nb::overload_cast<int>(&AirMspiIgcCollection::image, nb::const_),
          "Image_index"_a, doc("image"));
    c.def("add_identity_gradient", &AirMspiIgcCollection::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro(
        "number_image",
        nb::overload_cast<>(&AirMspiIgcCollection::number_image, nb::const_),
        doc("number_image"));
    c.def("_v_parameter",
          nb::overload_cast<>(&AirMspiIgcCollection::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](AirMspiIgcCollection& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&AirMspiIgcCollection::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](AirMspiIgcCollection& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&AirMspiIgcCollection::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&AirMspiIgcCollection::parameter_subset,
                              nb::const_));
    c.def(
        "_v_parameter_subset",
        [](AirMspiIgcCollection& self, const blitz::Array<double, 1>& v) {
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
              &AirMspiIgcCollection::parameter_with_derivative_subset,
              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](AirMspiIgcCollection& self, const ArrayAd<double, 1>& v) {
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
                  nb::overload_cast<>(
                      &AirMspiIgcCollection::parameter_name_subset, nb::const_),
                  doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&AirMspiIgcCollection::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization_dir(c);
    // The %extend and %pythoncode of air_mspi_igc_collection.i. (SWIG's
    // __getitem__ didn't return the value.)
    c.def(
        "config_value_double",
        [](const AirMspiIgcCollection& self, int Index,
           const std::string& Key) {
          return self.config_value<double>(Index, Key);
        },
        "Index"_a, "Key"_a);
    c.def(
        "config_value_int",
        [](const AirMspiIgcCollection& self, int Index,
           const std::string& Key) {
          return self.config_value<int>(Index, Key);
        },
        "Index"_a, "Key"_a);
    c.def(
        "config_value_string",
        [](const AirMspiIgcCollection& self, int Index,
           const std::string& Key) {
          return self.config_value<std::string>(Index, Key);
        },
        "Index"_a, "Key"_a);
    c.def("__getitem__", [](const AirMspiIgcCollection& self,
                            const std::pair<int, std::string>& I) {
      return self.config_value<std::string>(I.first, I.second);
    });
    c.def("__setitem__",
          [](AirMspiIgcCollection& self, const std::pair<int, std::string>& I,
             const std::string& V) {
            self.set_config_value(I.first, I.second, V);
          });
    // The python methods of IgcCollection (a virtual base: not inherited).
    geocal_nb::igc_collection_extras(c);
    cxx_python_rules_nb::register_type<AirMspiIgcCollection>();
  }
}

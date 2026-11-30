// Python bindings for air_mspi_igc.h (converted from air_mspi_igc.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "air_mspi_igc.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_air_mspi_igc(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): IpiImageGroundConnection; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AirMspiIgc");
    nb::class_<AirMspiIgc> c(m, "AirMspiIgc", doc(), nb::dynamic_attr(),
                             nb::is_weak_referenceable());
    c.def(nb::new_([](const std::string& Master_config_file,
                      const std::string& Orbit_file_name,
                      const std::string& L1b1_file_name,
                      const std::string& Swath_to_use,
                      const std::string& Base_directory,
                      const std::string& Title, int Tile_number_line,
                      int Tile_number_sample, unsigned int Number_tile) {
            return std::make_shared<AirMspiIgc>(
                Master_config_file, Orbit_file_name, L1b1_file_name,
                Swath_to_use, Base_directory, Title, Tile_number_line,
                Tile_number_sample, Number_tile);
          }),
          "Master_config_file"_a, "Orbit_file_name"_a, "L1b1_file_name"_a,
          "Swath_to_use"_a = "660-I", "Base_directory"_a = ".",
          "Title"_a = "Image", "Tile_number_line"_a = -1,
          "Tile_number_sample"_a = -1, "Number_tile"_a = 4);
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<MspiCamera>& Cam,
                      const std::shared_ptr<MspiGimbal>& Gim,
                      const std::shared_ptr<Dem>& Dem,
                      const std::string& L1b1_file_name, int Min_l1b1_line,
                      int Max_l1b1_line, const std::string& Swath_to_use,
                      const std::string& Title, int Dem_resolution,
                      int Tile_number_line, int Tile_number_sample,
                      unsigned int Number_tile) {
            return std::make_shared<AirMspiIgc>(
                Orb, Cam, Gim, Dem, L1b1_file_name, Min_l1b1_line,
                Max_l1b1_line, Swath_to_use, Title, Dem_resolution,
                Tile_number_line, Tile_number_sample, Number_tile);
          }),
          "Orb"_a, "Cam"_a, "Gim"_a, "Dem"_a, "L1b1_file_name"_a,
          "Min_l1b1_line"_a, "Max_l1b1_line"_a, "Swath_to_use"_a = "660-I",
          "Title"_a = "Image", "Dem_resolution"_a = 10,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1,
          "Number_tile"_a = 4);
    c.def(
        "cf_look_vector",
        [](const AirMspiIgc& self, const ImageCoordinate& Ic) {
          CartesianFixedLookVector out0{};
          std::shared_ptr<CartesianFixed> out1{};
          self.cf_look_vector(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("cf_look_vector"));
    c.def("ground_coordinate_dem", &AirMspiIgc::ground_coordinate_dem, "Ic"_a,
          "D"_a, doc("ground_coordinate_dem"));
    c.def("image_coordinate", &AirMspiIgc::image_coordinate, "Gc"_a,
          doc("image_coordinate"));
    c.def("cf_look_vector_lv",
          nb::overload_cast<const ImageCoordinate&>(
              &AirMspiIgc::cf_look_vector_lv, nb::const_),
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos",
          nb::overload_cast<const ImageCoordinate&>(
              &AirMspiIgc::cf_look_vector_pos, nb::const_),
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual", &AirMspiIgc::collinearity_residual, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &AirMspiIgc::collinearity_residual_jacobian, "Gc"_a, "Ic_actual"_a,
          doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const AirMspiIgc& self,
           const std::shared_ptr<ImageGroundConnection>& Igc,
           int Number_line_spacing, int Number_sample_spacing, double Height) {
          blitz::Array<double, 2> out0{};
          blitz::Array<double, 2> out1{};
          blitz::Array<double, 2> out2{};
          blitz::Array<double, 2> out3{};
          blitz::Array<double, 2> out4{};
          self.compare_igc(*Igc, Number_line_spacing, Number_sample_spacing,
                           Height, out0, out1, out2, out3, out4);
          return nb::make_tuple(out0, out1, out2, out3, out4);
        },
        "Igc"_a, "Number_line_spacing"_a, "Number_sample_spacing"_a, "Height"_a,
        doc("compare_igc"));
    c.def("ground_coordinate", &AirMspiIgc::ground_coordinate, "Ic"_a,
          doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &AirMspiIgc::ground_coordinate_approx_height, "Ic"_a, "H"_a,
          doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const AirMspiIgc& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const AirMspiIgc& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf", &AirMspiIgc::image_coordinate_jac_cf,
          "Gc"_a, doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd", &AirMspiIgc::image_coordinate_jac_cf_fd,
          "Gc"_a, "Step_size"_a, doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm", &AirMspiIgc::image_coordinate_jac_parm,
          "Gc"_a, doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &AirMspiIgc::image_coordinate_jac_parm_fd, "Gc"_a, "Eps"_a,
          doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &AirMspiIgc::cover, "Mi"_a, "boundary"_a = 0, doc("cover"));
    c.def("notify_change", &AirMspiIgc::notify_change, doc("notify_change"));
    c.def("pixel_time", &AirMspiIgc::pixel_time, "Ic"_a, doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &AirMspiIgc::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line", &AirMspiIgc::footprint_resolution_line,
          "Line"_a, "Sample"_a, doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &AirMspiIgc::footprint_resolution_sample, "Line"_a, "Sample"_a,
          doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr", &AirMspiIgc::cf_look_vector_arr, "ln_start"_a,
          "smp_start"_a, "nline"_a, "nsamp"_a, "nsubpixel_line"_a = 1,
          "nsubpixel_sample"_a = 1, "nintegration_step"_a = 1,
          doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(&AirMspiIgc::dem),
          "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem", [](const AirMspiIgc& self) { return self.dem_ptr(); },
        [](AirMspiIgc& self, const std::shared_ptr<Dem>& D) { self.dem(D); },
        doc("dem_ptr"));
    c.def("add_identity_gradient", &AirMspiIgc::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_rw(
        "band", nb::overload_cast<>(&AirMspiIgc::band, nb::const_),
        [](AirMspiIgc& self, const int& v) { self.band(v); }, doc("band"));
    c.def_prop_ro("orbit", nb::overload_cast<>(&AirMspiIgc::orbit, nb::const_),
                  doc("orbit"));
    c.def_prop_ro("time_table",
                  nb::overload_cast<>(&AirMspiIgc::time_table, nb::const_),
                  doc("time_table"));
    c.def_prop_ro("camera",
                  nb::overload_cast<>(&AirMspiIgc::camera, nb::const_),
                  doc("camera"));
    c.def_prop_ro("gimbal",
                  nb::overload_cast<>(&AirMspiIgc::gimbal, nb::const_),
                  doc("gimbal"));
    c.def_prop_ro("l1b1_file_name",
                  nb::overload_cast<>(&AirMspiIgc::l1b1_file_name, nb::const_),
                  doc("l1b1_file_name"));
    c.def_prop_ro("ipi", nb::overload_cast<>(&AirMspiIgc::ipi, nb::const_),
                  doc("ipi"));
    c.def_prop_ro("resolution",
                  nb::overload_cast<>(&AirMspiIgc::resolution, nb::const_),
                  doc("resolution"));
    c.def_prop_ro("maximum_height",
                  nb::overload_cast<>(&AirMspiIgc::maximum_height, nb::const_),
                  doc("maximum_height"));
    c.def_prop_rw(
        "refraction", nb::overload_cast<>(&AirMspiIgc::refraction, nb::const_),
        [](AirMspiIgc& self, const std::shared_ptr<Refraction>& v) {
          self.refraction(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("refraction"));
    c.def_prop_rw(
        "velocity_aberration",
        nb::overload_cast<>(&AirMspiIgc::velocity_aberration, nb::const_),
        [](AirMspiIgc& self, const std::shared_ptr<VelocityAberration>& v) {
          self.velocity_aberration(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("velocity_aberration"));
    c.def_prop_ro("naif_code",
                  nb::overload_cast<>(&AirMspiIgc::naif_code, nb::const_),
                  doc("naif_code"));
    c.def_prop_ro("cartesian_fixed",
                  nb::overload_cast<>(&AirMspiIgc::cartesian_fixed, nb::const_),
                  doc("cartesian_fixed"));
    c.def_prop_rw(
        "image", nb::overload_cast<>(&AirMspiIgc::image, nb::const_),
        [](AirMspiIgc& self, const std::shared_ptr<RasterImage>& v) {
          self.image(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&AirMspiIgc::image_multi_band, nb::const_),
        [](AirMspiIgc& self, const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask", nb::overload_cast<>(&AirMspiIgc::image_mask, nb::const_),
        [](AirMspiIgc& self, const std::shared_ptr<ImageMask>& v) {
          self.image_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&AirMspiIgc::ground_mask, nb::const_),
        [](AirMspiIgc& self, const std::shared_ptr<GroundMask>& v) {
          self.ground_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&AirMspiIgc::number_line, nb::const_),
                  doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&AirMspiIgc::number_sample, nb::const_),
                  doc("number_sample"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&AirMspiIgc::number_band, nb::const_),
                  doc("number_band"));
    c.def_prop_rw(
        "title", nb::overload_cast<>(&AirMspiIgc::title, nb::const_),
        [](AirMspiIgc& self, const std::string& v) { self.title(v); },
        doc("title"));
    c.def_prop_ro("has_time",
                  nb::overload_cast<>(&AirMspiIgc::has_time, nb::const_),
                  doc("has_time"));
    c.def("_v_parameter",
          nb::overload_cast<>(&AirMspiIgc::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](AirMspiIgc& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&AirMspiIgc::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](AirMspiIgc& self, const ArrayAd<double, 1>& v) {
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
                  nb::overload_cast<>(&AirMspiIgc::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&AirMspiIgc::parameter_subset, nb::const_));
    c.def(
        "_v_parameter_subset",
        [](AirMspiIgc& self, const blitz::Array<double, 1>& v) {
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
          nb::overload_cast<>(&AirMspiIgc::parameter_with_derivative_subset,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](AirMspiIgc& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&AirMspiIgc::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(&AirMspiIgc::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization_dir(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&AirMspiIgc::resolution_meter, nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<AirMspiIgc>();
  }
}

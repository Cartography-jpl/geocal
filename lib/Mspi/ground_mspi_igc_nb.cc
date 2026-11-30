// Python bindings for ground_mspi_igc.h (converted from ground_mspi_igc.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "ground_mspi_igc.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ground_mspi_igc(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): IpiImageGroundConnection; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GroundMspiIgc");
    nb::class_<GroundMspiIgc> c(m, "GroundMspiIgc", doc(), nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    c.def(nb::new_([](const Time& Start_time,
                      std::shared_ptr<GroundCoordinate>& Pos, double Azimuth,
                      double Start_elevation_angle, double Rotation_rate,
                      const std::vector<Time>& Time_tag,
                      const std::string& Camera_config, int Band) {
            return std::make_shared<GroundMspiIgc>(
                Start_time, Pos, Azimuth, Start_elevation_angle, Rotation_rate,
                Time_tag, Camera_config, Band);
          }),
          "Start_time"_a, "Pos"_a, "Azimuth"_a, "Start_elevation_angle"_a,
          "Rotation_rate"_a, "Time_tag"_a, "Camera_config"_a, "Band"_a);
    c.def(nb::new_([](const Time& Start_time,
                      std::shared_ptr<GroundCoordinate>& Pos, double Azimuth,
                      double Start_elevation_angle, double Rotation_rate,
                      const std::vector<Time>& Time_tag,
                      const std::shared_ptr<QuaternionCamera>& Cam, int Band) {
            return std::make_shared<GroundMspiIgc>(
                Start_time, Pos, Azimuth, Start_elevation_angle, Rotation_rate,
                Time_tag, Cam, Band);
          }),
          "Start_time"_a, "Pos"_a, "Azimuth"_a, "Start_elevation_angle"_a,
          "Rotation_rate"_a, "Time_tag"_a, "Cam"_a, "Band"_a);
    c.def("solar_look", &GroundMspiIgc::solar_look, "Line_number"_a,
          doc("solar_look"));
    c.def("normal_look", &GroundMspiIgc::normal_look, "Line_number"_a,
          doc("normal_look"));
    c.def("pixel_look", &GroundMspiIgc::pixel_look, "Sample_number"_a,
          doc("pixel_look"));
    c.def(
        "cf_look_vector",
        [](const GroundMspiIgc& self, const ImageCoordinate& Ic) {
          CartesianFixedLookVector out0{};
          std::shared_ptr<CartesianFixed> out1{};
          self.cf_look_vector(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("cf_look_vector"));
    c.def("ground_coordinate_dem", &GroundMspiIgc::ground_coordinate_dem,
          "Ic"_a, "D"_a, doc("ground_coordinate_dem"));
    c.def("image_coordinate", &GroundMspiIgc::image_coordinate, "Gc"_a,
          doc("image_coordinate"));
    c.def("cf_look_vector_lv",
          nb::overload_cast<const ImageCoordinate&>(
              &GroundMspiIgc::cf_look_vector_lv, nb::const_),
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos",
          nb::overload_cast<const ImageCoordinate&>(
              &GroundMspiIgc::cf_look_vector_pos, nb::const_),
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual", &GroundMspiIgc::collinearity_residual,
          "Gc"_a, "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &GroundMspiIgc::collinearity_residual_jacobian, "Gc"_a, "Ic_actual"_a,
          doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const GroundMspiIgc& self,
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
    c.def("ground_coordinate", &GroundMspiIgc::ground_coordinate, "Ic"_a,
          doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &GroundMspiIgc::ground_coordinate_approx_height, "Ic"_a, "H"_a,
          doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const GroundMspiIgc& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const GroundMspiIgc& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf", &GroundMspiIgc::image_coordinate_jac_cf,
          "Gc"_a, doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &GroundMspiIgc::image_coordinate_jac_cf_fd, "Gc"_a, "Step_size"_a,
          doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm",
          &GroundMspiIgc::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &GroundMspiIgc::image_coordinate_jac_parm_fd, "Gc"_a, "Eps"_a,
          doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &GroundMspiIgc::cover, "Mi"_a, "boundary"_a = 0,
          doc("cover"));
    c.def("notify_change", &GroundMspiIgc::notify_change, doc("notify_change"));
    c.def("pixel_time", &GroundMspiIgc::pixel_time, "Ic"_a, doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &GroundMspiIgc::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line",
          &GroundMspiIgc::footprint_resolution_line, "Line"_a, "Sample"_a,
          doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &GroundMspiIgc::footprint_resolution_sample, "Line"_a, "Sample"_a,
          doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr", &GroundMspiIgc::cf_look_vector_arr,
          "ln_start"_a, "smp_start"_a, "nline"_a, "nsamp"_a,
          "nsubpixel_line"_a = 1, "nsubpixel_sample"_a = 1,
          "nintegration_step"_a = 1, doc("cf_look_vector_arr"));
    c.def("__dem",
          nb::overload_cast<const std::shared_ptr<Dem>&>(&GroundMspiIgc::dem),
          "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem", [](const GroundMspiIgc& self) { return self.dem_ptr(); },
        [](GroundMspiIgc& self, const std::shared_ptr<Dem>& D) { self.dem(D); },
        doc("dem_ptr"));
    c.def("add_identity_gradient", &GroundMspiIgc::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_rw(
        "band", nb::overload_cast<>(&GroundMspiIgc::band, nb::const_),
        [](GroundMspiIgc& self, const int& v) { self.band(v); }, doc("band"));
    c.def_prop_ro("ipi", nb::overload_cast<>(&GroundMspiIgc::ipi, nb::const_),
                  doc("ipi"));
    c.def_prop_ro("resolution",
                  nb::overload_cast<>(&GroundMspiIgc::resolution, nb::const_),
                  doc("resolution"));
    c.def_prop_ro(
        "maximum_height",
        nb::overload_cast<>(&GroundMspiIgc::maximum_height, nb::const_),
        doc("maximum_height"));
    c.def_prop_rw(
        "refraction",
        nb::overload_cast<>(&GroundMspiIgc::refraction, nb::const_),
        [](GroundMspiIgc& self, const std::shared_ptr<Refraction>& v) {
          self.refraction(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("refraction"));
    c.def_prop_rw(
        "velocity_aberration",
        nb::overload_cast<>(&GroundMspiIgc::velocity_aberration, nb::const_),
        [](GroundMspiIgc& self, const std::shared_ptr<VelocityAberration>& v) {
          self.velocity_aberration(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("velocity_aberration"));
    c.def_prop_ro("naif_code",
                  nb::overload_cast<>(&GroundMspiIgc::naif_code, nb::const_),
                  doc("naif_code"));
    c.def_prop_ro(
        "cartesian_fixed",
        nb::overload_cast<>(&GroundMspiIgc::cartesian_fixed, nb::const_),
        doc("cartesian_fixed"));
    c.def_prop_rw(
        "image", nb::overload_cast<>(&GroundMspiIgc::image, nb::const_),
        [](GroundMspiIgc& self, const std::shared_ptr<RasterImage>& v) {
          self.image(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&GroundMspiIgc::image_multi_band, nb::const_),
        [](GroundMspiIgc& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&GroundMspiIgc::image_mask, nb::const_),
        [](GroundMspiIgc& self, const std::shared_ptr<ImageMask>& v) {
          self.image_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&GroundMspiIgc::ground_mask, nb::const_),
        [](GroundMspiIgc& self, const std::shared_ptr<GroundMask>& v) {
          self.ground_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&GroundMspiIgc::number_line, nb::const_),
                  doc("number_line"));
    c.def_prop_ro(
        "number_sample",
        nb::overload_cast<>(&GroundMspiIgc::number_sample, nb::const_),
        doc("number_sample"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&GroundMspiIgc::number_band, nb::const_),
                  doc("number_band"));
    c.def_prop_rw(
        "title", nb::overload_cast<>(&GroundMspiIgc::title, nb::const_),
        [](GroundMspiIgc& self, const std::string& v) { self.title(v); },
        doc("title"));
    c.def_prop_ro("has_time",
                  nb::overload_cast<>(&GroundMspiIgc::has_time, nb::const_),
                  doc("has_time"));
    c.def("_v_parameter",
          nb::overload_cast<>(&GroundMspiIgc::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](GroundMspiIgc& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&GroundMspiIgc::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](GroundMspiIgc& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&GroundMspiIgc::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&GroundMspiIgc::parameter_subset, nb::const_));
    c.def(
        "_v_parameter_subset",
        [](GroundMspiIgc& self, const blitz::Array<double, 1>& v) {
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
          nb::overload_cast<>(&GroundMspiIgc::parameter_with_derivative_subset,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](GroundMspiIgc& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&GroundMspiIgc::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&GroundMspiIgc::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization_dir(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&GroundMspiIgc::resolution_meter, nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<GroundMspiIgc>();
  }
}

// Python bindings for igc_rolling_shutter.h (converted from igc_rolling_shutter.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_nb_extras.h"
#include "igc_rolling_shutter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_igc_rolling_shutter(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): ImageGroundConnection; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IgcRollingShutter");
    nb::class_<IgcRollingShutter> c(m, "IgcRollingShutter", doc(),
                                    nb::dynamic_attr(),
                                    nb::is_weak_referenceable());
    nb::enum_<IgcRollingShutter::RollDirection>(c, "RollDirection",
                                                nb::is_arithmetic())
        .value("ROLL_LINE_DIRECTION", IgcRollingShutter::ROLL_LINE_DIRECTION)
        .value("ROLL_SAMPLE_DIRECTION",
               IgcRollingShutter::ROLL_SAMPLE_DIRECTION)
        .export_values();
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<TimeTable>& Time_table,
                      const std::shared_ptr<Camera>& Cam,
                      const std::shared_ptr<Dem>& D,
                      const std::shared_ptr<RasterImage>& Img,
                      IgcRollingShutter::RollDirection Roll_direction,
                      const std::string& Title) {
            return std::make_shared<IgcRollingShutter>(
                Orb, Time_table, Cam, D, Img, Roll_direction, Title);
          }),
          "Orb"_a, "Time_table"_a, "Cam"_a, "D"_a, "Img"_a.none(),
          "Roll_direction"_a = IgcRollingShutter::ROLL_LINE_DIRECTION,
          "Title"_a = "");
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<TimeTable>& Time_table,
                      const std::shared_ptr<Camera>& Cam,
                      const std::shared_ptr<Dem>& D,
                      const std::shared_ptr<RasterImage>& Img,
                      IgcRollingShutter::RollDirection Roll_direction,
                      const std::string& Title,
                      const std::shared_ptr<Refraction>& Ref, double Resolution,
                      int Band, double Max_height) {
            return std::make_shared<IgcRollingShutter>(
                Orb, Time_table, Cam, D, Img, Roll_direction, Title, Ref,
                Resolution, Band, Max_height);
          }),
          "Orb"_a, "Time_table"_a, "Cam"_a, "D"_a, "Img"_a.none(),
          "Roll_direction"_a, "Title"_a, "Ref"_a.none(), "Resolution"_a = 30,
          "Band"_a = 0, "Max_height"_a = 9000);
    c.def(
        "cf_look_vector",
        [](const IgcRollingShutter& self, const ImageCoordinate& Ic) {
          CartesianFixedLookVector out0{};
          std::shared_ptr<CartesianFixed> out1{};
          self.cf_look_vector(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("cf_look_vector"));
    c.def("ground_coordinate_dem", &IgcRollingShutter::ground_coordinate_dem,
          "Ic"_a, "D"_a, doc("ground_coordinate_dem"));
    c.def("image_coordinate", &IgcRollingShutter::image_coordinate, "Gc"_a,
          doc("image_coordinate"));
    c.def("cf_look_vector_lv",
          nb::overload_cast<const ImageCoordinate&>(
              &IgcRollingShutter::cf_look_vector_lv, nb::const_),
          "Ic"_a, doc("cf_look_vector_lv"));
    c.def("cf_look_vector_pos",
          nb::overload_cast<const ImageCoordinate&>(
              &IgcRollingShutter::cf_look_vector_pos, nb::const_),
          "Ic"_a, doc("cf_look_vector_pos"));
    c.def("collinearity_residual", &IgcRollingShutter::collinearity_residual,
          "Gc"_a, "Ic_actual"_a, doc("collinearity_residual"));
    c.def("collinearity_residual_jacobian",
          &IgcRollingShutter::collinearity_residual_jacobian, "Gc"_a,
          "Ic_actual"_a, doc("collinearity_residual_jacobian"));
    c.def(
        "compare_igc",
        [](const IgcRollingShutter& self,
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
    c.def("ground_coordinate", &IgcRollingShutter::ground_coordinate, "Ic"_a,
          doc("ground_coordinate"));
    c.def("ground_coordinate_approx_height",
          &IgcRollingShutter::ground_coordinate_approx_height, "Ic"_a, "H"_a,
          doc("ground_coordinate_approx_height"));
    c.def(
        "image_coordinate_with_status",
        [](const IgcRollingShutter& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_with_status(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_with_status"));
    c.def(
        "image_coordinate_extended",
        [](const IgcRollingShutter& self, const GroundCoordinate& Gc) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("image_coordinate_extended"));
    c.def("image_coordinate_jac_cf",
          &IgcRollingShutter::image_coordinate_jac_cf, "Gc"_a,
          doc("image_coordinate_jac_cf"));
    c.def("image_coordinate_jac_cf_fd",
          &IgcRollingShutter::image_coordinate_jac_cf_fd, "Gc"_a, "Step_size"_a,
          doc("image_coordinate_jac_cf_fd"));
    c.def("image_coordinate_jac_parm",
          &IgcRollingShutter::image_coordinate_jac_parm, "Gc"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm_fd",
          &IgcRollingShutter::image_coordinate_jac_parm_fd, "Gc"_a, "Eps"_a,
          doc("image_coordinate_jac_parm_fd"));
    c.def("cover", &IgcRollingShutter::cover, "Mi"_a, "boundary"_a = 0,
          doc("cover"));
    c.def("notify_change", &IgcRollingShutter::notify_change,
          doc("notify_change"));
    c.def("pixel_time", &IgcRollingShutter::pixel_time, "Ic"_a,
          doc("pixel_time"));
    c.def("resolution_meter",
          nb::overload_cast<const ImageCoordinate&>(
              &IgcRollingShutter::resolution_meter, nb::const_),
          "Ic"_a, doc("resolution_meter"));
    c.def("footprint_resolution_line",
          &IgcRollingShutter::footprint_resolution_line, "Line"_a, "Sample"_a,
          doc("footprint_resolution_line"));
    c.def("footprint_resolution_sample",
          &IgcRollingShutter::footprint_resolution_sample, "Line"_a, "Sample"_a,
          doc("footprint_resolution_sample"));
    c.def("cf_look_vector_arr", &IgcRollingShutter::cf_look_vector_arr,
          "ln_start"_a, "smp_start"_a, "nline"_a, "nsamp"_a,
          "nsubpixel_line"_a = 1, "nsubpixel_sample"_a = 1,
          "nintegration_step"_a = 1, doc("cf_look_vector_arr"));
    c.def(
        "__dem",
        nb::overload_cast<const std::shared_ptr<Dem>&>(&IgcRollingShutter::dem),
        "D"_a, doc("dem"));
    // dem: a settable property, as ImageGroundConnection's.
    c.def_prop_rw(
        "dem", [](const IgcRollingShutter& self) { return self.dem_ptr(); },
        [](IgcRollingShutter& self, const std::shared_ptr<Dem>& D) {
          self.dem(D);
        },
        doc("dem_ptr"));
    c.def("add_identity_gradient", &IgcRollingShutter::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_rw(
        "orbit", nb::overload_cast<>(&IgcRollingShutter::orbit, nb::const_),
        [](IgcRollingShutter& self, const std::shared_ptr<Orbit>& v) {
          self.orbit(v);
        },
        doc("orbit"));
    c.def_prop_rw(
        "time_table",
        nb::overload_cast<>(&IgcRollingShutter::time_table, nb::const_),
        [](IgcRollingShutter& self, const std::shared_ptr<TimeTable>& v) {
          self.time_table(v);
        },
        doc("time_table"));
    c.def_prop_rw(
        "camera", nb::overload_cast<>(&IgcRollingShutter::camera, nb::const_),
        [](IgcRollingShutter& self, const std::shared_ptr<Camera>& v) {
          self.camera(v);
        },
        doc("camera"));
    c.def_prop_rw(
        "resolution",
        nb::overload_cast<>(&IgcRollingShutter::resolution, nb::const_),
        [](IgcRollingShutter& self, const double& v) { self.resolution(v); },
        doc("resolution"));
    c.def_prop_rw(
        "refraction",
        nb::overload_cast<>(&IgcRollingShutter::refraction, nb::const_),
        [](IgcRollingShutter& self, const std::shared_ptr<Refraction>& v) {
          self.refraction(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("refraction"));
    c.def_prop_rw(
        "band", nb::overload_cast<>(&IgcRollingShutter::band, nb::const_),
        [](IgcRollingShutter& self, const int& v) { self.band(v); },
        doc("band"));
    c.def_prop_rw(
        "max_height",
        nb::overload_cast<>(&IgcRollingShutter::max_height, nb::const_),
        [](IgcRollingShutter& self, const double& v) { self.max_height(v); },
        doc("max_height"));
    c.def_prop_ro(
        "naif_code",
        nb::overload_cast<>(&IgcRollingShutter::naif_code, nb::const_),
        doc("naif_code"));
    c.def_prop_ro(
        "cartesian_fixed",
        nb::overload_cast<>(&IgcRollingShutter::cartesian_fixed, nb::const_),
        doc("cartesian_fixed"));
    c.def_prop_rw(
        "image", nb::overload_cast<>(&IgcRollingShutter::image, nb::const_),
        [](IgcRollingShutter& self, const std::shared_ptr<RasterImage>& v) {
          self.image(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image"));
    c.def_prop_rw(
        "image_multi_band",
        nb::overload_cast<>(&IgcRollingShutter::image_multi_band, nb::const_),
        [](IgcRollingShutter& self,
           const std::shared_ptr<RasterImageMultiBand>& v) {
          self.image_multi_band(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_multi_band"));
    c.def_prop_rw(
        "image_mask",
        nb::overload_cast<>(&IgcRollingShutter::image_mask, nb::const_),
        [](IgcRollingShutter& self, const std::shared_ptr<ImageMask>& v) {
          self.image_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_mask"));
    c.def_prop_rw(
        "ground_mask",
        nb::overload_cast<>(&IgcRollingShutter::ground_mask, nb::const_),
        [](IgcRollingShutter& self, const std::shared_ptr<GroundMask>& v) {
          self.ground_mask(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("ground_mask"));
    c.def_prop_ro(
        "number_line",
        nb::overload_cast<>(&IgcRollingShutter::number_line, nb::const_),
        doc("number_line"));
    c.def_prop_ro(
        "number_sample",
        nb::overload_cast<>(&IgcRollingShutter::number_sample, nb::const_),
        doc("number_sample"));
    c.def_prop_ro(
        "number_band",
        nb::overload_cast<>(&IgcRollingShutter::number_band, nb::const_),
        doc("number_band"));
    c.def_prop_rw(
        "title", nb::overload_cast<>(&IgcRollingShutter::title, nb::const_),
        [](IgcRollingShutter& self, const std::string& v) { self.title(v); },
        doc("title"));
    c.def_prop_ro("has_time",
                  nb::overload_cast<>(&IgcRollingShutter::has_time, nb::const_),
                  doc("has_time"));
    c.def("_v_parameter",
          nb::overload_cast<>(&IgcRollingShutter::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](IgcRollingShutter& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          nb::overload_cast<>(&IgcRollingShutter::parameter_with_derivative,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](IgcRollingShutter& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&IgcRollingShutter::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def(
        "_v_parameter_subset",
        nb::overload_cast<>(&IgcRollingShutter::parameter_subset, nb::const_));
    c.def(
        "_v_parameter_subset",
        [](IgcRollingShutter& self, const blitz::Array<double, 1>& v) {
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
            &IgcRollingShutter::parameter_with_derivative_subset, nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](IgcRollingShutter& self, const ArrayAd<double, 1>& v) {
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
                  nb::overload_cast<>(&IgcRollingShutter::parameter_name_subset,
                                      nb::const_),
                  doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&IgcRollingShutter::parameter_mask, nb::const_),
        doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("resolution_meter",
          nb::overload_cast<>(&IgcRollingShutter::resolution_meter, nb::const_),
          doc("resolution_meter"));
    // The python methods of ImageGroundConnection (a virtual base: not inherited).
    geocal_nb::igc_extras(c);
    cxx_python_rules_nb::register_type<IgcRollingShutter>();
  }
}

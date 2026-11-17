// Python bindings for geocal_time.h, glas_gfm_camera.h (converted from glas_gfm_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "glas_gfm_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_glas_gfm_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GlasGfmCamera");
    nb::class_<GlasGfmCamera, Camera> c(m, "GlasGfmCamera", doc());
    c.def(nb::new_([](int Number_line, int Number_sample) {
            return std::make_shared<GlasGfmCamera>(Number_line, Number_sample);
          }),
          "Number_line"_a = 1, "Number_sample"_a = 256);
    c.def(
        nb::new_([](const Camera& Cam, int Band, double Delta_sample,
                    const std::string& Band_type, double Band_wavelength,
                    double Focal_length_meter, const Time& Focal_length_time) {
          return std::make_shared<GlasGfmCamera>(
              Cam, Band, Delta_sample, Band_type, Band_wavelength,
              Focal_length_meter, Focal_length_time);
        }),
        "Cam"_a, "Band"_a, "Delta_sample"_a, "Band_type"_a = "N",
        "Band_wavelength"_a = 1.45, "Focal_length_meter"_a = 1.0,
        "Focal_length_time"_a = Time::time_j2000(0));
    c.def(nb::new_([](const Camera& Cam, int Band, double Delta_line,
                      double Delta_sample, const std::string& Band_type,
                      double Band_wavelength, double Focal_length_meter,
                      const Time& Focal_length_time) {
            return std::make_shared<GlasGfmCamera>(
                Cam, Band, Delta_line, Delta_sample, Band_type, Band_wavelength,
                Focal_length_meter, Focal_length_time);
          }),
          "Cam"_a, "Band"_a, "Delta_line"_a, "Delta_sample"_a,
          "Band_type"_a = "N", "Band_wavelength"_a = 1.45,
          "Focal_length_meter"_a = 1.0,
          "Focal_length_time"_a = Time::time_j2000(0));
    c.def("number_line",
          nb::overload_cast<int>(&GlasGfmCamera::number_line, nb::const_),
          "Band"_a, doc("number_line"));
    c.def("number_sample", &GlasGfmCamera::number_sample, "Band"_a,
          doc("number_sample"));
    c.def("set_number_line", &GlasGfmCamera::set_number_line, "V"_a,
          doc("set_number_line"));
    c.def("set_number_sample", &GlasGfmCamera::set_number_sample, "V"_a,
          doc("set_number_sample"));
    c.def("frame_coordinate", &GlasGfmCamera::frame_coordinate, "Sl"_a,
          "Band"_a, doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &GlasGfmCamera::frame_coordinate_with_derivative, "Sl"_a, "Band"_a,
          doc("frame_coordinate_with_derivative"));
    c.def(
        "frame_coordinate_to_xy",
        [](const GlasGfmCamera& self, const FrameCoordinate& F, int Band) {
          double out0{};
          double out1{};
          self.frame_coordinate_to_xy(F, Band, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "F"_a, "Band"_a, doc("frame_coordinate_to_xy"));
    c.def("sc_look_vector", &GlasGfmCamera::sc_look_vector, "F"_a, "Band"_a,
          doc("sc_look_vector"));
    c.def("sc_look_vector_with_derivative",
          &GlasGfmCamera::sc_look_vector_with_derivative, "F"_a, "Band"_a,
          doc("sc_look_vector_with_derivative"));
    c.def("field_alignment_fit", &GlasGfmCamera::field_alignment_fit, "Cam"_a,
          "Delta_sample"_a, "Band"_a = 0, doc("field_alignment_fit"));
    c.def("field_alignment_block",
          nb::overload_cast<int>(&GlasGfmCamera::field_alignment_block,
                                 nb::const_),
          "i"_a, doc("field_alignment_block"));
    c.def("field_alignment_block",
          nb::overload_cast<int, const blitz::Array<double, 5>&>(
              &GlasGfmCamera::field_alignment_block),
          "i"_a, "V"_a, doc("field_alignment_block"));
    c.def("field_alignment_block",
          nb::overload_cast<const Camera&, double, double, int>(
              &GlasGfmCamera::field_alignment_block),
          "cam"_a, "Delta_line"_a, "Delta_sample"_a, "Band"_a = 0,
          doc("field_alignment_block"));
    c.def(
        "compare_camera",
        [](const GlasGfmCamera& self, const Camera& Cam, int Band) {
          double out0{};
          double out1{};
          self.compare_camera(Cam, out0, out1, Band);
          return nb::make_tuple(out0, out1);
        },
        "Cam"_a, "Band"_a = 0, doc("compare_camera"));
    c.def_prop_rw(
        "focal_length",
        nb::overload_cast<>(&GlasGfmCamera::focal_length, nb::const_),
        [](GlasGfmCamera& self, const double& v) { self.focal_length(v); },
        doc("focal_length"));
    c.def_prop_rw(
        "focal_length_with_derivative",
        nb::overload_cast<>(&GlasGfmCamera::focal_length_with_derivative,
                            nb::const_),
        [](GlasGfmCamera& self, const AutoDerivative<double>& v) {
          self.focal_length_with_derivative(v);
        },
        doc("focal_length_with_derivative"));
    c.def_prop_rw(
        "frame_to_sc",
        nb::overload_cast<>(&GlasGfmCamera::frame_to_sc, nb::const_),
        [](GlasGfmCamera& self, const boost::math::quaternion<double>& v) {
          self.frame_to_sc(v);
        },
        doc("frame_to_sc"));
    c.def_prop_rw(
        "frame_to_sc_with_derivative",
        nb::overload_cast<>(&GlasGfmCamera::frame_to_sc_with_derivative,
                            nb::const_),
        [](GlasGfmCamera& self,
           const boost::math::quaternion<AutoDerivative<double>>& v) {
          self.frame_to_sc_with_derivative(v);
        },
        doc("frame_to_sc_with_derivative"));
    c.def_prop_rw(
        "id", nb::overload_cast<>(&GlasGfmCamera::id, nb::const_),
        [](GlasGfmCamera& self, const std::string& v) { self.id(v); },
        doc("id"));
    c.def_prop_ro("sensor_type",
                  nb::overload_cast<>(&GlasGfmCamera::sensor_type, nb::const_),
                  doc("sensor_type"));
    c.def_prop_rw(
        "fit_epsilon",
        nb::overload_cast<>(&GlasGfmCamera::fit_epsilon, nb::const_),
        [](GlasGfmCamera& self, const bool& v) { self.fit_epsilon(v); },
        doc("fit_epsilon"));
    c.def_prop_rw(
        "fit_beta", nb::overload_cast<>(&GlasGfmCamera::fit_beta, nb::const_),
        [](GlasGfmCamera& self, const bool& v) { self.fit_beta(v); },
        doc("fit_beta"));
    c.def_prop_rw(
        "fit_delta", nb::overload_cast<>(&GlasGfmCamera::fit_delta, nb::const_),
        [](GlasGfmCamera& self, const bool& v) { self.fit_delta(v); },
        doc("fit_delta"));
    c.def_prop_rw(
        "fit_focal_length",
        nb::overload_cast<>(&GlasGfmCamera::fit_focal_length, nb::const_),
        [](GlasGfmCamera& self, const bool& v) { self.fit_focal_length(v); },
        doc("fit_focal_length"));
    c.def_prop_rw(
        "band_type", nb::overload_cast<>(&GlasGfmCamera::band_type, nb::const_),
        [](GlasGfmCamera& self, const std::string& v) { self.band_type(v); },
        doc("band_type"));
    c.def_prop_rw(
        "band_wavelength",
        nb::overload_cast<>(&GlasGfmCamera::band_wavelength, nb::const_),
        [](GlasGfmCamera& self, const double& v) { self.band_wavelength(v); },
        doc("band_wavelength"));
    c.def_prop_rw(
        "band_index",
        nb::overload_cast<>(&GlasGfmCamera::band_index, nb::const_),
        [](GlasGfmCamera& self, const std::vector<int>& v) {
          self.band_index(v);
        },
        doc("band_index"));
    c.def_prop_rw(
        "irepband", nb::overload_cast<>(&GlasGfmCamera::irepband, nb::const_),
        [](GlasGfmCamera& self, const std::vector<std::string>& v) {
          self.irepband(v);
        },
        doc("irepband"));
    c.def_prop_rw(
        "isubcat", nb::overload_cast<>(&GlasGfmCamera::isubcat, nb::const_),
        [](GlasGfmCamera& self, const std::vector<std::string>& v) {
          self.isubcat(v);
        },
        doc("isubcat"));
    c.def_prop_rw(
        "focal_length_time",
        nb::overload_cast<>(&GlasGfmCamera::focal_length_time, nb::const_),
        [](GlasGfmCamera& self, const Time& v) { self.focal_length_time(v); },
        doc("focal_length_time"));
    c.def_prop_rw(
        "ppoff", nb::overload_cast<>(&GlasGfmCamera::ppoff, nb::const_),
        [](GlasGfmCamera& self, const blitz::Array<double, 1>& v) {
          self.ppoff(v);
        },
        doc("ppoff"));
    c.def_prop_rw(
        "angoff", nb::overload_cast<>(&GlasGfmCamera::angoff, nb::const_),
        [](GlasGfmCamera& self, const blitz::Array<double, 1>& v) {
          self.angoff(v);
        },
        doc("angoff"));
    c.def_prop_rw(
        "sample_number_first",
        nb::overload_cast<>(&GlasGfmCamera::sample_number_first, nb::const_),
        [](GlasGfmCamera& self, const double& v) {
          self.sample_number_first(v);
        },
        doc("sample_number_first"));
    c.def_prop_rw(
        "delta_sample_pair",
        nb::overload_cast<>(&GlasGfmCamera::delta_sample_pair, nb::const_),
        [](GlasGfmCamera& self, const double& v) { self.delta_sample_pair(v); },
        doc("delta_sample_pair"));
    c.def_prop_rw(
        "field_alignment",
        nb::overload_cast<>(&GlasGfmCamera::field_alignment, nb::const_),
        [](GlasGfmCamera& self, const blitz::Array<double, 2>& v) {
          self.field_alignment(v);
        },
        doc("field_alignment"));
    c.def_prop_rw(
        "field_angle_type",
        nb::overload_cast<>(&GlasGfmCamera::field_angle_type, nb::const_),
        [](GlasGfmCamera& self, const int& v) { self.field_angle_type(v); },
        doc("field_angle_type"));
    c.def_prop_rw(
        "field_angle_interpolation_type",
        nb::overload_cast<>(&GlasGfmCamera::field_angle_interpolation_type,
                            nb::const_),
        [](GlasGfmCamera& self, const int& v) {
          self.field_angle_interpolation_type(v);
        },
        doc("field_angle_interpolation_type"));
    c.def_prop_rw(
        "first_line_block",
        nb::overload_cast<>(&GlasGfmCamera::first_line_block, nb::const_),
        [](GlasGfmCamera& self, const blitz::Array<double, 1>& v) {
          self.first_line_block(v);
        },
        doc("first_line_block"));
    c.def_prop_rw(
        "first_sample_block",
        nb::overload_cast<>(&GlasGfmCamera::first_sample_block, nb::const_),
        [](GlasGfmCamera& self, const blitz::Array<double, 1>& v) {
          self.first_sample_block(v);
        },
        doc("first_sample_block"));
    c.def_prop_rw(
        "delta_line_block",
        nb::overload_cast<>(&GlasGfmCamera::delta_line_block, nb::const_),
        [](GlasGfmCamera& self, const blitz::Array<double, 1>& v) {
          self.delta_line_block(v);
        },
        doc("delta_line_block"));
    c.def_prop_rw(
        "delta_sample_block",
        nb::overload_cast<>(&GlasGfmCamera::delta_sample_block, nb::const_),
        [](GlasGfmCamera& self, const blitz::Array<double, 1>& v) {
          self.delta_sample_block(v);
        },
        doc("delta_sample_block"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GlasGfmCamera>();
  }
}

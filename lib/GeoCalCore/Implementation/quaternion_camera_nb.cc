// Python bindings for geocal_time.h, quaternion_camera.h (converted from quaternion_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "quaternion_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_quaternion_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuaternionCamera");
    nb::class_<QuaternionCamera, Camera> c(m, "QuaternionCamera", doc());
    nb::enum_<QuaternionCamera::FrameConvention>(c, "FrameConvention",
                                                 nb::is_arithmetic())
        .value("LINE_IS_X", QuaternionCamera::LINE_IS_X)
        .value("LINE_IS_Y", QuaternionCamera::LINE_IS_Y)
        .export_values();
    nb::enum_<QuaternionCamera::FrameDirection>(c, "FrameDirection",
                                                nb::is_arithmetic())
        .value("INCREASE_IS_POSITIVE", QuaternionCamera::INCREASE_IS_POSITIVE)
        .value("INCREASE_IS_NEGATIVE", QuaternionCamera::INCREASE_IS_NEGATIVE)
        .export_values();
    c.def(
        nb::new_([](const boost::math::quaternion<double>& frame_to_sc_q,
                    double Number_line, double Number_sample, double Line_pitch,
                    double Sample_pitch, double Focal_length,
                    const FrameCoordinate& Principal_point,
                    QuaternionCamera::FrameConvention Frame_convention,
                    QuaternionCamera::FrameDirection Line_direction,
                    QuaternionCamera::FrameDirection Sample_direction) {
          return std::make_shared<QuaternionCamera>(
              frame_to_sc_q, Number_line, Number_sample, Line_pitch,
              Sample_pitch, Focal_length, Principal_point, Frame_convention,
              Line_direction, Sample_direction);
        }),
        "frame_to_sc_q"_a, "Number_line"_a, "Number_sample"_a, "Line_pitch"_a,
        "Sample_pitch"_a, "Focal_length"_a, "Principal_point"_a,
        "Frame_convention"_a = QuaternionCamera::LINE_IS_X,
        "Line_direction"_a = QuaternionCamera::INCREASE_IS_POSITIVE,
        "Sample_direction"_a = QuaternionCamera::INCREASE_IS_POSITIVE);
    c.def(
        nb::new_([](const boost::math::quaternion<double>& frame_to_sc_q,
                    double Number_line, double Number_sample, double Line_pitch,
                    double Sample_pitch, double Focal_length,
                    const FrameCoordinate& Principal_point,
                    QuaternionCamera::FrameConvention Frame_convention,
                    QuaternionCamera::FrameDirection Line_direction,
                    QuaternionCamera::FrameDirection Sample_direction,
                    const blitz::Array<bool, 1>& Parameter_mask) {
          return std::make_shared<QuaternionCamera>(
              frame_to_sc_q, Number_line, Number_sample, Line_pitch,
              Sample_pitch, Focal_length, Principal_point, Frame_convention,
              Line_direction, Sample_direction, Parameter_mask);
        }),
        "frame_to_sc_q"_a, "Number_line"_a, "Number_sample"_a, "Line_pitch"_a,
        "Sample_pitch"_a, "Focal_length"_a, "Principal_point"_a,
        "Frame_convention"_a, "Line_direction"_a, "Sample_direction"_a,
        "Parameter_mask"_a);
    c.def(nb::new_([](const QuaternionCamera& V) {
            return std::make_shared<QuaternionCamera>(V);
          }),
          "V"_a);
    c.def("number_line", &QuaternionCamera::number_line, "Band"_a,
          doc("number_line"));
    c.def("number_sample", &QuaternionCamera::number_sample, "Band"_a,
          doc("number_sample"));
    c.def(
        "principal_point",
        nb::overload_cast<int>(&QuaternionCamera::principal_point, nb::const_),
        "B"_a, doc("principal_point"));
    c.def("principal_point",
          nb::overload_cast<int, const FrameCoordinate&>(
              &QuaternionCamera::principal_point),
          "B"_a, "Fc"_a, doc("principal_point"));
    c.def("principal_point_with_derivative",
          nb::overload_cast<int>(
              &QuaternionCamera::principal_point_with_derivative, nb::const_),
          "B"_a, doc("principal_point_with_derivative"));
    c.def("principal_point_with_derivative",
          nb::overload_cast<int, const FrameCoordinateWithDerivative&>(
              &QuaternionCamera::principal_point_with_derivative),
          "B"_a, "Fc"_a, doc("principal_point_with_derivative"));
    c.def("frame_coordinate", &QuaternionCamera::frame_coordinate, "Sl"_a,
          "Band"_a, doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &QuaternionCamera::frame_coordinate_with_derivative, "Sl"_a, "Band"_a,
          doc("frame_coordinate_with_derivative"));
    c.def("focal_plane_to_fc",
          nb::overload_cast<int, double, double>(
              &QuaternionCamera::focal_plane_to_fc, nb::const_),
          "Band"_a, "Xfp"_a, "Yfp"_a, doc("focal_plane_to_fc"));
    c.def("focal_plane_to_fc",
          nb::overload_cast<int, const AutoDerivative<double>&,
                            const AutoDerivative<double>&>(
              &QuaternionCamera::focal_plane_to_fc, nb::const_),
          "Band"_a, "Xfp"_a, "Yfp"_a, doc("focal_plane_to_fc"));
    c.def(
        "fc_to_focal_plane",
        [](const QuaternionCamera& self, const FrameCoordinate& Fc, int Band) {
          double out0{};
          double out1{};
          self.fc_to_focal_plane(Fc, Band, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Fc"_a, "Band"_a, doc("fc_to_focal_plane"));
    c.def(
        "fc_to_focal_plane",
        [](const QuaternionCamera& self,
           const FrameCoordinateWithDerivative& Fc, int Band) {
          AutoDerivative<double> out0{};
          AutoDerivative<double> out1{};
          self.fc_to_focal_plane(Fc, Band, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Fc"_a, "Band"_a, doc("fc_to_focal_plane"));
    c.def("sc_look_vector",
          nb::overload_cast<const FrameCoordinate&, int>(
              &QuaternionCamera::sc_look_vector, nb::const_),
          "F"_a, "Band"_a, doc("sc_look_vector"));
    c.def("sc_look_vector_with_derivative",
          &QuaternionCamera::sc_look_vector_with_derivative, "F"_a, "Band"_a,
          doc("sc_look_vector_with_derivative"));
    c.def("sc_look_vector",
          nb::overload_cast<const DcsLookVector&>(
              &QuaternionCamera::sc_look_vector, nb::const_),
          "Dlv"_a, doc("sc_look_vector"));
    c.def("dcs_look_vector",
          nb::overload_cast<const ScLookVector&>(
              &QuaternionCamera::dcs_look_vector, nb::const_),
          "Sl"_a, doc("dcs_look_vector"));
    c.def("dcs_look_vector",
          nb::overload_cast<const FrameCoordinate&, int>(
              &QuaternionCamera::dcs_look_vector, nb::const_),
          "F"_a, "Band"_a, doc("dcs_look_vector"));
    c.def("fit_principal_point_line",
          nb::overload_cast<int>(&QuaternionCamera::fit_principal_point_line,
                                 nb::const_),
          "Band"_a = 0, doc("fit_principal_point_line"));
    c.def("fit_principal_point_line",
          nb::overload_cast<bool, int>(
              &QuaternionCamera::fit_principal_point_line),
          "V"_a, "Band"_a = 0, doc("fit_principal_point_line"));
    c.def("fit_principal_point_sample",
          nb::overload_cast<int>(&QuaternionCamera::fit_principal_point_sample,
                                 nb::const_),
          "Band"_a = 0, doc("fit_principal_point_sample"));
    c.def("fit_principal_point_sample",
          nb::overload_cast<bool, int>(
              &QuaternionCamera::fit_principal_point_sample),
          "V"_a, "Band"_a = 0, doc("fit_principal_point_sample"));
    c.def(
        "dcs_to_focal_plane",
        [](const QuaternionCamera& self, int Band,
           const boost::math::quaternion<double>& Dcs) {
          double out0{};
          double out1{};
          self.dcs_to_focal_plane(Band, Dcs, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Band"_a, "Dcs"_a, doc("dcs_to_focal_plane"));
    c.def(
        "dcs_to_focal_plane",
        [](const QuaternionCamera& self, int Band,
           const boost::math::quaternion<AutoDerivative<double>>& Dcs) {
          AutoDerivative<double> out0{};
          AutoDerivative<double> out1{};
          self.dcs_to_focal_plane(Band, Dcs, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Band"_a, "Dcs"_a, doc("dcs_to_focal_plane"));
    c.def("focal_plane_to_dcs",
          nb::overload_cast<int, double, double>(
              &QuaternionCamera::focal_plane_to_dcs, nb::const_),
          "Band"_a, "Xfp"_a, "Yfp"_a, doc("focal_plane_to_dcs"));
    c.def("focal_plane_to_dcs",
          nb::overload_cast<int, const AutoDerivative<double>&,
                            const AutoDerivative<double>&>(
              &QuaternionCamera::focal_plane_to_dcs, nb::const_),
          "Band"_a, "Xfp"_a, "Yfp"_a, doc("focal_plane_to_dcs"));
    c.def_prop_rw(
        "focal_length",
        nb::overload_cast<>(&QuaternionCamera::focal_length, nb::const_),
        [](QuaternionCamera& self, const double& v) { self.focal_length(v); },
        doc("focal_length"));
    c.def_prop_rw(
        "focal_length_with_derivative",
        nb::overload_cast<>(&QuaternionCamera::focal_length_with_derivative,
                            nb::const_),
        [](QuaternionCamera& self, const AutoDerivative<double>& v) {
          self.focal_length_with_derivative(v);
        },
        doc("focal_length_with_derivative"));
    c.def_prop_rw(
        "line_pitch",
        nb::overload_cast<>(&QuaternionCamera::line_pitch, nb::const_),
        [](QuaternionCamera& self, const double& v) { self.line_pitch(v); },
        doc("line_pitch"));
    c.def_prop_rw(
        "line_pitch_with_derivative",
        nb::overload_cast<>(&QuaternionCamera::line_pitch_with_derivative,
                            nb::const_),
        [](QuaternionCamera& self, const AutoDerivative<double>& v) {
          self.line_pitch_with_derivative(v);
        },
        doc("line_pitch_with_derivative"));
    c.def_prop_rw(
        "sample_pitch",
        nb::overload_cast<>(&QuaternionCamera::sample_pitch, nb::const_),
        [](QuaternionCamera& self, const double& v) { self.sample_pitch(v); },
        doc("sample_pitch"));
    c.def_prop_rw(
        "sample_pitch_with_derivative",
        nb::overload_cast<>(&QuaternionCamera::sample_pitch_with_derivative,
                            nb::const_),
        [](QuaternionCamera& self, const AutoDerivative<double>& v) {
          self.sample_pitch_with_derivative(v);
        },
        doc("sample_pitch_with_derivative"));
    c.def_prop_rw(
        "frame_convention",
        nb::overload_cast<>(&QuaternionCamera::frame_convention, nb::const_),
        [](QuaternionCamera& self, const QuaternionCamera::FrameConvention& v) {
          self.frame_convention(v);
        },
        doc("frame_convention"));
    c.def_prop_rw(
        "line_direction",
        nb::overload_cast<>(&QuaternionCamera::line_direction, nb::const_),
        [](QuaternionCamera& self, const QuaternionCamera::FrameDirection& v) {
          self.line_direction(v);
        },
        doc("line_direction"));
    c.def_prop_rw(
        "sample_direction",
        nb::overload_cast<>(&QuaternionCamera::sample_direction, nb::const_),
        [](QuaternionCamera& self, const QuaternionCamera::FrameDirection& v) {
          self.sample_direction(v);
        },
        doc("sample_direction"));
    c.def_prop_rw(
        "frame_to_sc",
        nb::overload_cast<>(&QuaternionCamera::frame_to_sc, nb::const_),
        [](QuaternionCamera& self, const boost::math::quaternion<double>& v) {
          self.frame_to_sc(v);
        },
        doc("frame_to_sc"));
    c.def_prop_rw(
        "frame_to_sc_with_derivative",
        nb::overload_cast<>(&QuaternionCamera::frame_to_sc_with_derivative,
                            nb::const_),
        [](QuaternionCamera& self,
           const boost::math::quaternion<AutoDerivative<double>>& v) {
          self.frame_to_sc_with_derivative(v);
        },
        doc("frame_to_sc_with_derivative"));
    c.def_prop_rw(
        "ypr", nb::overload_cast<>(&QuaternionCamera::ypr, nb::const_),
        [](QuaternionCamera& self, const blitz::Array<double, 1>& v) {
          self.ypr(v);
        },
        doc("ypr"));
    c.def_prop_rw(
        "ypr_with_derivative",
        nb::overload_cast<>(&QuaternionCamera::ypr_with_derivative, nb::const_),
        [](QuaternionCamera& self,
           const blitz::Array<AutoDerivative<double>, 1>& v) {
          self.ypr_with_derivative(v);
        },
        doc("ypr_with_derivative"));
    c.def_prop_rw(
        "euler", nb::overload_cast<>(&QuaternionCamera::euler, nb::const_),
        [](QuaternionCamera& self, const blitz::Array<double, 1>& v) {
          self.euler(v);
        },
        doc("euler"));
    c.def_prop_rw(
        "euler_with_derivative",
        nb::overload_cast<>(&QuaternionCamera::euler_with_derivative,
                            nb::const_),
        [](QuaternionCamera& self,
           const blitz::Array<AutoDerivative<double>, 1>& v) {
          self.euler_with_derivative(v);
        },
        doc("euler_with_derivative"));
    c.def_prop_rw(
        "fit_epsilon",
        nb::overload_cast<>(&QuaternionCamera::fit_epsilon, nb::const_),
        [](QuaternionCamera& self, const bool& v) { self.fit_epsilon(v); },
        doc("fit_epsilon"));
    c.def_prop_rw(
        "fit_beta",
        nb::overload_cast<>(&QuaternionCamera::fit_beta, nb::const_),
        [](QuaternionCamera& self, const bool& v) { self.fit_beta(v); },
        doc("fit_beta"));
    c.def_prop_rw(
        "fit_delta",
        nb::overload_cast<>(&QuaternionCamera::fit_delta, nb::const_),
        [](QuaternionCamera& self, const bool& v) { self.fit_delta(v); },
        doc("fit_delta"));
    c.def_prop_rw(
        "fit_line_pitch",
        nb::overload_cast<>(&QuaternionCamera::fit_line_pitch, nb::const_),
        [](QuaternionCamera& self, const bool& v) { self.fit_line_pitch(v); },
        doc("fit_line_pitch"));
    c.def_prop_rw(
        "fit_sample_pitch",
        nb::overload_cast<>(&QuaternionCamera::fit_sample_pitch, nb::const_),
        [](QuaternionCamera& self, const bool& v) { self.fit_sample_pitch(v); },
        doc("fit_sample_pitch"));
    c.def_prop_rw(
        "fit_focal_length",
        nb::overload_cast<>(&QuaternionCamera::fit_focal_length, nb::const_),
        [](QuaternionCamera& self, const bool& v) { self.fit_focal_length(v); },
        doc("fit_focal_length"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuaternionCamera>();
  }
}

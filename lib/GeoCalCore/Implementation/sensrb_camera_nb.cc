// Python bindings for geocal_time.h, sensrb_camera.h (converted from sensrb_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "sensrb_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_sensrb_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SensrbCamera");
    nb::class_<SensrbCamera, QuaternionCamera> c(m, "SensrbCamera", doc());
    c.def(nb::new_([](const boost::math::quaternion<double>& Frame_to_sc_q,
                      double K1, double K2, double K3, double P1, double P2,
                      double B1, double B2, double Radial_distort_limit,
                      int Number_line, int Number_sample, double Line_pitch,
                      double Sample_pitch, double Focal_length,
                      const FrameCoordinate& Principal_point,
                      const std::string& Detection_type,
                      const std::string& Calibration_date,
                      QuaternionCamera::FrameConvention Frame_convention,
                      QuaternionCamera::FrameDirection Line_direction,
                      QuaternionCamera::FrameDirection Sample_direction) {
            return std::make_shared<SensrbCamera>(
                Frame_to_sc_q, K1, K2, K3, P1, P2, B1, B2, Radial_distort_limit,
                Number_line, Number_sample, Line_pitch, Sample_pitch,
                Focal_length, Principal_point, Detection_type, Calibration_date,
                Frame_convention, Line_direction, Sample_direction);
          }),
          "Frame_to_sc_q"_a, "K1"_a, "K2"_a, "K3"_a, "P1"_a, "P2"_a, "B1"_a,
          "B2"_a, "Radial_distort_limit"_a, "Number_line"_a, "Number_sample"_a,
          "Line_pitch"_a, "Sample_pitch"_a, "Focal_length"_a,
          "Principal_point"_a, "Detection_type"_a = "VIS",
          "Calibration_date"_a = "20000101",
          "Frame_convention"_a = QuaternionCamera::LINE_IS_Y,
          "Line_direction"_a = QuaternionCamera::INCREASE_IS_POSITIVE,
          "Sample_direction"_a = QuaternionCamera::INCREASE_IS_NEGATIVE);
    c.def_static(
        "quaternion_to_sensor_angle",
        [](const boost::math::quaternion<double>& Frame_to_sc_or_ned) {
          double out0{};
          double out1{};
          double out2{};
          SensrbCamera::quaternion_to_sensor_angle(Frame_to_sc_or_ned, out0,
                                                   out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Frame_to_sc_or_ned"_a, doc("quaternion_to_sensor_angle"));
    c.def_static("sensor_angle_to_quaternion",
                 &SensrbCamera::sensor_angle_to_quaternion, "Sensor_angle_1"_a,
                 "Sensor_angle_2"_a, "Sensor_angle_3"_a,
                 doc("sensor_angle_to_quaternion"));
    c.def_prop_ro("p_distort",
                  nb::overload_cast<>(&SensrbCamera::p_distort, nb::const_),
                  doc("p_distort"));
    c.def_prop_rw(
        "k1", nb::overload_cast<>(&SensrbCamera::k1, nb::const_),
        [](SensrbCamera& self, const double& v) { self.k1(v); }, doc("k1"));
    c.def_prop_rw(
        "k2", nb::overload_cast<>(&SensrbCamera::k2, nb::const_),
        [](SensrbCamera& self, const double& v) { self.k2(v); }, doc("k2"));
    c.def_prop_rw(
        "k3", nb::overload_cast<>(&SensrbCamera::k3, nb::const_),
        [](SensrbCamera& self, const double& v) { self.k3(v); }, doc("k3"));
    c.def_prop_rw(
        "p1", nb::overload_cast<>(&SensrbCamera::p1, nb::const_),
        [](SensrbCamera& self, const double& v) { self.p1(v); }, doc("p1"));
    c.def_prop_rw(
        "p2", nb::overload_cast<>(&SensrbCamera::p2, nb::const_),
        [](SensrbCamera& self, const double& v) { self.p2(v); }, doc("p2"));
    c.def_prop_rw(
        "b1", nb::overload_cast<>(&SensrbCamera::b1, nb::const_),
        [](SensrbCamera& self, const double& v) { self.b1(v); }, doc("b1"));
    c.def_prop_rw(
        "b2", nb::overload_cast<>(&SensrbCamera::b2, nb::const_),
        [](SensrbCamera& self, const double& v) { self.b2(v); }, doc("b2"));
    c.def_prop_rw(
        "radial_distort_limit",
        nb::overload_cast<>(&SensrbCamera::radial_distort_limit, nb::const_),
        [](SensrbCamera& self, const double& v) {
          self.radial_distort_limit(v);
        },
        doc("radial_distort_limit"));
    c.def_prop_rw(
        "calibration_date",
        nb::overload_cast<>(&SensrbCamera::calibration_date, nb::const_),
        [](SensrbCamera& self, const std::string& v) {
          self.calibration_date(v);
        },
        doc("calibration_date"));
    c.def_prop_rw(
        "detection_type",
        nb::overload_cast<>(&SensrbCamera::detection_type, nb::const_),
        [](SensrbCamera& self, const std::string& v) {
          self.detection_type(v);
        },
        doc("detection_type"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SensrbCamera>();
  }
}

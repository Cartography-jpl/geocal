// Python bindings for geocal_time.h, camera_radial_distortion.h (converted from camera_radial_distortion.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "camera_radial_distortion.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_camera_radial_distortion(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::CameraRadialDistortion");
    nb::class_<CameraRadialDistortion, QuaternionCamera> c(
        m, "CameraRadialDistortion", doc());
    c.def(nb::new_(
              [](const boost::math::quaternion<double>& Frame_to_sc_q,
                 const blitz::Array<double, 1>& K_distort, double Number_line,
                 double Number_sample, double Line_pitch, double Sample_pitch,
                 double Focal_length, const FrameCoordinate& Principal_point,
                 QuaternionCamera::FrameConvention Frame_convention,
                 QuaternionCamera::FrameDirection Line_direction,
                 QuaternionCamera::FrameDirection Sample_direction) {
                return std::make_shared<CameraRadialDistortion>(
                    Frame_to_sc_q, K_distort, Number_line, Number_sample,
                    Line_pitch, Sample_pitch, Focal_length, Principal_point,
                    Frame_convention, Line_direction, Sample_direction);
              }),
          "Frame_to_sc_q"_a, "K_distort"_a, "Number_line"_a, "Number_sample"_a,
          "Line_pitch"_a, "Sample_pitch"_a, "Focal_length"_a,
          "Principal_point"_a,
          "Frame_convention"_a = QuaternionCamera::LINE_IS_X,
          "Line_direction"_a = QuaternionCamera::INCREASE_IS_POSITIVE,
          "Sample_direction"_a = QuaternionCamera::INCREASE_IS_POSITIVE);
    c.def(nb::new_(
              [](const boost::math::quaternion<double>& Frame_to_sc_q,
                 const blitz::Array<double, 1>& K_distort, double Number_line,
                 double Number_sample, double Line_pitch, double Sample_pitch,
                 double Focal_length, const FrameCoordinate& Principal_point,
                 QuaternionCamera::FrameConvention Frame_convention,
                 QuaternionCamera::FrameDirection Line_direction,
                 QuaternionCamera::FrameDirection Sample_direction,
                 const blitz::Array<bool, 1>& Parameter_mask) {
                return std::make_shared<CameraRadialDistortion>(
                    Frame_to_sc_q, K_distort, Number_line, Number_sample,
                    Line_pitch, Sample_pitch, Focal_length, Principal_point,
                    Frame_convention, Line_direction, Sample_direction,
                    Parameter_mask);
              }),
          "Frame_to_sc_q"_a, "K_distort"_a, "Number_line"_a, "Number_sample"_a,
          "Line_pitch"_a, "Sample_pitch"_a, "Focal_length"_a,
          "Principal_point"_a, "Frame_convention"_a, "Line_direction"_a,
          "Sample_direction"_a, "Parameter_mask"_a);
    c.def_prop_ro(
        "k_distort",
        nb::overload_cast<>(&CameraRadialDistortion::k_distort, nb::const_),
        doc("k_distort"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CameraRadialDistortion>();
  }
}

// Python bindings for geocal_time.h, camera_radial_distortion_and_transform.h (converted from camera_radial_distortion_and_transform.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "camera_radial_distortion_and_transform.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_camera_radial_distortion_and_transform(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::CameraRadialDistortionAndTransform");
    nb::class_<CameraRadialDistortionAndTransform, CameraRadialDistortion> c(
        m, "CameraRadialDistortionAndTransform", doc());
    c.def(
        nb::new_([](const boost::math::quaternion<double>& Frame_to_sc_q,
                    const blitz::Array<double, 1>& K_distort,
                    double Number_line, double Number_sample, double Line_pitch,
                    double Sample_pitch, double Focal_length, int Bin_mode,
                    const blitz::Array<double, 1>& Ccd_off,
                    const blitz::Array<double, 1>& Ccd_cen,
                    const blitz::Array<double, 1>& T_off,
                    const blitz::Array<double, 2>& T_m,
                    const blitz::Array<double, 1>& Tinv_off,
                    const blitz::Array<double, 2>& Tinv_m) {
          return std::make_shared<CameraRadialDistortionAndTransform>(
              Frame_to_sc_q, K_distort, Number_line, Number_sample, Line_pitch,
              Sample_pitch, Focal_length, Bin_mode, Ccd_off, Ccd_cen, T_off,
              T_m, Tinv_off, Tinv_m);
        }),
        "Frame_to_sc_q"_a, "K_distort"_a, "Number_line"_a, "Number_sample"_a,
        "Line_pitch"_a, "Sample_pitch"_a, "Focal_length"_a, "Bin_mode"_a,
        "Ccd_off"_a, "Ccd_cen"_a, "T_off"_a, "T_m"_a, "Tinv_off"_a, "Tinv_m"_a);
    c.def_prop_rw(
        "bin_mode",
        nb::overload_cast<>(&CameraRadialDistortionAndTransform::bin_mode,
                            nb::const_),
        [](CameraRadialDistortionAndTransform& self, const int& v) {
          self.bin_mode(v);
        },
        doc("bin_mode"));
    c.def_prop_rw(
        "ccd_off",
        nb::overload_cast<>(&CameraRadialDistortionAndTransform::ccd_off,
                            nb::const_),
        [](CameraRadialDistortionAndTransform& self,
           const blitz::Array<double, 1>& v) { self.ccd_off(v); },
        doc("ccd_off"));
    c.def_prop_rw(
        "ccd_cen",
        nb::overload_cast<>(&CameraRadialDistortionAndTransform::ccd_cen,
                            nb::const_),
        [](CameraRadialDistortionAndTransform& self,
           const blitz::Array<double, 1>& v) { self.ccd_cen(v); },
        doc("ccd_cen"));
    c.def_prop_rw(
        "t_off",
        nb::overload_cast<>(&CameraRadialDistortionAndTransform::t_off,
                            nb::const_),
        [](CameraRadialDistortionAndTransform& self,
           const blitz::Array<double, 1>& v) { self.t_off(v); },
        doc("t_off"));
    c.def_prop_rw(
        "tinv_off",
        nb::overload_cast<>(&CameraRadialDistortionAndTransform::tinv_off,
                            nb::const_),
        [](CameraRadialDistortionAndTransform& self,
           const blitz::Array<double, 1>& v) { self.tinv_off(v); },
        doc("tinv_off"));
    c.def_prop_rw(
        "t_m",
        nb::overload_cast<>(&CameraRadialDistortionAndTransform::t_m,
                            nb::const_),
        [](CameraRadialDistortionAndTransform& self,
           const blitz::Array<double, 2>& v) { self.t_m(v); },
        doc("t_m"));
    c.def_prop_rw(
        "tinv_m",
        nb::overload_cast<>(&CameraRadialDistortionAndTransform::tinv_m,
                            nb::const_),
        [](CameraRadialDistortionAndTransform& self,
           const blitz::Array<double, 2>& v) { self.tinv_m(v); },
        doc("tinv_m"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CameraRadialDistortionAndTransform>();
  }
}

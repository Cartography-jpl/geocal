// Python bindings for geocal_time.h, mspi_camera.h (converted from mspi_camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "mspi_camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_mspi_camera(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MspiCamera");
    nb::class_<MspiCamera, QuaternionCamera> c(m, "MspiCamera", doc());
    c.def(nb::new_([](const std::string& Fname,
                      const std::string& Extra_config_file) {
            return std::make_shared<MspiCamera>(Fname, Extra_config_file);
          }),
          "Fname"_a, "Extra_config_file"_a = "");
    c.def(nb::new_([](const std::string& Fname,
                      const blitz::Array<double, 1>& Param) {
            return std::make_shared<MspiCamera>(Fname, Param);
          }),
          "Fname"_a, "Param"_a);
    c.def("read_config_file", &MspiCamera::read_config_file, "File_name"_a,
          "Extra_config_file"_a = "", doc("read_config_file"));
    c.def("angular_separation", &MspiCamera::angular_separation,
          "Reference_band"_a, "Target_band"_a, doc("angular_separation"));
    c.def(
        "paraxial_offset",
        [](const MspiCamera& self, int Band, const FrameCoordinate& F) {
          double out0{};
          double out1{};
          self.paraxial_offset(Band, F, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Band"_a, "F"_a, doc("paraxial_offset"));
    c.def("row_number", &MspiCamera::row_number, "Band"_a, doc("row_number"));
    c.def("band_number", &MspiCamera::band_number, "Row_number"_a,
          doc("band_number"));
    c.def_prop_rw(
        "file_name", nb::overload_cast<>(&MspiCamera::file_name, nb::const_),
        [](MspiCamera& self, const std::string& v) { self.file_name(v); },
        doc("file_name"));
    c.def_prop_rw(
        "granule_id", nb::overload_cast<>(&MspiCamera::granule_id, nb::const_),
        [](MspiCamera& self, const std::string& v) { self.granule_id(v); },
        doc("granule_id"));
    c.def_prop_ro("epsilon",
                  nb::overload_cast<>(&MspiCamera::epsilon, nb::const_),
                  doc("epsilon"));
    c.def_prop_ro("psi", nb::overload_cast<>(&MspiCamera::psi, nb::const_),
                  doc("psi"));
    c.def_prop_ro("theta", nb::overload_cast<>(&MspiCamera::theta, nb::const_),
                  doc("theta"));
    c.def_prop_ro("yaw", nb::overload_cast<>(&MspiCamera::yaw, nb::const_),
                  doc("yaw"));
    c.def_prop_ro("pitch", nb::overload_cast<>(&MspiCamera::pitch, nb::const_),
                  doc("pitch"));
    c.def_prop_ro("roll", nb::overload_cast<>(&MspiCamera::roll, nb::const_),
                  doc("roll"));
    c.def_prop_ro(
        "yaw_with_derivative",
        nb::overload_cast<>(&MspiCamera::yaw_with_derivative, nb::const_),
        doc("yaw_with_derivative"));
    c.def_prop_ro(
        "pitch_with_derivative",
        nb::overload_cast<>(&MspiCamera::pitch_with_derivative, nb::const_),
        doc("pitch_with_derivative"));
    c.def_prop_ro(
        "roll_with_derivative",
        nb::overload_cast<>(&MspiCamera::roll_with_derivative, nb::const_),
        doc("roll_with_derivative"));
    c.def_prop_ro("boresight_angle",
                  nb::overload_cast<>(&MspiCamera::boresight_angle, nb::const_),
                  doc("boresight_angle"));
    c.def_prop_ro("inversion",
                  nb::overload_cast<>(&MspiCamera::inversion, nb::const_),
                  doc("inversion"));
    c.def_prop_rw(
        "parameter_mask",
        nb::overload_cast<>(&MspiCamera::parameter_mask, nb::const_),
        [](MspiCamera& self, const blitz::Array<bool, 1>& v) {
          self.parameter_mask(v);
        },
        doc("parameter_mask"));
    c.def_prop_ro(
        "paraxial_transform",
        nb::overload_cast<>(&MspiCamera::paraxial_transform, nb::const_),
        doc("paraxial_transform"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<MspiCamera>();
  }
}

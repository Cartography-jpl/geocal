// Python bindings for argus_orbit.h, ecr.h, image_ground_connection.h, raster_image_multi_band_variable.h (converted from argus_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "argus_orbit.h"
#include "ecr.h"
#include "image_ground_connection.h"
#include "raster_image_multi_band_variable.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_argus_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ArgusOrbitData");
    nb::class_<ArgusOrbitData, AircraftOrbitData> c(m, "ArgusOrbitData", doc());
    c.def(nb::new_([](const Time& Tm, const std::string& File_name,
                      int Camera_number, const Geodetic& Position,
                      const std::array<double, 3>& Vel_fixed, double Roll,
                      double Pitch, double Heading) {
            return std::make_shared<ArgusOrbitData>(
                Tm, File_name, Camera_number, Position, Vel_fixed, Roll, Pitch,
                Heading);
          }),
          "Tm"_a, "File_name"_a, "Camera_number"_a, "Position"_a, "Vel_fixed"_a,
          "Roll"_a, "Pitch"_a, "Heading"_a);
    c.def("save_ortho", &ArgusOrbitData::save_ortho, "Mi"_a, "Cam"_a, "D"_a,
          "Fname"_a, "Type"_a, "Border"_a = 10, "Grid_spacing"_a = 1,
          doc("save_ortho"));
    c.def("add_ortho_to_image", &ArgusOrbitData::add_ortho_to_image, "M1"_a,
          "M2"_a, "M3"_a, "Cam"_a, "D"_a, "Border"_a = 10,
          doc("add_ortho_to_image"));
    c.def_static("mosaic", &ArgusOrbitData::mosaic, "Od"_a, "Cam"_a, "D"_a,
                 "Mi"_a, "Fname"_a, "Type"_a, "Border"_a = 10, doc("mosaic"));
    c.def("image", &ArgusOrbitData::image, "band"_a = 1, doc("image"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&ArgusOrbitData::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &ArgusOrbitData::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro(
        "camera_number",
        nb::overload_cast<>(&ArgusOrbitData::camera_number, nb::const_),
        doc("camera_number"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ArgusOrbitData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ArgusOrbit");
    nb::class_<ArgusOrbit, OrbitQuaternionList> c(m, "ArgusOrbit", doc());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<ArgusOrbit>(Fname);
          }),
          "Fname"_a);
    c.def("focal_length", &ArgusOrbit::focal_length, "camera_num"_a,
          doc("focal_length"));
    c.def("orbit_data",
          nb::overload_cast<Time>(&ArgusOrbit::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("nav", &ArgusOrbit::nav, "row"_a, "camera_num"_a, doc("nav"));
    c.def_prop_ro("number_row",
                  nb::overload_cast<>(&ArgusOrbit::number_row, nb::const_),
                  doc("number_row"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&ArgusOrbit::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &ArgusOrbit::resolved_file_name,
                  doc("resolved_file_name"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(&ArgusOrbit::orbit_data,
                                                       nb::const_),
          "T"_a, doc("orbit_data"));
    cxx_python_rules_nb::register_type<ArgusOrbit>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<ArgusOrbitData>>>(
            m, "Vector_ArgusOrbitData", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}

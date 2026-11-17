// Python bindings for ground_mspi_orbit.h (converted from ground_mspi_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ground_mspi_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ground_mspi_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GroundMspiOrbit");
    nb::class_<GroundMspiOrbit, Orbit> c(m, "GroundMspiOrbit", doc());
    c.def(nb::new_([](const Time& Start_time,
                      std::shared_ptr<GroundCoordinate>& Pos, double Azimuth,
                      double Start_elevation_angle, double Rotation_rate) {
            return std::make_shared<GroundMspiOrbit>(
                Start_time, Pos, Azimuth, Start_elevation_angle, Rotation_rate);
          }),
          "Start_time"_a, "Pos"_a, "Azimuth"_a, "Start_elevation_angle"_a,
          "Rotation_rate"_a);
    c.def("orbit_data",
          nb::overload_cast<Time>(&GroundMspiOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &GroundMspiOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro("start_time",
                  nb::overload_cast<>(&GroundMspiOrbit::start_time, nb::const_),
                  doc("start_time"));
    c.def_prop_ro("position",
                  nb::overload_cast<>(&GroundMspiOrbit::position, nb::const_),
                  doc("position"));
    c.def_prop_ro("azimuth",
                  nb::overload_cast<>(&GroundMspiOrbit::azimuth, nb::const_),
                  doc("azimuth"));
    c.def_prop_ro("start_elevation_angle",
                  nb::overload_cast<>(&GroundMspiOrbit::start_elevation_angle,
                                      nb::const_),
                  doc("start_elevation_angle"));
    c.def_prop_ro(
        "rotation_rate",
        nb::overload_cast<>(&GroundMspiOrbit::rotation_rate, nb::const_),
        doc("rotation_rate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization_dir(c);
    cxx_python_rules_nb::register_type<GroundMspiOrbit>();
  }
}

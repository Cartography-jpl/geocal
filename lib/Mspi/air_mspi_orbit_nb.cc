// Python bindings for air_mspi_orbit.h (converted from air_mspi_orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "air_mspi_orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_air_mspi_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AirMspiNavData");
    nb::class_<AirMspiNavData> c(m, "AirMspiNavData", doc(), nb::dynamic_attr(),
                                 nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<AirMspiNavData>(); }));
    c.def(nb::new_([](const blitz::Array<double, 1>& Raw_data,
                      const Datum& datum, bool Old_format) {
            return std::make_shared<AirMspiNavData>(Raw_data, datum,
                                                    Old_format);
          }),
          "Raw_data"_a, "datum"_a, "Old_format"_a);
    c.def_static("interpolate", &AirMspiNavData::interpolate, "N1"_a, "N2"_a,
                 "f"_a, doc("interpolate"));
    c.def_prop_rw(
        "velocity", [](const AirMspiNavData& self) { return self.velocity; },
        [](AirMspiNavData& self, nb::handle v) {
          self.velocity = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("velocity"));
    c.def_prop_rw(
        "ypr", [](const AirMspiNavData& self) { return self.ypr; },
        [](AirMspiNavData& self, nb::handle v) {
          self.ypr = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("ypr"));
    c.def_prop_rw(
        "ypr_rate", [](const AirMspiNavData& self) { return self.ypr_rate; },
        [](AirMspiNavData& self, nb::handle v) {
          self.ypr_rate = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("ypr_rate"));
    c.def_rw("position", &AirMspiNavData::position);
    c.def_rw("gimbal_pos", &AirMspiNavData::gimbal_pos);
    c.def_rw("gimbal_vel", &AirMspiNavData::gimbal_vel);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<AirMspiNavData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AirMspiOrbit");
    nb::class_<AirMspiOrbit, Orbit> c(m, "AirMspiOrbit", doc());
    c.def(nb::new_([](const std::string& Fname,
                      const std::shared_ptr<MspiGimbal>& Gim) {
            return std::make_shared<AirMspiOrbit>(Fname, Gim);
          }),
          "Fname"_a, "Gim"_a);
    c.def(nb::new_([](const std::string& Fname,
                      const std::shared_ptr<MspiGimbal>& Gim,
                      const std::shared_ptr<Datum>& D,
                      AircraftOrbitData::VerticalDefinition Def) {
            return std::make_shared<AirMspiOrbit>(Fname, Gim, D, Def);
          }),
          "Fname"_a, "Gim"_a, "D"_a,
          "Def"_a = AircraftOrbitData::GEODETIC_VERTICAL);
    c.def("gimbal_position", &AirMspiOrbit::gimbal_position, "T"_a,
          doc("gimbal_position"));
    c.def_prop_rw(
        "gimbal", nb::overload_cast<>(&AirMspiOrbit::gimbal, nb::const_),
        [](AirMspiOrbit& self, const std::shared_ptr<MspiGimbal>& v) {
          self.gimbal(v);
        },
        doc("gimbal"));
    c.def("nav_data",
          nb::overload_cast<int>(&AirMspiOrbit::nav_data, nb::const_),
          "Index"_a, doc("nav_data"));
    c.def("nav_data",
          nb::overload_cast<const Time&>(&AirMspiOrbit::nav_data, nb::const_),
          "T"_a, doc("nav_data"));
    c.def("orbit_data_index", &AirMspiOrbit::orbit_data_index, "Index"_a,
          doc("orbit_data_index"));
    c.def("orbit_data",
          nb::overload_cast<Time>(&AirMspiOrbit::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(
              &AirMspiOrbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_ro("data_version",
                  nb::overload_cast<>(&AirMspiOrbit::data_version, nb::const_),
                  doc("data_version"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&AirMspiOrbit::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &AirMspiOrbit::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro("datum",
                  nb::overload_cast<>(&AirMspiOrbit::datum, nb::const_),
                  doc("datum"));
    c.def_prop_ro(
        "flight_description",
        nb::overload_cast<>(&AirMspiOrbit::flight_description, nb::const_),
        doc("flight_description"));
    c.def_prop_ro("time_spacing",
                  nb::overload_cast<>(&AirMspiOrbit::time_spacing, nb::const_),
                  doc("time_spacing"));
    c.def_prop_ro("vertical_def",
                  nb::overload_cast<>(&AirMspiOrbit::vertical_def, nb::const_),
                  doc("vertical_def"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization_dir(c);
    cxx_python_rules_nb::register_type<AirMspiOrbit>();
  }
}

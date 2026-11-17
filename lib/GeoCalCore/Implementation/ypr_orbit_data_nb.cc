// Python bindings for ypr_orbit_data.h (converted from ypr_orbit_data.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ypr_orbit_data.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ypr_orbit_data(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::YprOrbitData");
    nb::class_<YprOrbitData, QuaternionOrbitData> c(m, "YprOrbitData", doc());
    c.def(nb::new_([](const QuaternionOrbitData& Od,
                      const std::string& Euler_order) {
            return std::make_shared<YprOrbitData>(Od, Euler_order);
          }),
          "Od"_a, "Euler_order"_a = "ZYX");
    c.def(nb::new_(
              [](const Time& Tm, const std::shared_ptr<CartesianFixed>& pos_cf,
                 const std::array<double, 3>& vel_fixed, double Yaw,
                 double Pitch, double Roll, const std::string& Euler_order) {
                return std::make_shared<YprOrbitData>(
                    Tm, pos_cf, vel_fixed, Yaw, Pitch, Roll, Euler_order);
              }),
          "Tm"_a, "pos_cf"_a, "vel_fixed"_a, "Yaw"_a, "Pitch"_a, "Roll"_a,
          "Euler_order"_a = "ZYX");
    c.def(
        nb::new_([](const Time& Tm,
                    const std::shared_ptr<CartesianInertial>& pos_ci,
                    const std::array<double, 3>& vel_inertial, double Yaw,
                    double Pitch, double Roll, const std::string& Euler_order) {
          return std::make_shared<YprOrbitData>(Tm, pos_ci, vel_inertial, Yaw,
                                                Pitch, Roll, Euler_order);
        }),
        "Tm"_a, "pos_ci"_a, "vel_inertial"_a, "Yaw"_a, "Pitch"_a, "Roll"_a,
        "Euler_order"_a = "ZYX");
    c.def_prop_ro("euler_angle1",
                  nb::overload_cast<>(&YprOrbitData::euler_angle1, nb::const_),
                  doc("euler_angle1"));
    c.def_prop_ro("euler_angle2",
                  nb::overload_cast<>(&YprOrbitData::euler_angle2, nb::const_),
                  doc("euler_angle2"));
    c.def_prop_ro("euler_angle3",
                  nb::overload_cast<>(&YprOrbitData::euler_angle3, nb::const_),
                  doc("euler_angle3"));
    c.def_prop_ro("yaw", nb::overload_cast<>(&YprOrbitData::yaw, nb::const_),
                  doc("yaw"));
    c.def_prop_ro("pitch",
                  nb::overload_cast<>(&YprOrbitData::pitch, nb::const_),
                  doc("pitch"));
    c.def_prop_ro("roll", nb::overload_cast<>(&YprOrbitData::roll, nb::const_),
                  doc("roll"));
    c.def_prop_ro("euler_order",
                  nb::overload_cast<>(&YprOrbitData::euler_order, nb::const_),
                  doc("euler_order"));
    c.def_prop_ro("orbital_to_ci",
                  nb::overload_cast<>(&YprOrbitData::orbital_to_ci, nb::const_),
                  doc("orbital_to_ci"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<YprOrbitData>();
  }
}

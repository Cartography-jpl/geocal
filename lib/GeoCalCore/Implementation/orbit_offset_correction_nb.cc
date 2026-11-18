// Python bindings for orbit_offset_correction.h (converted from orbit_offset_correction.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_offset_correction.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_orbit_offset_correction(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitOffsetCorrection");
    nb::class_<OrbitOffsetCorrection, OrbitCorrection> c(
        m, "OrbitOffsetCorrection", doc());
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb_uncorr,
                      bool Outside_is_error, bool Use_local_north_coordinate,
                      bool Fit_position_x, bool Fit_position_y,
                      bool Fit_position_z, bool Fit_yaw, bool Fit_pitch,
                      bool Fit_roll) {
            return std::make_shared<OrbitOffsetCorrection>(
                Orb_uncorr, Outside_is_error, Use_local_north_coordinate,
                Fit_position_x, Fit_position_y, Fit_position_z, Fit_yaw,
                Fit_pitch, Fit_roll);
          }),
          "Orb_uncorr"_a, "Outside_is_error"_a = false,
          "Use_local_north_coordinate"_a = false, "Fit_position_x"_a = true,
          "Fit_position_y"_a = true, "Fit_position_z"_a = true,
          "Fit_yaw"_a = true, "Fit_pitch"_a = true, "Fit_roll"_a = true);
    c.def("att_parm_to_match", &OrbitOffsetCorrection::att_parm_to_match,
          "Tm"_a, doc("att_parm_to_match"));
    c.def("update_quaterion", &OrbitOffsetCorrection::update_quaterion, "Ind"_a,
          "Q"_a, doc("update_quaterion"));
    c.def("insert_attitude_time_point",
          &OrbitOffsetCorrection::insert_attitude_time_point, "T_pt"_a,
          doc("insert_attitude_time_point"));
    c.def("insert_position_time_point",
          &OrbitOffsetCorrection::insert_position_time_point, "T_pt"_a,
          doc("insert_position_time_point"));
    c.def(
        "orbit_correction_parameter",
        [](const OrbitOffsetCorrection& self) {
          std::vector<std::shared_ptr<Time>> out0{};
          blitz::Array<double, 2> out1{};
          std::vector<std::shared_ptr<Time>> out2{};
          blitz::Array<double, 2> out3{};
          self.orbit_correction_parameter(out0, out1, out2, out3);
          return nb::make_tuple(out0, out1, out2, out3);
        },
        doc("orbit_correction_parameter"));
    c.def(
        "orbit_correction_yprt",
        [](const OrbitOffsetCorrection& self) {
          std::vector<std::shared_ptr<Time>> out0{};
          blitz::Array<double, 2> out1{};
          self.orbit_correction_yprt(out0, out1);
          return nb::make_tuple(out0, out1);
        },
        doc("orbit_correction_yprt"));
    c.def("pcorr_with_derivative",
          &OrbitOffsetCorrection::pcorr_with_derivative, "Tm"_a, "Pos_uncorr"_a,
          doc("pcorr_with_derivative"));
    c.def("pcorr", &OrbitOffsetCorrection::pcorr, "Tm"_a, "Pos_uncorr"_a,
          doc("pcorr"));
    c.def("acorr_with_derivative",
          &OrbitOffsetCorrection::acorr_with_derivative, "T"_a,
          doc("acorr_with_derivative"));
    c.def("acorr", &OrbitOffsetCorrection::acorr, "T"_a, doc("acorr"));
    c.def_prop_rw(
        "outside_is_error",
        nb::overload_cast<>(&OrbitOffsetCorrection::outside_is_error,
                            nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.outside_is_error(v);
        },
        doc("outside_is_error"));
    c.def_prop_rw(
        "fit_position_x",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_position_x, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.fit_position_x(v);
        },
        doc("fit_position_x"));
    c.def_prop_rw(
        "fit_position_y",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_position_y, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.fit_position_y(v);
        },
        doc("fit_position_y"));
    c.def_prop_rw(
        "fit_position_z",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_position_z, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.fit_position_z(v);
        },
        doc("fit_position_z"));
    c.def_prop_rw(
        "fit_position_e",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_position_e, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.fit_position_e(v);
        },
        doc("fit_position_e"));
    c.def_prop_rw(
        "fit_position_n",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_position_n, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.fit_position_n(v);
        },
        doc("fit_position_n"));
    c.def_prop_rw(
        "fit_position_u",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_position_u, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.fit_position_u(v);
        },
        doc("fit_position_u"));
    c.def_prop_rw(
        "use_local_north_coordinate",
        nb::overload_cast<>(&OrbitOffsetCorrection::use_local_north_coordinate,
                            nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) {
          self.use_local_north_coordinate(v);
        },
        doc("use_local_north_coordinate"));
    c.def_prop_rw(
        "fit_yaw",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_yaw, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) { self.fit_yaw(v); },
        doc("fit_yaw"));
    c.def_prop_rw(
        "fit_pitch",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_pitch, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) { self.fit_pitch(v); },
        doc("fit_pitch"));
    c.def_prop_rw(
        "fit_roll",
        nb::overload_cast<>(&OrbitOffsetCorrection::fit_roll, nb::const_),
        [](OrbitOffsetCorrection& self, const bool& v) { self.fit_roll(v); },
        doc("fit_roll"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitOffsetCorrection>();
  }
}

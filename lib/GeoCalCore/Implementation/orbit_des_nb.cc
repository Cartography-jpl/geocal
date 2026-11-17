// Python bindings for orbit_des.h (converted from orbit_des.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_des.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_orbit_des(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PosCsephb");
    nb::class_<PosCsephb> c(m, "PosCsephb", doc());
    nb::enum_<PosCsephb::EphemerisDataQuality>(c, "EphemerisDataQuality",
                                               nb::is_arithmetic())
        .value("EPHEMERIS_QUALITY_SUSPECT",
               PosCsephb::EPHEMERIS_QUALITY_SUSPECT)
        .value("EPHEMERIS_QUALITY_GOOD", PosCsephb::EPHEMERIS_QUALITY_GOOD)
        .export_values();
    nb::enum_<PosCsephb::InterpolationType>(c, "InterpolationType",
                                            nb::is_arithmetic())
        .value("NEAREST_NEIGHBOR", PosCsephb::NEAREST_NEIGHBOR)
        .value("LINEAR", PosCsephb::LINEAR)
        .value("LAGRANGE", PosCsephb::LAGRANGE)
        .export_values();
    nb::enum_<PosCsephb::LagrangeOrder>(c, "LagrangeOrder", nb::is_arithmetic())
        .value("NO_LAGRANGE", PosCsephb::NO_LAGRANGE)
        .value("LAGRANGE_1", PosCsephb::LAGRANGE_1)
        .value("LAGRANGE_3", PosCsephb::LAGRANGE_3)
        .value("LAGRANGE_5", PosCsephb::LAGRANGE_5)
        .value("LAGRANGE_7", PosCsephb::LAGRANGE_7)
        .export_values();
    nb::enum_<PosCsephb::PositionType>(c, "PositionType", nb::is_arithmetic())
        .value("SAME_AS_ORBIT", PosCsephb::SAME_AS_ORBIT)
        .value("CARTESIAN_FIXED", PosCsephb::CARTESIAN_FIXED)
        .value("CARTESIAN_INERTIAL", PosCsephb::CARTESIAN_INERTIAL)
        .export_values();
    nb::enum_<PosCsephb::EphemerisSource>(c, "EphemerisSource",
                                          nb::is_arithmetic())
        .value("PREDICTED", PosCsephb::PREDICTED)
        .value("ACTUAL", PosCsephb::ACTUAL)
        .value("REFINED", PosCsephb::REFINED)
        .export_values();
    c.def(nb::new_([](const blitz::Array<double, 2>& Pos, const Time& Tmin,
                      double Tstep, bool Is_cf,
                      PosCsephb::InterpolationType Itype,
                      PosCsephb::LagrangeOrder Lagrange_order,
                      PosCsephb::EphemerisDataQuality E_quality,
                      PosCsephb::EphemerisSource E_source) {
            return std::make_shared<PosCsephb>(Pos, Tmin, Tstep, Is_cf, Itype,
                                               Lagrange_order, E_quality,
                                               E_source);
          }),
          "Pos"_a, "Tmin"_a, "Tstep"_a, "Is_cf"_a,
          "Itype"_a = PosCsephb::LINEAR,
          "Lagrange_order"_a = PosCsephb::NO_LAGRANGE,
          "E_quality"_a = PosCsephb::EPHEMERIS_QUALITY_GOOD,
          "E_source"_a = PosCsephb::ACTUAL);
    c.def(nb::new_([](const Orbit& Orb, double Tstep,
                      PosCsephb::InterpolationType Itype,
                      PosCsephb::LagrangeOrder Lagrange_order,
                      PosCsephb::EphemerisDataQuality E_quality,
                      PosCsephb::EphemerisSource E_source,
                      PosCsephb::PositionType P_type) {
            return std::make_shared<PosCsephb>(
                Orb, Tstep, Itype, Lagrange_order, E_quality, E_source, P_type);
          }),
          "Orb"_a, "Tstep"_a, "Itype"_a = PosCsephb::LINEAR,
          "Lagrange_order"_a = PosCsephb::NO_LAGRANGE,
          "E_quality"_a = PosCsephb::EPHEMERIS_QUALITY_GOOD,
          "E_source"_a = PosCsephb::ACTUAL,
          "P_type"_a = PosCsephb::SAME_AS_ORBIT);
    c.def(nb::new_([](const Orbit& Orb, const Time& Min_time,
                      const Time& Max_time, double Tstep,
                      PosCsephb::InterpolationType Itype,
                      PosCsephb::LagrangeOrder Lagrange_order,
                      PosCsephb::EphemerisDataQuality E_quality,
                      PosCsephb::EphemerisSource E_source,
                      PosCsephb::PositionType P_type) {
            return std::make_shared<PosCsephb>(Orb, Min_time, Max_time, Tstep,
                                               Itype, Lagrange_order, E_quality,
                                               E_source, P_type);
          }),
          "Orb"_a, "Min_time"_a, "Max_time"_a, "Tstep"_a,
          "Itype"_a = PosCsephb::LINEAR,
          "Lagrange_order"_a = PosCsephb::NO_LAGRANGE,
          "E_quality"_a = PosCsephb::EPHEMERIS_QUALITY_GOOD,
          "E_source"_a = PosCsephb::ACTUAL,
          "P_type"_a = PosCsephb::SAME_AS_ORBIT);
    c.def("pos_vel",
          nb::overload_cast<const Time&>(&PosCsephb::pos_vel, nb::const_),
          "T"_a, doc("pos_vel"));
    c.def("pos_vel",
          nb::overload_cast<const TimeWithDerivative&>(&PosCsephb::pos_vel,
                                                       nb::const_),
          "T"_a, doc("pos_vel"));
    c.def(
        "min_time_split",
        [](const PosCsephb& self) {
          std::string out0{};
          std::string out1{};
          self.min_time_split(out0, out1);
          return nb::make_tuple(out0, out1);
        },
        doc("min_time_split"));
    c.def(
        "des_write",
        [](const PosCsephb& self, nb::object Os) -> decltype(auto) {
          cxx_python_rules_nb::py_ostream Os_os(Os);
          self.des_write(Os_os);
          Os_os.flush();
          return;
        },
        "Os"_a, doc("des_write"));
    c.def_static(
        "des_read",
        [](nb::object In) -> decltype(auto) {
          cxx_python_rules_nb::py_istream In_is(In);
          return PosCsephb::des_read(In_is);
        },
        "In"_a, doc("des_read"));
    c.def_prop_ro("is_cf", nb::overload_cast<>(&PosCsephb::is_cf, nb::const_),
                  doc("is_cf"));
    c.def_prop_ro("min_time",
                  nb::overload_cast<>(&PosCsephb::min_time, nb::const_),
                  doc("min_time"));
    c.def_prop_ro("max_time",
                  nb::overload_cast<>(&PosCsephb::max_time, nb::const_),
                  doc("max_time"));
    c.def_prop_ro("time_step",
                  nb::overload_cast<>(&PosCsephb::time_step, nb::const_),
                  doc("time_step"));
    c.def_prop_rw(
        "interpolation_type",
        nb::overload_cast<>(&PosCsephb::interpolation_type, nb::const_),
        [](PosCsephb& self, const PosCsephb::InterpolationType& v) {
          self.interpolation_type(v);
        },
        doc("interpolation_type"));
    c.def_prop_rw(
        "ephemeris_data_quality",
        nb::overload_cast<>(&PosCsephb::ephemeris_data_quality, nb::const_),
        [](PosCsephb& self, const PosCsephb::EphemerisDataQuality& v) {
          self.ephemeris_data_quality(v);
        },
        doc("ephemeris_data_quality"));
    c.def_prop_rw(
        "ephemeris_source",
        nb::overload_cast<>(&PosCsephb::ephemeris_source, nb::const_),
        [](PosCsephb& self, const PosCsephb::EphemerisSource& v) {
          self.ephemeris_source(v);
        },
        doc("ephemeris_source"));
    c.def_prop_rw(
        "lagrange_order",
        nb::overload_cast<>(&PosCsephb::lagrange_order, nb::const_),
        [](PosCsephb& self, const PosCsephb::LagrangeOrder& v) {
          self.lagrange_order(v);
        },
        doc("lagrange_order"));
    c.def_prop_rw(
        "id", nb::overload_cast<>(&PosCsephb::id, nb::const_),
        [](PosCsephb& self, const std::string& v) { self.id(v); }, doc("id"));
    c.def_prop_ro("position_data",
                  nb::overload_cast<>(&PosCsephb::position_data, nb::const_),
                  doc("position_data"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %pythoncode
    //   @property
    //   def qual_flag_eph(self):
    //       return self.ephemeris_data_quality
    //
    //   @property
    //   def interp_type_eph(self):
    //       return self.interpolation_type
    //
    //   @property
    //   def interp_order_eph(self):
    //       return self.lagrange_order
    //
    //   @property
    //   def ephem_flag(self):
    //       return self.ephemeris_source
    //
    //   @property
    //   def eci_ecf_ephem(self):
    //       return (1 if self.is_cf else 0)
    //
    //   @property
    //   def dt_ephem(self):
    //       return self.time_step
    //
    //   @property
    //   def date_ephem(self):
    //       return int(self.min_time_split()[0])
    //
    //   @property
    //   def t0_ephem(self):
    //       return float(self.min_time_split()[1])
    //
    //   @property
    //   def reserved_len(self):
    //       return 0
    //
    //   @property
    //   def num_ephem(self):
    //       return self.position_data.shape[0]
    //
    //   @property
    //   def ephem_x(self):
    //       return self.position_data[:,0]
    //
    //   @property
    //   def ephem_y(self):
    //       return self.position_data[:,1]
    //
    //   @property
    //   def ephem_z(self):
    //       return self.position_data[:,2]
    //
    cxx_python_rules_nb::register_type<PosCsephb>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::AttCsattb");
    nb::class_<AttCsattb> c(m, "AttCsattb", doc());
    nb::enum_<AttCsattb::AttitudeDataQuality>(c, "AttitudeDataQuality",
                                              nb::is_arithmetic())
        .value("ATTITUDE_QUALITY_SUSPECT", AttCsattb::ATTITUDE_QUALITY_SUSPECT)
        .value("ATTITUDE_QUALITY_GOOD", AttCsattb::ATTITUDE_QUALITY_GOOD)
        .export_values();
    nb::enum_<AttCsattb::InterpolationType>(c, "InterpolationType",
                                            nb::is_arithmetic())
        .value("NEAREST_NEIGHBOR", AttCsattb::NEAREST_NEIGHBOR)
        .value("LINEAR", AttCsattb::LINEAR)
        .value("LAGRANGE", AttCsattb::LAGRANGE)
        .export_values();
    nb::enum_<AttCsattb::LagrangeOrder>(c, "LagrangeOrder", nb::is_arithmetic())
        .value("NO_LAGRANGE", AttCsattb::NO_LAGRANGE)
        .value("LAGRANGE_1", AttCsattb::LAGRANGE_1)
        .value("LAGRANGE_3", AttCsattb::LAGRANGE_3)
        .value("LAGRANGE_5", AttCsattb::LAGRANGE_5)
        .value("LAGRANGE_7", AttCsattb::LAGRANGE_7)
        .export_values();
    nb::enum_<AttCsattb::AttitudeType>(c, "AttitudeType", nb::is_arithmetic())
        .value("SAME_AS_ORBIT", AttCsattb::SAME_AS_ORBIT)
        .value("CARTESIAN_FIXED", AttCsattb::CARTESIAN_FIXED)
        .value("CARTESIAN_INERTIAL", AttCsattb::CARTESIAN_INERTIAL)
        .export_values();
    nb::enum_<AttCsattb::AttitudeSource>(c, "AttitudeSource",
                                         nb::is_arithmetic())
        .value("PREDICTED", AttCsattb::PREDICTED)
        .value("ACTUAL", AttCsattb::ACTUAL)
        .value("REFINED", AttCsattb::REFINED)
        .export_values();
    c.def(nb::new_([](const blitz::Array<double, 2>& Att, const Time& Tmin,
                      double Tstep, bool Is_cf,
                      AttCsattb::InterpolationType Itype,
                      AttCsattb::LagrangeOrder Lagrange_order,
                      AttCsattb::AttitudeDataQuality A_quality,
                      AttCsattb::AttitudeSource A_source) {
            return std::make_shared<AttCsattb>(Att, Tmin, Tstep, Is_cf, Itype,
                                               Lagrange_order, A_quality,
                                               A_source);
          }),
          "Att"_a, "Tmin"_a, "Tstep"_a, "Is_cf"_a,
          "Itype"_a = AttCsattb::LINEAR,
          "Lagrange_order"_a = AttCsattb::NO_LAGRANGE,
          "A_quality"_a = AttCsattb::ATTITUDE_QUALITY_GOOD,
          "A_source"_a = AttCsattb::ACTUAL);
    c.def(nb::new_([](const Orbit& Orb, double Tstep,
                      AttCsattb::InterpolationType Itype,
                      AttCsattb::LagrangeOrder Lagrange_order,
                      AttCsattb::AttitudeDataQuality E_quality,
                      AttCsattb::AttitudeSource E_source,
                      AttCsattb::AttitudeType A_type) {
            return std::make_shared<AttCsattb>(
                Orb, Tstep, Itype, Lagrange_order, E_quality, E_source, A_type);
          }),
          "Orb"_a, "Tstep"_a, "Itype"_a = AttCsattb::LINEAR,
          "Lagrange_order"_a = AttCsattb::NO_LAGRANGE,
          "E_quality"_a = AttCsattb::ATTITUDE_QUALITY_GOOD,
          "E_source"_a = AttCsattb::ACTUAL,
          "A_type"_a = AttCsattb::SAME_AS_ORBIT);
    c.def(nb::new_([](const Orbit& Orb, const Time& Min_time,
                      const Time& Max_time, double Tstep,
                      AttCsattb::InterpolationType Itype,
                      AttCsattb::LagrangeOrder Lagrange_order,
                      AttCsattb::AttitudeDataQuality E_quality,
                      AttCsattb::AttitudeSource E_source,
                      AttCsattb::AttitudeType A_type) {
            return std::make_shared<AttCsattb>(Orb, Min_time, Max_time, Tstep,
                                               Itype, Lagrange_order, E_quality,
                                               E_source, A_type);
          }),
          "Orb"_a, "Min_time"_a, "Max_time"_a, "Tstep"_a,
          "Itype"_a = AttCsattb::LINEAR,
          "Lagrange_order"_a = AttCsattb::NO_LAGRANGE,
          "E_quality"_a = AttCsattb::ATTITUDE_QUALITY_GOOD,
          "E_source"_a = AttCsattb::ACTUAL,
          "A_type"_a = AttCsattb::SAME_AS_ORBIT);
    c.def("att_q",
          nb::overload_cast<const Time&>(&AttCsattb::att_q, nb::const_), "T"_a,
          doc("att_q"));
    c.def("att_q",
          nb::overload_cast<const TimeWithDerivative&>(&AttCsattb::att_q,
                                                       nb::const_),
          "T"_a, doc("att_q"));
    c.def(
        "min_time_split",
        [](const AttCsattb& self) {
          std::string out0{};
          std::string out1{};
          self.min_time_split(out0, out1);
          return nb::make_tuple(out0, out1);
        },
        doc("min_time_split"));
    c.def(
        "des_write",
        [](const AttCsattb& self, nb::object Os) -> decltype(auto) {
          cxx_python_rules_nb::py_ostream Os_os(Os);
          self.des_write(Os_os);
          Os_os.flush();
          return;
        },
        "Os"_a, doc("des_write"));
    c.def_static(
        "des_read",
        [](nb::object In) -> decltype(auto) {
          cxx_python_rules_nb::py_istream In_is(In);
          return AttCsattb::des_read(In_is);
        },
        "In"_a, doc("des_read"));
    c.def_prop_rw(
        "id", nb::overload_cast<>(&AttCsattb::id, nb::const_),
        [](AttCsattb& self, const std::string& v) { self.id(v); }, doc("id"));
    c.def_prop_ro("is_cf", nb::overload_cast<>(&AttCsattb::is_cf, nb::const_),
                  doc("is_cf"));
    c.def_prop_ro("min_time",
                  nb::overload_cast<>(&AttCsattb::min_time, nb::const_),
                  doc("min_time"));
    c.def_prop_ro("max_time",
                  nb::overload_cast<>(&AttCsattb::max_time, nb::const_),
                  doc("max_time"));
    c.def_prop_ro("time_step",
                  nb::overload_cast<>(&AttCsattb::time_step, nb::const_),
                  doc("time_step"));
    c.def_prop_rw(
        "interpolation_type",
        nb::overload_cast<>(&AttCsattb::interpolation_type, nb::const_),
        [](AttCsattb& self, const AttCsattb::InterpolationType& v) {
          self.interpolation_type(v);
        },
        doc("interpolation_type"));
    c.def_prop_rw(
        "attitude_data_quality",
        nb::overload_cast<>(&AttCsattb::attitude_data_quality, nb::const_),
        [](AttCsattb& self, const AttCsattb::AttitudeDataQuality& v) {
          self.attitude_data_quality(v);
        },
        doc("attitude_data_quality"));
    c.def_prop_rw(
        "attitude_source",
        nb::overload_cast<>(&AttCsattb::attitude_source, nb::const_),
        [](AttCsattb& self, const AttCsattb::AttitudeSource& v) {
          self.attitude_source(v);
        },
        doc("attitude_source"));
    c.def_prop_rw(
        "lagrange_order",
        nb::overload_cast<>(&AttCsattb::lagrange_order, nb::const_),
        [](AttCsattb& self, const AttCsattb::LagrangeOrder& v) {
          self.lagrange_order(v);
        },
        doc("lagrange_order"));
    c.def_prop_ro("attitude_data",
                  nb::overload_cast<>(&AttCsattb::attitude_data, nb::const_),
                  doc("attitude_data"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %pythoncode
    //   @property
    //   def qual_flag_att(self):
    //       return self.attitude_data_quality
    //
    //   @property
    //   def interp_type_att(self):
    //       return self.interpolation_type
    //
    //   @property
    //   def interp_order_att(self):
    //       return self.lagrange_order
    //
    //   @property
    //   def att_type(self):
    //       return self.attitude_source
    //
    //   @property
    //   def eci_ecf_att(self):
    //       return (1 if self.is_cf else 0)
    //
    //   @property
    //   def dt_att(self):
    //       return self.time_step
    //
    //   @property
    //   def date_att(self):
    //       return int(self.min_time_split()[0])
    //
    //   @property
    //   def t0_att(self):
    //       return float(self.min_time_split()[1])
    //
    //   @property
    //   def reserved_len(self):
    //       return 0
    //
    //   @property
    //   def num_att(self):
    //       return self.attitude_data.shape[0]
    //
    //   @property
    //   def q1(self):
    //       return self.attitude_data[:,0]
    //
    //   @property
    //   def q2(self):
    //       return self.attitude_data[:,1]
    //
    //   @property
    //   def q3(self):
    //       return self.attitude_data[:,2]
    //
    //   @property
    //   def q4(self):
    //       return self.attitude_data[:,3]
    //
    //
    cxx_python_rules_nb::register_type<AttCsattb>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitDes");
    nb::class_<OrbitDes, Orbit> c(m, "OrbitDes", doc());
    c.def(nb::new_([](const std::shared_ptr<PosCsephb>& Pos,
                      const std::shared_ptr<AttCsattb>& Att, int Naif_code) {
            return std::make_shared<OrbitDes>(Pos, Att, Naif_code);
          }),
          "Pos"_a, "Att"_a,
          "Naif_code"_a = static_cast<int>(Ecr::EARTH_NAIF_CODE));
    c.def("orbit_data",
          nb::overload_cast<Time>(&OrbitDes::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(&OrbitDes::orbit_data,
                                                       nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("convert_to_ci", &OrbitDes::convert_to_ci, doc("convert_to_ci"));
    c.def("convert_to_cf", &OrbitDes::convert_to_cf, doc("convert_to_cf"));
    c.def_prop_ro("pos_csephb",
                  nb::overload_cast<>(&OrbitDes::pos_csephb, nb::const_),
                  doc("pos_csephb"));
    c.def_prop_ro("att_csattb",
                  nb::overload_cast<>(&OrbitDes::att_csattb, nb::const_),
                  doc("att_csattb"));
    c.def_prop_rw(
        "naif_code", nb::overload_cast<>(&OrbitDes::naif_code, nb::const_),
        [](OrbitDes& self, const int& v) { self.naif_code(v); },
        doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitDes>();
  }
}

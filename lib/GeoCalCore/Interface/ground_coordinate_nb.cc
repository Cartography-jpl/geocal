// Python bindings for ground_coordinate.h (converted from ground_coordinate.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ground_coordinate.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// Not converted, not needed: an OUTPUT typemap (the converter returns OUTPUT arguments) (6x)
void init_ground_coordinate(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GroundCoordinate");
    nb::class_<GroundCoordinate> c(m, "GroundCoordinate", doc(),
                                   nb::dynamic_attr());
    c.def("convert_to_cf", &GroundCoordinate::convert_to_cf,
          doc("convert_to_cf"));
    c.def("naif_code", &GroundCoordinate::naif_code, doc("naif_code"));
    c.def_prop_ro("latitude",
                  nb::overload_cast<>(&GroundCoordinate::latitude, nb::const_),
                  doc("latitude"));
    c.def_prop_ro("longitude",
                  nb::overload_cast<>(&GroundCoordinate::longitude, nb::const_),
                  doc("longitude"));
    c.def_prop_ro("height_reference_surface",
                  nb::overload_cast<>(
                      &GroundCoordinate::height_reference_surface, nb::const_),
                  doc("height_reference_surface"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<GroundCoordinate>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CartesianInertial");
    nb::class_<CartesianInertial> c(m, "CartesianInertial", doc(),
                                    nb::dynamic_attr());
    c.def("convert_to_cf", &CartesianInertial::convert_to_cf, "T"_a,
          doc("convert_to_cf"));
    // The C++ fills a double[3][3]; python gets it back as a 3x3 array
    // (under SWIG the matrix was opaque, triage #73).
    c.def(
        "ci_to_cf",
        [](const CartesianInertial& self, const Time& T) {
          double r[3][3];
          self.ci_to_cf(T, r);
          blitz::Array<double, 2> res(3, 3);
          for(int i = 0; i < 3; ++i)
            for(int j = 0; j < 3; ++j)
              res(i, j) = r[i][j];
          return res;
        },
        "T"_a, doc("ci_to_cf"));
    c.def(
        "ci_to_cf_with_vel",
        [](const CartesianInertial& self, const Time& T) {
          double r[6][6];
          self.ci_to_cf_with_vel(T, r);
          blitz::Array<double, 2> res(6, 6);
          for(int i = 0; i < 6; ++i)
            for(int j = 0; j < 6; ++j)
              res(i, j) = r[i][j];
          return res;
        },
        "T"_a, doc("ci_to_cf_with_vel"));
    c.def("naif_code", &CartesianInertial::naif_code, doc("naif_code"));
    c.def("ci_to_cf_quat", &CartesianInertial::ci_to_cf_quat, "T"_a,
          doc("ci_to_cf_quat"));
    c.def("create", &CartesianInertial::create, "P"_a, doc("create"));
    c.def("reference_surface_intersect_approximate",
          &CartesianInertial::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def_prop_rw(
        "position", [](const CartesianInertial& self) { return self.position; },
        [](CartesianInertial& self, nb::handle v) {
          self.position = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("position"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<CartesianInertial>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CartesianFixed");
    nb::class_<CartesianFixed, GroundCoordinate> c(m, "CartesianFixed", doc());
    c.def("convert_to_ci", &CartesianFixed::convert_to_ci, "T"_a,
          doc("convert_to_ci"));
    c.def("naif_code", &CartesianFixed::naif_code, doc("naif_code"));
    c.def("convert_to_cf", &CartesianFixed::convert_to_cf,
          doc("convert_to_cf"));
    c.def("create",
          nb::overload_cast<std::array<double, 3>>(&CartesianFixed::create,
                                                   nb::const_),
          "P"_a, doc("create"));
    // The C++ fills a double[3][3]; python gets it back as a 3x3 array
    // (under SWIG the matrix was opaque, triage #73).
    c.def(
        "ci_to_cf",
        [](const CartesianFixed& self, const Time& T) {
          double r[3][3];
          self.ci_to_cf(T, r);
          blitz::Array<double, 2> res(3, 3);
          for(int i = 0; i < 3; ++i)
            for(int j = 0; j < 3; ++j)
              res(i, j) = r[i][j];
          return res;
        },
        "T"_a, doc("ci_to_cf"));
    c.def(
        "cf_to_ci_with_vel",
        [](const CartesianFixed& self, const Time& T) {
          double r[6][6];
          self.cf_to_ci_with_vel(T, r);
          blitz::Array<double, 2> res(6, 6);
          for(int i = 0; i < 6; ++i)
            for(int j = 0; j < 6; ++j)
              res(i, j) = r[i][j];
          return res;
        },
        "T"_a, doc("cf_to_ci_with_vel"));
    c.def("ci_to_cf_quat", &CartesianFixed::ci_to_cf_quat, "T"_a,
          doc("ci_to_cf_quat"));
    c.def("reference_surface_intersect_approximate",
          &CartesianFixed::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def_prop_ro(
        "min_radius_reference_surface",
        nb::overload_cast<>(&CartesianFixed::min_radius_reference_surface,
                            nb::const_),
        doc("min_radius_reference_surface"));
    c.def_prop_rw(
        "position", [](const CartesianFixed& self) { return self.position; },
        [](CartesianFixed& self, nb::handle v) {
          self.position = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("position"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<CartesianFixed>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::LnLookVector");
    nb::class_<LnLookVector, LookVector<double>> c(m, "LnLookVector", doc());
    c.def(nb::new_([]() { return std::make_shared<LnLookVector>(); }));
    c.def(nb::new_([](const CartesianFixedLookVector& Lv,
                      const GroundCoordinate& Ref_pt) {
            return std::make_shared<LnLookVector>(Lv, Ref_pt);
          }),
          "Lv"_a, "Ref_pt"_a);
    c.def(nb::new_([](double x, double y, double z) {
            return std::make_shared<LnLookVector>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(nb::new_([](const std::array<double, 3>& Lv) {
            return std::make_shared<LnLookVector>(Lv);
          }),
          "Lv"_a);
    c.def("to_cf", &LnLookVector::to_cf, "Ref_pt"_a, doc("to_cf"));
    c.def_static(
        "cf_to_enu",
        nb::overload_cast<const GroundCoordinate&>(&LnLookVector::cf_to_enu),
        "Ref_pt"_a, doc("cf_to_enu"));
    c.def_static(
        "enu_to_cf",
        nb::overload_cast<const GroundCoordinate&>(&LnLookVector::enu_to_cf),
        "Ref_pt"_a, doc("enu_to_cf"));
    c.def_static("solar_look_vector", &LnLookVector::solar_look_vector, "T"_a,
                 "Ref_pt"_a, doc("solar_look_vector"));
    c.def_static("body_look_vector", &LnLookVector::body_look_vector,
                 "Body_id"_a, "T"_a, "Ref_pt"_a, doc("body_look_vector"));
    c.def_prop_ro("view_azimuth",
                  nb::overload_cast<>(&LnLookVector::view_azimuth, nb::const_),
                  doc("view_azimuth"));
    c.def_prop_ro("view_zenith",
                  nb::overload_cast<>(&LnLookVector::view_zenith, nb::const_),
                  doc("view_zenith"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<LnLookVector>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::LnLookVectorWithDerivative");
    nb::class_<LnLookVectorWithDerivative, LookVector<AutoDerivative<double>>>
        c(m, "LnLookVectorWithDerivative", doc());
    c.def(nb::new_(
        []() { return std::make_shared<LnLookVectorWithDerivative>(); }));
    c.def(nb::new_([](const CartesianFixedLookVectorWithDerivative& Lv,
                      const GroundCoordinate& Ref_pt) {
            return std::make_shared<LnLookVectorWithDerivative>(Lv, Ref_pt);
          }),
          "Lv"_a, "Ref_pt"_a);
    c.def(nb::new_([](const AutoDerivative<double>& x,
                      const AutoDerivative<double>& y,
                      const AutoDerivative<double>& z) {
            return std::make_shared<LnLookVectorWithDerivative>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(nb::new_([](const std::array<AutoDerivative<double>, 3>& Lv) {
            return std::make_shared<LnLookVectorWithDerivative>(Lv);
          }),
          "Lv"_a);
    c.def("to_cf", &LnLookVectorWithDerivative::to_cf, "Ref_pt"_a,
          doc("to_cf"));
    c.def_prop_ro("view_azimuth",
                  nb::overload_cast<>(&LnLookVectorWithDerivative::view_azimuth,
                                      nb::const_),
                  doc("view_azimuth"));
    c.def_prop_ro("view_zenith",
                  nb::overload_cast<>(&LnLookVectorWithDerivative::view_zenith,
                                      nb::const_),
                  doc("view_zenith"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<LnLookVectorWithDerivative>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::CartesianFixedLookVector");
    nb::class_<CartesianFixedLookVector, LookVector<double>> c(
        m, "CartesianFixedLookVector", doc());
    c.def(nb::new_(
        []() { return std::make_shared<CartesianFixedLookVector>(); }));
    c.def(nb::new_([](const std::array<double, 3>& Lv) {
            return std::make_shared<CartesianFixedLookVector>(Lv);
          }),
          "Lv"_a);
    c.def(nb::new_([](double x, double y, double z) {
            return std::make_shared<CartesianFixedLookVector>(x, y, z);
          }),
          "x"_a, "y"_a, "z"_a);
    c.def(
        nb::new_([](const GroundCoordinate& From, const GroundCoordinate& To) {
          return std::make_shared<CartesianFixedLookVector>(From, To);
        }),
        "From"_a, "To"_a);
    c.def_static("solar_look_vector",
                 &CartesianFixedLookVector::solar_look_vector, "T"_a,
                 doc("solar_look_vector"));
    c.def_static("body_look_vector",
                 &CartesianFixedLookVector::body_look_vector, "Body_id"_a,
                 "T"_a, doc("body_look_vector"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CartesianFixedLookVector>();
  }
  m.def("distance", &distance, "G1"_a, "G2"_a,
        cxx_python_rules_nb::doc("GeoCal::distance"));
  m.def(
      "convert_position_and_velocity",
      [](const Time& T, const CartesianFixed& Cf,
         const std::array<double, 3>& Vel_cf) {
        std::shared_ptr<CartesianInertial> out0{};
        std::array<double, 3> out1{};
        convert_position_and_velocity(T, Cf, Vel_cf, out0, out1);
        return nb::make_tuple(out0, out1);
      },
      "T"_a, "Cf"_a, "Vel_cf"_a,
      cxx_python_rules_nb::doc("GeoCal::convert_position_and_velocity"));
  // The AutoDerivative forms return their outputs too: (Ci, Ci_with_der,
  // Vel_ci) and (Cf, Cf_with_der, Vel_cf).
  m.def(
      "convert_position_and_velocity",
      [](const TimeWithDerivative& T, const CartesianFixed& Cf,
         const std::array<AutoDerivative<double>, 3>& Cf_with_der,
         const std::array<AutoDerivative<double>, 3>& Vel_cf) {
        std::shared_ptr<CartesianInertial> out0{};
        std::array<AutoDerivative<double>, 3> out1{};
        std::array<AutoDerivative<double>, 3> out2{};
        convert_position_and_velocity(T, Cf, Cf_with_der, Vel_cf, out0, out1,
                                      out2);
        return nb::make_tuple(out0, out1, out2);
      },
      "T"_a, "Cf"_a, "Cf_with_der"_a, "Vel_cf"_a,
      cxx_python_rules_nb::doc("GeoCal::convert_position_and_velocity"));
  m.def(
      "convert_position_and_velocity",
      [](const Time& T, const CartesianInertial& Ci,
         const std::array<double, 3>& Vel_ci) {
        std::shared_ptr<CartesianFixed> out0{};
        std::array<double, 3> out1{};
        convert_position_and_velocity(T, Ci, Vel_ci, out0, out1);
        return nb::make_tuple(out0, out1);
      },
      "T"_a, "Ci"_a, "Vel_ci"_a,
      cxx_python_rules_nb::doc("GeoCal::convert_position_and_velocity"));
  m.def(
      "convert_position_and_velocity",
      [](const TimeWithDerivative& T, const CartesianInertial& Ci,
         const std::array<AutoDerivative<double>, 3>& Ci_with_der,
         const std::array<AutoDerivative<double>, 3>& Vel_ci) {
        std::shared_ptr<CartesianFixed> out0{};
        std::array<AutoDerivative<double>, 3> out1{};
        std::array<AutoDerivative<double>, 3> out2{};
        convert_position_and_velocity(T, Ci, Ci_with_der, Vel_ci, out0, out1,
                                      out2);
        return nb::make_tuple(out0, out1, out2);
      },
      "T"_a, "Ci"_a, "Ci_with_der"_a, "Vel_ci"_a,
      cxx_python_rules_nb::doc("GeoCal::convert_position_and_velocity"));
  nb::bind_vector<std::vector<std::shared_ptr<GroundCoordinate>>>(
      m, "Vector_GroundCoordinate");
}

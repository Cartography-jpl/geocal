// Python bindings for planet_coordinate.h (converted from planet_coordinate.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "planet_coordinate.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_planet_coordinate(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PlanetConstant");
    nb::class_<PlanetConstant> c(m, "PlanetConstant", doc(), nb::dynamic_attr(),
                                 nb::is_weak_referenceable());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<PlanetConstant>(); }));
    c.attr("MARS_NAIF_CODE") = static_cast<int>(PlanetConstant::MARS_NAIF_CODE);
    c.attr("EUROPA_NAIF_CODE") =
        static_cast<int>(PlanetConstant::EUROPA_NAIF_CODE);
    c.attr("CERES_NAIF_CODE") =
        static_cast<int>(PlanetConstant::CERES_NAIF_CODE);
    c.attr("MOON_NAIF_CODE") = static_cast<int>(PlanetConstant::MOON_NAIF_CODE);
    c.def_static("a", &PlanetConstant::a, "Naif_code"_a, doc("a"));
    c.def_static("b", &PlanetConstant::b, "Naif_code"_a, doc("b"));
    c.def_static("esq", &PlanetConstant::esq, "Naif_code"_a, doc("esq"));
    c.def_static("flattening", &PlanetConstant::flattening, "Naif_code"_a,
                 doc("flattening"));
    c.def_static("inverse_flattening", &PlanetConstant::inverse_flattening,
                 "Naif_code"_a, doc("inverse_flattening"));
    c.def_static("name", &PlanetConstant::name, "Naif_code"_a, doc("name"));
    // Not a GenericObject: nothing to register.
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PlanetFixed");
    nb::class_<PlanetFixed, CartesianFixed> c(m, "PlanetFixed", doc());
    c.def(nb::new_([](int NAIF_CODE) {
            return std::make_shared<PlanetFixed>(NAIF_CODE);
          }),
          "NAIF_CODE"_a = -1);
    c.def(nb::new_([](const GroundCoordinate& Gc) {
            return std::make_shared<PlanetFixed>(Gc);
          }),
          "Gc"_a);
    c.def(nb::new_([](double X, double Y, double Z, int NAIF_CODE) {
            return std::make_shared<PlanetFixed>(X, Y, Z, NAIF_CODE);
          }),
          "X"_a, "Y"_a, "Z"_a, "NAIF_CODE"_a);
    c.def(nb::new_([](const std::array<double, 3>& Pos, int NAIF_CODE) {
            return std::make_shared<PlanetFixed>(Pos, NAIF_CODE);
          }),
          "Pos"_a, "NAIF_CODE"_a);
    c.def("convert_to_ci", &PlanetFixed::convert_to_ci, "T"_a,
          doc("convert_to_ci"));
    c.def("create", &PlanetFixed::create, "P"_a, doc("create"));
    c.def("reference_surface_intersect_approximate",
          &PlanetFixed::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def_static("target_position", &PlanetFixed::target_position,
                 "Target_name"_a, "T"_a, "Naif_code"_a, doc("target_position"));
    c.def_static("orbit_data", &PlanetFixed::orbit_data, "Target_name"_a,
                 "Spacecraft_reference_frame_name"_a, "T"_a, "Naif_code"_a,
                 "Abcorr"_a = "NONE", doc("orbit_data"));
    c.def("naif_code", &PlanetFixed::naif_code, doc("naif_code"));
    c.def_prop_ro("planet_radius",
                  nb::overload_cast<>(&PlanetFixed::planet_radius, nb::const_),
                  doc("planet_radius"));
    // ci_to_cf, ci_to_cf_with_vel and cf_to_ci_with_vel come from the
    // base class's binding (it returns the matrix; the C++ call is virtual).
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PlanetFixed>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Planetocentric");
    nb::class_<Planetocentric, GroundCoordinate> c(m, "Planetocentric", doc());
    c.def(nb::new_([](int Naif_code) {
            return std::make_shared<Planetocentric>(Naif_code);
          }),
          "Naif_code"_a = -1);
    c.def(nb::new_([](const GroundCoordinate& Gc) {
            return std::make_shared<Planetocentric>(Gc);
          }),
          "Gc"_a);
    c.def(nb::new_([](double Latitude, double Longitude,
                      double Height_ellipsoid, int Naif_code) {
            return std::make_shared<Planetocentric>(
                Latitude, Longitude, Height_ellipsoid, Naif_code);
          }),
          "Latitude"_a, "Longitude"_a, "Height_ellipsoid"_a, "Naif_code"_a);
    c.def("convert_to_cf", &Planetocentric::convert_to_cf,
          doc("convert_to_cf"));
    c.def("naif_code", &Planetocentric::naif_code, doc("naif_code"));
    c.def_prop_ro("height_reference_surface",
                  nb::overload_cast<>(&Planetocentric::height_reference_surface,
                                      nb::const_),
                  doc("height_reference_surface"));
    c.def_prop_ro("latitude",
                  nb::overload_cast<>(&Planetocentric::latitude, nb::const_),
                  doc("latitude"));
    c.def_prop_ro("longitude",
                  nb::overload_cast<>(&Planetocentric::longitude, nb::const_),
                  doc("longitude"));
    c.def_prop_ro(
        "planet_radius",
        nb::overload_cast<>(&Planetocentric::planet_radius, nb::const_),
        doc("planet_radius"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Planetocentric>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PlanetInertial");
    nb::class_<PlanetInertial, CartesianInertial> c(m, "PlanetInertial", doc());
    c.def(nb::new_([](int Naif_code) {
            return std::make_shared<PlanetInertial>(Naif_code);
          }),
          "Naif_code"_a = -1);
    c.def(nb::new_([](double X, double Y, double Z, int Naif_code) {
            return std::make_shared<PlanetInertial>(X, Y, Z, Naif_code);
          }),
          "X"_a, "Y"_a, "Z"_a, "Naif_code"_a);
    c.def(nb::new_([](const std::array<double, 3>& Pos, int Naif_code) {
            return std::make_shared<PlanetInertial>(Pos, Naif_code);
          }),
          "Pos"_a, "Naif_code"_a);
    c.def("convert_to_cf", &PlanetInertial::convert_to_cf, "T"_a,
          doc("convert_to_cf"));
    c.def("create", &PlanetInertial::create, "P"_a, doc("create"));
    c.def("reference_surface_intersect_approximate",
          &PlanetInertial::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def("naif_code", &PlanetInertial::naif_code, doc("naif_code"));
    // ci_to_cf, ci_to_cf_with_vel and cf_to_ci_with_vel come from the
    // base class's binding (it returns the matrix; the C++ call is virtual).
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PlanetInertial>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::PlanetocentricConverter");
    // naif_code: the CoordinateConverter property (see QuickBirdTimeTable).
    nb::class_<PlanetocentricConverter, CoordinateConverter> c(
        m, "PlanetocentricConverter", doc());
    c.def(nb::new_([](int Naif_code) {
            return std::make_shared<PlanetocentricConverter>(Naif_code);
          }),
          "Naif_code"_a = -1);
    c.def("convert_from_coordinate",
          &PlanetocentricConverter::convert_from_coordinate, "X"_a, "Y"_a,
          "Height"_a = 0, doc("convert_from_coordinate"));
    c.def(
        "convert_to_coordinate",
        [](const PlanetocentricConverter& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          double out2{};
          self.convert_to_coordinate(Gc, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gc"_a, doc("convert_to_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PlanetocentricConverter>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::PlanetSimpleDem");
    nb::class_<PlanetSimpleDem, Dem> c(m, "PlanetSimpleDem", doc());
    c.def(nb::new_([](int Naif_code) {
            return std::make_shared<PlanetSimpleDem>(Naif_code);
          }),
          "Naif_code"_a = -1);
    c.def(nb::new_([](double H, int Naif_code) {
            return std::make_shared<PlanetSimpleDem>(H, Naif_code);
          }),
          "H"_a, "Naif_code"_a);
    c.def("distance_to_surface", &PlanetSimpleDem::distance_to_surface, "Gp"_a,
          doc("distance_to_surface"));
    c.def("height_reference_surface",
          &PlanetSimpleDem::height_reference_surface, "Gp"_a,
          doc("height_reference_surface"));
    c.def("surface_point", &PlanetSimpleDem::surface_point, "Gp"_a,
          doc("surface_point"));
    c.def_prop_rw(
        "h", nb::overload_cast<>(&PlanetSimpleDem::h, nb::const_),
        [](PlanetSimpleDem& self, const double& v) { self.h(v); }, doc("h"));
    c.def_prop_rw(
        "naif_code",
        nb::overload_cast<>(&PlanetSimpleDem::naif_code, nb::const_),
        [](PlanetSimpleDem& self, const int& v) { self.naif_code(v); },
        doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<PlanetSimpleDem>();
  }
}

// Python bindings for geodetic.h (converted from geodetic.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geodetic.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geodetic(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Geodetic");
    nb::class_<Geodetic, GroundCoordinate> c(m, "Geodetic", doc());
    c.def(nb::new_([]() { return std::make_shared<Geodetic>(); }));
    c.def(nb::new_([](const GroundCoordinate& Gc) {
            return std::make_shared<Geodetic>(Gc);
          }),
          "Gc"_a);
    c.def(nb::new_(
              [](double Latitude, double Longitude, double Height_ellipsoid) {
                return std::make_shared<Geodetic>(Latitude, Longitude,
                                                  Height_ellipsoid);
              }),
          "Latitude"_a, "Longitude"_a, "Height_ellipsoid"_a = 0);
    c.def("convert_to_cf", &Geodetic::convert_to_cf, doc("convert_to_cf"));
    c.def("naif_code", &Geodetic::naif_code, doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Geodetic>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Geodetic360");
    nb::class_<Geodetic360, GroundCoordinate> c(m, "Geodetic360", doc());
    c.def(nb::new_([]() { return std::make_shared<Geodetic360>(); }));
    c.def(nb::new_([](const GroundCoordinate& Gc) {
            return std::make_shared<Geodetic360>(Gc);
          }),
          "Gc"_a);
    c.def(nb::new_(
              [](double Latitude, double Longitude, double Height_ellipsoid) {
                return std::make_shared<Geodetic360>(Latitude, Longitude,
                                                     Height_ellipsoid);
              }),
          "Latitude"_a, "Longitude"_a, "Height_ellipsoid"_a = 0);
    c.def("convert_to_cf", &Geodetic360::convert_to_cf, doc("convert_to_cf"));
    c.def("naif_code", &Geodetic360::naif_code, doc("naif_code"));
    c.def_prop_ro("longitude360",
                  nb::overload_cast<>(&Geodetic360::longitude360, nb::const_),
                  doc("longitude360"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Geodetic360>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Geocentric");
    nb::class_<Geocentric, GroundCoordinate> c(m, "Geocentric", doc());
    c.def(nb::new_([]() { return std::make_shared<Geocentric>(); }));
    c.def(nb::new_([](const GroundCoordinate& Gc) {
            return std::make_shared<Geocentric>(Gc);
          }),
          "Gc"_a);
    c.def(nb::new_(
              [](double Latitude, double Longitude, double Height_ellipsoid) {
                return std::make_shared<Geocentric>(Latitude, Longitude,
                                                    Height_ellipsoid);
              }),
          "Latitude"_a, "Longitude"_a, "Height_ellipsoid"_a = 0);
    c.def("convert_to_cf", &Geocentric::convert_to_cf, doc("convert_to_cf"));
    c.def("naif_code", &Geocentric::naif_code, doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Geocentric>();
  }
}

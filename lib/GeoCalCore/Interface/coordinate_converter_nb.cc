// Python bindings for coordinate_converter.h (converted from coordinate_converter.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "coordinate_converter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_coordinate_converter(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CoordinateConverter");
    nb::class_<CoordinateConverter> c(m, "CoordinateConverter", doc(),
                                      nb::dynamic_attr(),
                                      nb::is_weak_referenceable());
    c.attr("EARTH_NAIF_CODE") =
        static_cast<int>(CoordinateConverter::EARTH_NAIF_CODE);
    c.def("convert_from_coordinate",
          nb::overload_cast<double, double, double>(
              &CoordinateConverter::convert_from_coordinate, nb::const_),
          "X"_a, "Y"_a, "Z"_a = 0, doc("convert_from_coordinate"));
    c.def(
        "convert_to_coordinate",
        [](const CoordinateConverter& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          double out2{};
          self.convert_to_coordinate(Gc, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gc"_a, doc("convert_to_coordinate"));
    c.def("create", &CoordinateConverter::create, "Gc"_a, doc("create"));
    c.def("is_same", &CoordinateConverter::is_same, "Conv"_a, doc("is_same"));
    c.def_prop_ro(
        "naif_code",
        nb::overload_cast<>(&CoordinateConverter::naif_code, nb::const_),
        doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<CoordinateConverter>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GeodeticConverter");
    nb::class_<GeodeticConverter, CoordinateConverter> c(m, "GeodeticConverter",
                                                         doc());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<GeodeticConverter>(); }));
    c.def("convert_from_coordinate",
          &GeodeticConverter::convert_from_coordinate, "X"_a, "Y"_a, "Z"_a = 0,
          doc("convert_from_coordinate"));
    c.def(
        "convert_to_coordinate",
        [](const GeodeticConverter& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          double out2{};
          self.convert_to_coordinate(Gc, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gc"_a, doc("convert_to_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GeodeticConverter>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Geodetic360Converter");
    nb::class_<Geodetic360Converter, CoordinateConverter> c(
        m, "Geodetic360Converter", doc());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<Geodetic360Converter>(); }));
    c.def("convert_from_coordinate",
          &Geodetic360Converter::convert_from_coordinate, "X"_a, "Y"_a,
          "Z"_a = 0, doc("convert_from_coordinate"));
    c.def(
        "convert_to_coordinate",
        [](const Geodetic360Converter& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          double out2{};
          self.convert_to_coordinate(Gc, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gc"_a, doc("convert_to_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Geodetic360Converter>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::GeodeticRadianConverter");
    nb::class_<GeodeticRadianConverter, CoordinateConverter> c(
        m, "GeodeticRadianConverter", doc());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(
        nb::new_([]() { return std::make_shared<GeodeticRadianConverter>(); }));
    c.def("convert_from_coordinate",
          &GeodeticRadianConverter::convert_from_coordinate, "X"_a, "Y"_a,
          "Z"_a = 0, doc("convert_from_coordinate"));
    c.def(
        "convert_to_coordinate",
        [](const GeodeticRadianConverter& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          double out2{};
          self.convert_to_coordinate(Gc, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gc"_a, doc("convert_to_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GeodeticRadianConverter>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::GeodeticRadian2piConverter");
    nb::class_<GeodeticRadian2piConverter, CoordinateConverter> c(
        m, "GeodeticRadian2piConverter", doc());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_(
        []() { return std::make_shared<GeodeticRadian2piConverter>(); }));
    c.def("convert_from_coordinate",
          &GeodeticRadian2piConverter::convert_from_coordinate, "X"_a, "Y"_a,
          "Z"_a = 0, doc("convert_from_coordinate"));
    c.def(
        "convert_to_coordinate",
        [](const GeodeticRadian2piConverter& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          double out2{};
          self.convert_to_coordinate(Gc, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gc"_a, doc("convert_to_coordinate"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GeodeticRadian2piConverter>();
  }
}

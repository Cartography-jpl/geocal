// Python bindings for local_rectangular_coordinate.h, image_ground_connection.h (converted from local_rectangular_coordinate.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "local_rectangular_coordinate.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_local_rectangular_coordinate(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::LocalRcParameter");
    nb::class_<LocalRcParameter> c(m, "LocalRcParameter", doc(),
                                   nb::dynamic_attr(),
                                   nb::is_weak_referenceable());
    nb::enum_<LocalRcParameter::CoordinateCreation>(c, "CoordinateCreation",
                                                    nb::is_arithmetic())
        .value("FOLLOW_SAMPLE_LOCAL", LocalRcParameter::FOLLOW_SAMPLE_LOCAL)
        .value("FOLLOW_LINE_LOCAL", LocalRcParameter::FOLLOW_LINE_LOCAL)
        .value("FOLLOW_SAMPLE_FULL", LocalRcParameter::FOLLOW_SAMPLE_FULL)
        .value("FOLLOW_LINE_FULL", LocalRcParameter::FOLLOW_LINE_FULL)
        .export_values();
    c.def(nb::new_([]() { return std::make_shared<LocalRcParameter>(); }));
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Igc,
                      double Height, double Line, double Sample,
                      LocalRcParameter::CoordinateCreation C) {
            return std::make_shared<LocalRcParameter>(*Igc, Height, Line,
                                                      Sample, C);
          }),
          "Igc"_a, "Height"_a = 0, "Line"_a = -1, "Sample"_a = -1,
          "C"_a = LocalRcParameter::FOLLOW_SAMPLE_LOCAL);
    c.def_static(
        "check_rc_assumption",
        [](const std::shared_ptr<ImageGroundConnection>& Igc,
           double Height) -> decltype(auto) {
          return LocalRcParameter::check_rc_assumption(*Igc, Height);
        },
        "Igc"_a, "Height"_a = 0, doc("check_rc_assumption"));
    c.def_prop_rw(
        "cf_offset",
        [](const LocalRcParameter& self) { return self.cf_offset; },
        [](LocalRcParameter& self, nb::handle v) {
          self.cf_offset = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("cf_offset"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The double[3][3] member, as a 3x3 numpy array (read only).
    c.def_prop_ro("cf_to_rc", &LocalRcParameter::cf_to_rc_arr);
    cxx_python_rules_nb::register_type<LocalRcParameter>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::LocalRectangularCoordinate");
    nb::class_<LocalRectangularCoordinate, GroundCoordinate> c(
        m, "LocalRectangularCoordinate", doc());
    c.def(nb::new_(
        []() { return std::make_shared<LocalRectangularCoordinate>(); }));
    c.def(nb::new_([](const std::shared_ptr<LocalRcParameter>& P,
                      const GroundCoordinate& Gc) {
            return std::make_shared<LocalRectangularCoordinate>(P, Gc);
          }),
          "P"_a, "Gc"_a);
    c.def(nb::new_([](const std::shared_ptr<LocalRcParameter>& P, double X,
                      double Y, double Z) {
            return std::make_shared<LocalRectangularCoordinate>(P, X, Y, Z);
          }),
          "P"_a, "X"_a, "Y"_a, "Z"_a);
    c.def("convert_to_cf", &LocalRectangularCoordinate::convert_to_cf,
          doc("convert_to_cf"));
    c.def("naif_code", &LocalRectangularCoordinate::naif_code,
          doc("naif_code"));
    c.def_prop_rw(
        "position",
        [](const LocalRectangularCoordinate& self) { return self.position; },
        [](LocalRectangularCoordinate& self, nb::handle v) {
          self.position = cxx_python_rules_nb::to_std_array<double, 3>(v);
        },
        doc("position"));
    c.def_rw("parameter", &LocalRectangularCoordinate::parameter);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<LocalRectangularCoordinate>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::LocalRcConverter");
    nb::class_<LocalRcConverter, CoordinateConverter> c(m, "LocalRcConverter",
                                                        doc());
    c.def(nb::new_([](const std::shared_ptr<LocalRcParameter>& P) {
            return std::make_shared<LocalRcConverter>(P);
          }),
          "P"_a);
    c.def("convert_from_coordinate", &LocalRcConverter::convert_from_coordinate,
          "X"_a, "Y"_a, "Z"_a = 0, doc("convert_from_coordinate"));
    c.def(
        "convert_to_coordinate",
        [](const LocalRcConverter& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          double out2{};
          self.convert_to_coordinate(Gc, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gc"_a, doc("convert_to_coordinate"));
    c.def("convert_to_cf", &LocalRcConverter::convert_to_cf, "X"_a, "Y"_a,
          "Z"_a, doc("convert_to_cf"));
    c.def_prop_ro("parameter",
                  nb::overload_cast<>(&LocalRcConverter::parameter, nb::const_),
                  doc("parameter"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<LocalRcConverter>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::LocalZDem");
    nb::class_<LocalZDem, Dem> c(m, "LocalZDem", doc());
    c.def(
        nb::new_([](const std::shared_ptr<LocalRcConverter>& Cconv, double Z) {
          return std::make_shared<LocalZDem>(Cconv, Z);
        }),
        "Cconv"_a, "Z"_a);
    c.def("distance_to_surface", &LocalZDem::distance_to_surface, "Gp"_a,
          doc("distance_to_surface"));
    c.def("height_reference_surface", &LocalZDem::height_reference_surface,
          "Gp"_a, doc("height_reference_surface"));
    c.def("surface_point",
          nb::overload_cast<const GroundCoordinate&>(&LocalZDem::surface_point,
                                                     nb::const_),
          "Gp"_a, doc("surface_point"));
    c.def_prop_ro("z", nb::overload_cast<>(&LocalZDem::z, nb::const_),
                  doc("z"));
    c.def_prop_ro(
        "coordinate_converter",
        nb::overload_cast<>(&LocalZDem::coordinate_converter, nb::const_),
        doc("coordinate_converter"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<LocalZDem>();
  }
}

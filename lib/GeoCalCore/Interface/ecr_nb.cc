// Python bindings for ecr.h, geodetic.h (converted from ecr.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ecr.h"
#include "geodetic.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// Not converted, not needed: an OUTPUT typemap (the converter returns OUTPUT arguments) (2x)
void init_ecr(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Ecr");
    nb::class_<Ecr, CartesianFixed> c(m, "Ecr", doc());
    c.attr("EARTH_NAIF_CODE") = static_cast<int>(Ecr::EARTH_NAIF_CODE);
    c.attr("MOON_NAIF_CODE") = static_cast<int>(Ecr::MOON_NAIF_CODE);
    c.attr("SUN_NAIF_CODE") = static_cast<int>(Ecr::SUN_NAIF_CODE);
    c.def(nb::new_([]() { return std::make_shared<Ecr>(); }));
    c.def(nb::new_([](const GroundCoordinate& Gc) {
            return std::make_shared<Ecr>(Gc);
          }),
          "Gc"_a);
    c.def(nb::new_([](double X, double Y, double Z) {
            return std::make_shared<Ecr>(X, Y, Z);
          }),
          "X"_a, "Y"_a, "Z"_a);
    c.def(nb::new_([](const std::array<double, 3>& Pos) {
            return std::make_shared<Ecr>(Pos);
          }),
          "Pos"_a);
    c.def("convert_to_ci", &Ecr::convert_to_ci, "T"_a, doc("convert_to_ci"));
    c.def("create", &Ecr::create, "P"_a, doc("create"));
    c.def("naif_code", &Ecr::naif_code, doc("naif_code"));
    c.def("reference_surface_intersect_approximate",
          &Ecr::reference_surface_intersect_approximate, "Cl"_a,
          "Height_reference_surface"_a = 0,
          doc("reference_surface_intersect_approximate"));
    c.def_static("sub_solar_point", &Ecr::sub_solar_point, "T"_a,
                 doc("sub_solar_point"));
    c.def_static("solar_distance", &Ecr::solar_distance, "T"_a,
                 doc("solar_distance"));
    c.def_static("sub_body_point", &Ecr::sub_body_point, "Body_id"_a, "T"_a,
                 doc("sub_body_point"));
    c.def_static("body_distance", &Ecr::body_distance, "Body_id"_a, "T"_a,
                 doc("body_distance"));
    // ci_to_cf, ci_to_cf_with_vel and cf_to_ci_with_vel come from the
    // base class's binding (it returns the matrix; the C++ call is virtual).
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %extend  {
    //       boost::shared_ptr<Geodetic> convert_to_geodetic() const
    //       { return boost::shared_ptr<Geodetic>(new Geodetic($self->convert_to_geodetic())); }
    //     }
    cxx_python_rules_nb::register_type<Ecr>();
  }
}

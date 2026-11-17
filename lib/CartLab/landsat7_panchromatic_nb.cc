// Python bindings for landsat7_panchromatic.h, image_ground_connection.h (converted from landsat7_panchromatic.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "landsat7_panchromatic.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_landsat7_panchromatic(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Landsat7Panchromatic");
    nb::class_<Landsat7Panchromatic, GdalCartLabMultifile> c(
        m, "Landsat7Panchromatic", doc());
    c.def(nb::new_([](const std::string& Dir) {
            return std::make_shared<Landsat7Panchromatic>(Dir);
          }),
          "Dir"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Landsat7Panchromatic>();
  }
}

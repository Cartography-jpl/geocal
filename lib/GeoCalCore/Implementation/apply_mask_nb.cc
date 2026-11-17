// Python bindings for apply_mask.h, image_ground_connection.h (converted from apply_mask.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "apply_mask.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_apply_mask(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ApplyMask");
    nb::class_<ApplyMask, CalcRaster> c(m, "ApplyMask", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Data,
                      const std::shared_ptr<RasterImage>& M, int Good_value) {
            return std::make_shared<ApplyMask>(Data, M, Good_value);
          }),
          "Data"_a, "M"_a, "Good_value"_a = 0);
    c.def_prop_ro("raw_data",
                  nb::overload_cast<>(&ApplyMask::raw_data, nb::const_),
                  doc("raw_data"));
    c.def_prop_ro("mask", nb::overload_cast<>(&ApplyMask::mask, nb::const_),
                  doc("mask"));
    c.def_prop_ro("good_value",
                  nb::overload_cast<>(&ApplyMask::good_value, nb::const_),
                  doc("good_value"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(c, 1, {"raw_data", "mask", "good_value"});
    cxx_python_rules_nb::register_type<ApplyMask>();
  }
}

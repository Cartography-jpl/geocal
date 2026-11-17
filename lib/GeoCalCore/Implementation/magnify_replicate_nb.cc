// Python bindings for magnify_replicate.h, image_ground_connection.h (converted from magnify_replicate.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "magnify_replicate.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_magnify_replicate(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MagnifyReplicate");
    nb::class_<MagnifyReplicate, CalcRaster> c(m, "MagnifyReplicate", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Data, int Magfactor,
                      int Number_tile) {
            return std::make_shared<MagnifyReplicate>(Data, Magfactor,
                                                      Number_tile);
          }),
          "Data"_a, "Magfactor"_a, "Number_tile"_a = 4);
    c.def_prop_ro(
        "raw_data",
        nb::overload_cast<>(&MagnifyReplicate::raw_data_ptr, nb::const_),
        doc("raw_data_ptr"));
    c.def_prop_ro("magfactor",
                  nb::overload_cast<>(&MagnifyReplicate::magfactor, nb::const_),
                  doc("magfactor"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(c, 1,
                                     {"raw_data", "magfactor", "number_tile"});
    cxx_python_rules_nb::register_type<MagnifyReplicate>();
  }
}

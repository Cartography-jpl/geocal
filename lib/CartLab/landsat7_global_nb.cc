// Python bindings for landsat7_global.h, image_ground_connection.h (converted from landsat7_global.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "landsat7_global.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_landsat7_global(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Landsat7Global");
    nb::class_<Landsat7Global, VicarCartLabMultifile> c(m, "Landsat7Global",
                                                        doc());
    nb::enum_<Landsat7Global::Band>(c, "Band", nb::is_arithmetic())
        .value("BAND1", Landsat7Global::BAND1)
        .value("BAND2", Landsat7Global::BAND2)
        .value("BAND3", Landsat7Global::BAND3)
        .value("BAND4", Landsat7Global::BAND4)
        .value("BAND5", Landsat7Global::BAND5)
        .value("BAND61", Landsat7Global::BAND61)
        .value("BAND62", Landsat7Global::BAND62)
        .value("BAND7", Landsat7Global::BAND7)
        .value("BAND8", Landsat7Global::BAND8)
        .export_values();
    c.def(nb::new_([](const std::string& Dir, Landsat7Global::Band B) {
            return std::make_shared<Landsat7Global>(Dir, B);
          }),
          "Dir"_a, "B"_a);
    c.def_prop_ro("band",
                  nb::overload_cast<>(&Landsat7Global::band, nb::const_),
                  doc("band"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Landsat7Global>();
  }
}

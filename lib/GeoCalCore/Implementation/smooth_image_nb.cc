// Python bindings for smooth_image.h, image_ground_connection.h (converted from smooth_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "smooth_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_smooth_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SmoothImage");
    nb::class_<SmoothImage, CalcRaster> c(m, "SmoothImage", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Data, int Nhs,
                      int Number_tile) {
            return std::make_shared<SmoothImage>(Data, Nhs, Number_tile);
          }),
          "Data"_a, "Nhs"_a = 3, "Number_tile"_a = 4);
    c.def_prop_ro("raw_data",
                  nb::overload_cast<>(&SmoothImage::raw_data_ptr, nb::const_),
                  doc("raw_data_ptr"));
    c.def_prop_ro(
        "number_half_size",
        nb::overload_cast<>(&SmoothImage::number_half_size, nb::const_),
        doc("number_half_size"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(
        c, 1, {"raw_data", "number_half_size", "number_tile"});
    cxx_python_rules_nb::register_type<SmoothImage>();
  }
}

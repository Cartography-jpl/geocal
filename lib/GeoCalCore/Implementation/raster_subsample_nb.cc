// Python bindings for raster_subsample.h, image_ground_connection.h (converted from raster_subsample.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "raster_subsample.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_subsample(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterSubSample");
    nb::class_<RasterSubSample, RasterImageVariable> c(m, "RasterSubSample",
                                                       doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Data,
                      int Number_line_per_pixel, int Number_sample_per_pixel) {
            return std::make_shared<RasterSubSample>(
                Data, Number_line_per_pixel, Number_sample_per_pixel);
          }),
          "Data"_a, "Number_line_per_pixel"_a, "Number_sample_per_pixel"_a);
    c.def_prop_ro("high_resolution_image",
                  nb::overload_cast<>(
                      &RasterSubSample::high_resolution_image_ptr, nb::const_),
                  doc("high_resolution_image_ptr"));
    c.def_prop_ro("number_line_per_pixel",
                  nb::overload_cast<>(&RasterSubSample::number_line_per_pixel,
                                      nb::const_),
                  doc("number_line_per_pixel"));
    c.def_prop_ro("number_sample_per_pixel",
                  nb::overload_cast<>(&RasterSubSample::number_sample_per_pixel,
                                      nb::const_),
                  doc("number_sample_per_pixel"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(c, 1,
                                     {"high_resolution_image",
                                      "number_line_per_pixel",
                                      "number_sample_per_pixel"});
    cxx_python_rules_nb::register_type<RasterSubSample>();
  }
}

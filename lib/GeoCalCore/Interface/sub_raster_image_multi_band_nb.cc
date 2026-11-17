// Python bindings for sub_raster_image_multi_band.h, image_ground_connection.h (converted from sub_raster_image_multi_band.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "sub_raster_image_multi_band.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_sub_raster_image_multi_band(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::SubRasterImageMultiBand");
    nb::class_<SubRasterImageMultiBand, RasterImageMultiBandVariable> c(
        m, "SubRasterImageMultiBand", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImageMultiBand>& Rmb,
                      int Start_line, int Start_sample, int Number_line,
                      int Number_sample) {
            return std::make_shared<SubRasterImageMultiBand>(
                Rmb, Start_line, Start_sample, Number_line, Number_sample);
          }),
          "Rmb"_a, "Start_line"_a, "Start_sample"_a, "Number_line"_a,
          "Number_sample"_a);
    c.def_prop_ro(
        "start_line",
        nb::overload_cast<>(&SubRasterImageMultiBand::start_line, nb::const_),
        doc("start_line"));
    c.def_prop_ro(
        "start_sample",
        nb::overload_cast<>(&SubRasterImageMultiBand::start_sample, nb::const_),
        doc("start_sample"));
    c.def_prop_ro(
        "full_raster_image_multi_band",
        nb::overload_cast<>(
            &SubRasterImageMultiBand::full_raster_image_multi_band, nb::const_),
        doc("full_raster_image_multi_band"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SubRasterImageMultiBand>();
  }
}

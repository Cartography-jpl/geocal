// Python bindings for doughnut_average.h, image_ground_connection.h (converted from doughnut_average.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "doughnut_average.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_doughnut_average(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::DoughnutAverage");
    nb::class_<DoughnutAverage, CalcRasterMultiBand> c(m, "DoughnutAverage",
                                                       doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImageMultiBand>& Rimg,
                      int Window_size, int Doughnut_size, bool Allow_gore,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<DoughnutAverage>(
                Rimg, Window_size, Doughnut_size, Allow_gore, Tile_number_line,
                Tile_number_sample);
          }),
          "Rimg"_a, "Window_size"_a = 11, "Doughnut_size"_a = 5,
          "Allow_gore"_a = true, "Tile_number_line"_a = -1,
          "Tile_number_sample"_a = -1);
    c.def("cvdnorm", &DoughnutAverage::cvdnorm, "band"_a, "Lstart"_a,
          "Sstart"_a, "Number_line"_a, "Number_sample"_a, doc("cvdnorm"));
    c.def("pandif", &DoughnutAverage::pandif, "Lstart"_a, "Sstart"_a,
          "Number_line"_a, "Number_sample"_a, doc("pandif"));
    c.def_prop_ro(
        "window_size",
        nb::overload_cast<>(&DoughnutAverage::window_size, nb::const_),
        doc("window_size"));
    c.def_prop_ro(
        "doughnut_size",
        nb::overload_cast<>(&DoughnutAverage::doughnut_size, nb::const_),
        doc("doughnut_size"));
    c.def_prop_ro("allow_gore",
                  nb::overload_cast<>(&DoughnutAverage::allow_gore, nb::const_),
                  doc("allow_gore"));
    c.def_prop_ro(
        "underlying_image",
        nb::overload_cast<>(&DoughnutAverage::underlying_image, nb::const_),
        doc("underlying_image"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<DoughnutAverage>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RasterImageWrapCvdNorm");
    nb::class_<RasterImageWrapCvdNorm, CalcRaster> c(
        m, "RasterImageWrapCvdNorm", doc());
    c.def(nb::new_([](const std::shared_ptr<DoughnutAverage>& Davg, int Band) {
            return std::make_shared<RasterImageWrapCvdNorm>(Davg, Band);
          }),
          "Davg"_a, "Band"_a);
    c.def_prop_ro(
        "band", nb::overload_cast<>(&RasterImageWrapCvdNorm::band, nb::const_),
        doc("band"));
    c.def_prop_ro(
        "davg", nb::overload_cast<>(&RasterImageWrapCvdNorm::davg, nb::const_),
        doc("davg"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RasterImageWrapCvdNorm>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterImageWrapPandif");
    nb::class_<RasterImageWrapPandif, CalcRaster> c(m, "RasterImageWrapPandif",
                                                    doc());
    c.def(nb::new_([](const std::shared_ptr<DoughnutAverage>& Davg) {
            return std::make_shared<RasterImageWrapPandif>(Davg);
          }),
          "Davg"_a);
    c.def_prop_ro("davg",
                  nb::overload_cast<>(&RasterImageWrapPandif::davg, nb::const_),
                  doc("davg"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RasterImageWrapPandif>();
  }
}

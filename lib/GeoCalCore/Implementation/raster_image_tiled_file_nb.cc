// Python bindings for raster_image_tiled_file.h, image_ground_connection.h (converted from raster_image_tiled_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "raster_image_tiled_file.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_image_tiled_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterImageTiledFile");
    nb::class_<RasterImageTiledFile, RasterImageVariable> c(
        m, "RasterImageTiledFile", doc());
    c.def(nb::new_([](const std::shared_ptr<TiledFileBase<2>>& D) {
            return std::make_shared<RasterImageTiledFile>(D);
          }),
          "D"_a);
    c.def(nb::new_([](const std::shared_ptr<TiledFileBase<2>>& D,
                      const MapInfo& Mi) {
            return std::make_shared<RasterImageTiledFile>(D, Mi);
          }),
          "D"_a, "Mi"_a);
    c.def("flush", &RasterImageTiledFile::flush, doc("flush"));
    c.def("reset_number_swap", &RasterImageTiledFile::reset_number_swap,
          doc("reset_number_swap"));
    c.def_prop_ro("tile_file_base",
                  nb::overload_cast<>(&RasterImageTiledFile::tile_file_base_ptr,
                                      nb::const_),
                  doc("tile_file_base_ptr"));
    c.def_prop_ro(
        "number_swap",
        nb::overload_cast<>(&RasterImageTiledFile::number_swap, nb::const_),
        doc("number_swap"));
    c.def_prop_ro(
        "number_tile",
        nb::overload_cast<>(&RasterImageTiledFile::number_tile, nb::const_),
        doc("number_tile"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RasterImageTiledFile>();
  }
}

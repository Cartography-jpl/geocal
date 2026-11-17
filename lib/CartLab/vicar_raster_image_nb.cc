// Python bindings for vicar_raster_image.h, ecr.h, image_ground_connection.h (converted from vicar_raster_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "vicar_raster_image.h"
#include "ecr.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_vicar_raster_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarRasterImage");
    nb::class_<VicarRasterImage, RasterImageTiledFile> c(m, "VicarRasterImage",
                                                         doc());
    c.def(nb::new_([](const std::string& Fname, int Band_id,
                      VicarFile::access_type Access, int Number_line_per_tile,
                      int Number_tile, bool Force_area_pixel) {
            return std::make_shared<VicarRasterImage>(
                Fname, Band_id, Access, Number_line_per_tile, Number_tile,
                Force_area_pixel);
          }),
          "Fname"_a, "Band_id"_a = 1, "Access"_a = VicarFile::READ,
          "Number_line_per_tile"_a = 100, "Number_tile"_a = 4,
          "Force_area_pixel"_a = false);
    c.def(nb::new_([](const std::shared_ptr<VicarFile>& Vicar_file, int Band_id,
                      int Number_line_per_tile, int Number_tile) {
            return std::make_shared<VicarRasterImage>(
                Vicar_file, Band_id, Number_line_per_tile, Number_tile);
          }),
          "Vicar_file"_a, "Band_id"_a = 1, "Number_line_per_tile"_a = 100,
          "Number_tile"_a = 4);
    c.def(nb::new_([](const std::string& Fname, const std::string& Type,
                      int Number_line, int Number_sample, int Number_band,
                      const std::string& Org, int Number_line_per_tile,
                      VicarFile::compression C) {
            return std::make_shared<VicarRasterImage>(
                Fname, Type, Number_line, Number_sample, Number_band, Org,
                Number_line_per_tile, C);
          }),
          "Fname"_a, "Type"_a, "Number_line"_a, "Number_sample"_a,
          "Number_band"_a = 1, "Org"_a = "BSQ", "Number_line_per_tile"_a = 100,
          "C"_a = VicarFile::NONE);
    c.def(nb::new_([](const std::string& Fname, const MapInfo& M,
                      const std::string& Type, int Number_band,
                      const std::string& Org, int Number_line_per_tile,
                      VicarFile::compression C) {
            return std::make_shared<VicarRasterImage>(
                Fname, M, Type, Number_band, Org, Number_line_per_tile, C);
          }),
          "Fname"_a, "M"_a, "Type"_a = "BYTE", "Number_band"_a = 1,
          "Org"_a = "BSQ", "Number_line_per_tile"_a = 100,
          "C"_a = VicarFile::NONE);
    c.def(nb::new_([](int Instance, int Band_id, VicarFile::access_type Access,
                      const std::string& Name, int Number_line_per_tile,
                      int Number_tile) {
            return std::make_shared<VicarRasterImage>(
                Instance, Band_id, Access, Name, Number_line_per_tile,
                Number_tile);
          }),
          "Instance"_a, "Band_id"_a = 1, "Access"_a = VicarFile::READ,
          "Name"_a = "INP", "Number_line_per_tile"_a = 100,
          "Number_tile"_a = 4);
    c.def(nb::new_([](int Instance, const std::string& Type, int Number_line,
                      int Number_sample, int Number_band,
                      const std::string& Org, const std::string& Name,
                      int Number_line_per_tile, VicarFile::compression C) {
            return std::make_shared<VicarRasterImage>(
                Instance, Type, Number_line, Number_sample, Number_band, Org,
                Name, Number_line_per_tile, C);
          }),
          "Instance"_a, "Type"_a, "Number_line"_a, "Number_sample"_a,
          "Number_band"_a = 1, "Org"_a = "BSQ", "Name"_a = "OUT",
          "Number_line_per_tile"_a = 100, "C"_a = VicarFile::NONE);
    c.def(nb::new_([](int Instance, const MapInfo& M, const std::string& Type,
                      int Number_band, const std::string& Org,
                      const std::string& Name, int Number_line_per_tile,
                      VicarFile::compression C) {
            return std::make_shared<VicarRasterImage>(Instance, M, Type,
                                                      Number_band, Org, Name,
                                                      Number_line_per_tile, C);
          }),
          "Instance"_a, "M"_a, "Type"_a = "BYTE", "Number_band"_a = 1,
          "Org"_a = "BSQ", "Name"_a = "OUT", "Number_line_per_tile"_a = 100,
          "C"_a = VicarFile::NONE);
    c.def("flush", &VicarRasterImage::flush, doc("flush"));
    c.def("close", &VicarRasterImage::close, doc("close"));
    c.def("set_rpc", &VicarRasterImage::set_rpc, "R"_a, doc("set_rpc"));
    c.def("set_rsm", &VicarRasterImage::set_rsm, "R"_a,
          "File_type"_a = VicarFile::RSM_NITF_FILE, doc("set_rsm"));
    c.def("set_igc_glas_gfm", &VicarRasterImage::set_igc_glas_gfm, "Igc"_a,
          "File_type"_a = VicarFile::GLAS_GFM_NITF_FILE,
          doc("set_igc_glas_gfm"));
    c.def("set_map_info", &VicarRasterImage::set_map_info, "Mi"_a,
          doc("set_map_info"));
    c.def_prop_ro(
        "vicar_file",
        nb::overload_cast<>(&VicarRasterImage::vicar_file_ptr, nb::const_),
        doc("vicar_file_ptr"));
    c.def_prop_ro(
        "has_igc_glas_gfm",
        nb::overload_cast<>(&VicarRasterImage::has_igc_glas_gfm, nb::const_),
        doc("has_igc_glas_gfm"));
    c.def_prop_ro(
        "igc_glas_gfm",
        nb::overload_cast<>(&VicarRasterImage::igc_glas_gfm, nb::const_),
        doc("igc_glas_gfm"));
    c.def_prop_ro(
        "number_band",
        nb::overload_cast<>(&VicarRasterImage::number_band, nb::const_),
        doc("number_band"));
    c.def_prop_ro("band_id",
                  nb::overload_cast<>(&VicarRasterImage::band_id, nb::const_),
                  doc("band_id"));
    c.def_prop_ro("rpc",
                  nb::overload_cast<>(&VicarRasterImage::rpc, nb::const_),
                  doc("rpc"));
    c.def_prop_ro("map_info",
                  nb::overload_cast<>(&VicarRasterImage::map_info, nb::const_),
                  doc("map_info"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %pythoncode
    //   @rpc.setter
    //   def rpc(self, val):
    //      self.set_rpc(val)
    //
    //   @map_info.setter
    //   def map_info(self, val):
    //      self.set_map_info(val)
    //
    //   def __getitem__(self, key):
    //       return self.vicar_file[key]
    //
    //   def __setitem__(self, key, v):
    //       self.vicar_file[key] = v
    //
    //
    cxx_python_rules_nb::register_type<VicarRasterImage>();
  }
  m.def("vicar_open", &vicar_open, "Fname"_a, "Band_id"_a = 1,
        "Access"_a = VicarFile::READ, "Favor_memory_mapped"_a = true,
        "Number_line_per_tile"_a = 100, "Number_tile"_a = 4,
        "Force_area_pixel"_a = false,
        cxx_python_rules_nb::doc("GeoCal::vicar_open"));
}

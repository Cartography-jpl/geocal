// Python bindings for gdal_multi_band.h, ecr.h, raster_image_multi_band_variable.h, image_ground_connection.h (converted from gdal_multi_band.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "gdal_multi_band.h"
#include "ecr.h"
#include "raster_image_multi_band_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_gdal_multi_band(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalMultiBand");
    nb::class_<GdalMultiBand, RasterImageMultiBandVariable> c(
        m, "GdalMultiBand", doc());
    c.def(nb::new_([](const std::string& Fname, int Number_tile,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<GdalMultiBand>(
                Fname, Number_tile, Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Number_tile"_a = 4, "Tile_number_line"_a = -1,
          "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::string& Fname, int Number_tile,
                      const std::string& Allowed_drivers,
                      const std::string& Open_options,
                      const std::string& Sibling_files, int Tile_number_line,
                      int Tile_number_sample) {
            return std::make_shared<GdalMultiBand>(
                Fname, Number_tile, Allowed_drivers, Open_options,
                Sibling_files, Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Number_tile"_a, "Allowed_drivers"_a,
          "Open_options"_a = "", "Sibling_files"_a = "",
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      const GdalRasterImage& Source, const std::string& Options,
                      bool Log_progress, int Number_tile, int Tile_number_line,
                      int Tile_number_sample) {
            return std::make_shared<GdalMultiBand>(
                Fname, Driver_name, Source, Options, Log_progress, Number_tile,
                Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "Source"_a, "Options"_a = "",
          "Log_progress"_a = false, "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      const GdalMultiBand& Source, const std::string& Options,
                      bool Log_progress, int Number_tile, int Tile_number_line,
                      int Tile_number_sample) {
            return std::make_shared<GdalMultiBand>(
                Fname, Driver_name, Source, Options, Log_progress, Number_tile,
                Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "Source"_a, "Options"_a = "",
          "Log_progress"_a = false, "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      int Number_line, int Number_sample, int Number_band,
                      int Dt, const std::string& Options, int Number_tile,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<GdalMultiBand>(
                Fname, Driver_name, Number_line, Number_sample, Number_band, Dt,
                Options, Number_tile, Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "Number_line"_a, "Number_sample"_a,
          "Number_band"_a, "Dt"_a, "Options"_a = "", "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def("set_rpc", &GdalMultiBand::set_rpc, "R"_a, doc("set_rpc"));
    c.def("set_map_info", &GdalMultiBand::set_map_info, "M"_a,
          doc("set_map_info"));
    c.def_static("save", &GdalMultiBand::save, "Oname"_a, "Driver"_a, "d"_a,
                 "Log_progress"_a = false, "Dt"_a = static_cast<int>(GDT_Byte),
                 "Options"_a = "", doc("save"));
    c.def("gdal_raster_image", &GdalMultiBand::gdal_raster_image, "band"_a,
          doc("gdal_raster_image"));
    c.def("data_set", &GdalMultiBand::data_set, doc("data_set"));
    c.def("flush", &GdalMultiBand::flush, doc("flush"));
    c.def("close", &GdalMultiBand::close, doc("close"));
    cxx_python_rules_nb::printable(c);
    // gdal_multi_band.i's %pickle_init, which reads its arguments from the
    // first band (pickle_init takes attribute names only). The absolute
    // path, as a string write saves it (ArchivePath).
    c.def_static("pickle_format_version", []() { return 1; });
    c.def("__reduce__", [](nb::handle self) {
      nb::object g = self.attr("gdal_raster_image")(0);
      return nb::make_tuple(
          cxx_python_rules_nb::support().attr("_new_from_init"),
          nb::make_tuple(self.type(), 1, g.attr("resolved_file_names")[0],
                         g.attr("number_tile"), g.attr("number_tile_line"),
                         g.attr("number_tile_sample")));
    });
    cxx_python_rules_nb::register_type<GdalMultiBand>();
  }
}

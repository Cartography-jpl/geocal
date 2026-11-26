// Python bindings for vicar_lite_file.h, ecr.h, image_ground_connection.h (converted from vicar_lite_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "vicar_lite_file.h"
#include "ecr.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_vicar_lite_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarLiteFile");
    nb::class_<VicarLiteFile> c(m, "VicarLiteFile", doc(), nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    nb::enum_<VicarLiteFile::data_type>(c, "data_type", nb::is_arithmetic())
        .value("VICAR_BYTE", VicarLiteFile::VICAR_BYTE)
        .value("VICAR_HALF", VicarLiteFile::VICAR_HALF)
        .value("VICAR_FULL", VicarLiteFile::VICAR_FULL)
        .value("VICAR_FLOAT", VicarLiteFile::VICAR_FLOAT)
        .value("VICAR_DOUBLE", VicarLiteFile::VICAR_DOUBLE)
        .export_values();
    nb::enum_<VicarLiteFile::access_type>(c, "access_type", nb::is_arithmetic())
        .value("READ", VicarLiteFile::READ)
        .value("WRITE", VicarLiteFile::WRITE)
        .value("UPDATE", VicarLiteFile::UPDATE)
        .export_values();
    c.def(
        nb::new_([](const std::string& Fname, VicarLiteFile::access_type Access,
                    bool Force_area_pixel) {
          return std::make_shared<VicarLiteFile>(Fname, Access,
                                                 Force_area_pixel);
        }),
        "Fname"_a, "Access"_a = VicarLiteFile::READ,
        "Force_area_pixel"_a = false);
    c.def(nb::new_([](const std::string& Fname, int Number_line,
                      int Number_sample, const std::string& Type) {
            return std::make_shared<VicarLiteFile>(Fname, Number_line,
                                                   Number_sample, Type);
          }),
          "Fname"_a, "Number_line"_a, "Number_sample"_a, "Type"_a);
    c.def_static("is_vicar_file", &VicarLiteFile::is_vicar_file, "Fname"_a,
                 doc("is_vicar_file"));
    c.def_prop_ro("access",
                  nb::overload_cast<>(&VicarLiteFile::access, nb::const_),
                  doc("access"));
    c.def_prop_ro(
        "force_area_pixel",
        nb::overload_cast<>(&VicarLiteFile::force_area_pixel, nb::const_),
        doc("force_area_pixel"));
    c.def_prop_ro("data_offset",
                  nb::overload_cast<>(&VicarLiteFile::data_offset, nb::const_),
                  doc("data_offset"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&VicarLiteFile::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &VicarLiteFile::resolved_file_name,
                  doc("resolved_file_name"));
    c.def_prop_ro(
        "has_igc_glas_gfm",
        nb::overload_cast<>(&VicarLiteFile::has_igc_glas_gfm, nb::const_),
        doc("has_igc_glas_gfm"));
    c.def_prop_ro("igc_glas_gfm",
                  nb::overload_cast<>(&VicarLiteFile::igc_glas_gfm, nb::const_),
                  doc("igc_glas_gfm"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&VicarLiteFile::number_line, nb::const_),
                  doc("number_line"));
    c.def_prop_ro(
        "number_sample",
        nb::overload_cast<>(&VicarLiteFile::number_sample, nb::const_),
        doc("number_sample"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&VicarLiteFile::number_band, nb::const_),
                  doc("number_band"));
    c.def_prop_ro(
        "number_line_binary",
        nb::overload_cast<>(&VicarLiteFile::number_line_binary, nb::const_),
        doc("number_line_binary"));
    c.def_prop_ro(
        "number_byte_binary",
        nb::overload_cast<>(&VicarLiteFile::number_byte_binary, nb::const_),
        doc("number_byte_binary"));
    c.def_prop_ro("type", nb::overload_cast<>(&VicarLiteFile::type, nb::const_),
                  doc("type"));
    c.def_prop_rw(
        "map_info", nb::overload_cast<>(&VicarLiteFile::map_info, nb::const_),
        [](VicarLiteFile& self, const MapInfo& v) { self.map_info(v); },
        doc("map_info"));
    c.def_prop_rw(
        "rpc", nb::overload_cast<>(&VicarLiteFile::rpc, nb::const_),
        [](VicarLiteFile& self, const Rpc& v) { self.rpc(v); }, doc("rpc"));
    c.def_prop_rw(
        "rsm", nb::overload_cast<>(&VicarLiteFile::rsm, nb::const_),
        [](VicarLiteFile& self, const std::shared_ptr<Rsm>& v) { self.rsm(v); },
        doc("rsm"));
    c.def_prop_ro(
        "is_compressed",
        nb::overload_cast<>(&VicarLiteFile::is_compressed, nb::const_),
        doc("is_compressed"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of vicar_lite_file.i.
    c.def(
        "label_string",
        [](const VicarLiteFile& self, const std::string& N) {
          return self.label<std::string>(N);
        },
        "N"_a);
    c.def("label_list", [](const VicarLiteFile& self) {
      std::vector<std::string> res;
      for(const auto& i : self.label_map())
        res.push_back(i.first);
      return res;
    });
    cxx_python_rules_nb::register_type<VicarLiteFile>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarLiteRasterImage");
    nb::class_<VicarLiteRasterImage, RasterImageVariable> c(
        m, "VicarLiteRasterImage", doc());
    c.def(nb::new_([](const std::string& Fname, int Band_id,
                      VicarLiteFile::access_type Access, int Number_tile_line,
                      int Number_tile_sample, bool Force_area_pixel) {
            return std::make_shared<VicarLiteRasterImage>(
                Fname, Band_id, Access, Number_tile_line, Number_tile_sample,
                Force_area_pixel);
          }),
          "Fname"_a, "Band_id"_a = 1, "Access"_a = VicarLiteFile::READ,
          "Number_tile_line"_a = -1, "Number_tile_sample"_a = -1,
          "Force_area_pixel"_a = false);
    c.def(nb::new_([](const std::string& Fname, const MapInfo& Mi, int Band_id,
                      VicarLiteFile::access_type Access, int Number_tile_line,
                      int Number_tile_sample, bool Force_area_pixel) {
            return std::make_shared<VicarLiteRasterImage>(
                Fname, Mi, Band_id, Access, Number_tile_line,
                Number_tile_sample, Force_area_pixel);
          }),
          "Fname"_a, "Mi"_a, "Band_id"_a = 1, "Access"_a = VicarLiteFile::READ,
          "Number_tile_line"_a = -1, "Number_tile_sample"_a = -1,
          "Force_area_pixel"_a = false);
    c.def_prop_ro(
        "file",
        nb::overload_cast<>(&VicarLiteRasterImage::file_ptr, nb::const_),
        doc("file_ptr"));
    c.def_prop_ro(
        "is_compressed",
        nb::overload_cast<>(&VicarLiteRasterImage::is_compressed, nb::const_),
        doc("is_compressed"));
    c.def_prop_ro(
        "band_id",
        nb::overload_cast<>(&VicarLiteRasterImage::band_id, nb::const_),
        doc("band_id"));
    c.def_prop_ro(
        "force_map_info",
        nb::overload_cast<>(&VicarLiteRasterImage::force_map_info, nb::const_),
        doc("force_map_info"));
    c.def_prop_ro("has_igc_glas_gfm",
                  nb::overload_cast<>(&VicarLiteRasterImage::has_igc_glas_gfm,
                                      nb::const_),
                  doc("has_igc_glas_gfm"));
    c.def_prop_ro(
        "igc_glas_gfm",
        nb::overload_cast<>(&VicarLiteRasterImage::igc_glas_gfm, nb::const_),
        doc("igc_glas_gfm"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VicarLiteRasterImage>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarLiteDem");
    nb::class_<VicarLiteDem, DemMapInfo> c(m, "VicarLiteDem", doc());
    c.def(nb::new_([](const std::string& Fname, bool Outside_dem_is_error,
                      const std::shared_ptr<Datum>& D, int Band) {
            return std::make_shared<VicarLiteDem>(Fname, Outside_dem_is_error,
                                                  D, Band);
          }),
          "Fname"_a, "Outside_dem_is_error"_a = false,
          "D"_a = std::shared_ptr<Datum>(new NoDatum()), "Band"_a = 1);
    c.def("elevation", &VicarLiteDem::elevation, "Y_index"_a, "X_index"_a,
          doc("elevation"));
    c.def_prop_ro("file",
                  nb::overload_cast<>(&VicarLiteDem::file_ptr, nb::const_),
                  doc("file_ptr"));
    c.def_prop_ro("band", nb::overload_cast<>(&VicarLiteDem::band, nb::const_),
                  doc("band"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VicarLiteDem>();
  }
}

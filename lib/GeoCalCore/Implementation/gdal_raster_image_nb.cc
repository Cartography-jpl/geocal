// Python bindings for gdal_raster_image.h, ecr.h, image_ground_connection.h, raster_image_multi_band_variable.h (converted from gdal_raster_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "gdal_raster_image.h"
#include "ecr.h"
#include "image_ground_connection.h"
#include "raster_image_multi_band_variable.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_gdal_raster_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalRasterImage");
    nb::class_<GdalRasterImage, RasterImageTiledFile> c(m, "GdalRasterImage",
                                                        doc());
    c.attr("Byte") = static_cast<int>(GdalRasterImage::Byte);
    c.attr("UInt16") = static_cast<int>(GdalRasterImage::UInt16);
    c.attr("Int16") = static_cast<int>(GdalRasterImage::Int16);
    c.attr("UInt32") = static_cast<int>(GdalRasterImage::UInt32);
    c.attr("Int32") = static_cast<int>(GdalRasterImage::Int32);
    c.attr("Float32") = static_cast<int>(GdalRasterImage::Float32);
    c.attr("Float64") = static_cast<int>(GdalRasterImage::Float64);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      int Number_line, int Number_sample, int Number_band,
                      int Dt, const std::string& Options, int Number_tile,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<GdalRasterImage>(
                Fname, Driver_name, Number_line, Number_sample, Number_band, Dt,
                Options, Number_tile, Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "Number_line"_a, "Number_sample"_a,
          "Number_band"_a, "Dt"_a, "Options"_a = "", "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      const MapInfo& Mi, int Number_band, int Dt,
                      const std::string& Options, int Number_tile,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<GdalRasterImage>(
                Fname, Driver_name, Mi, Number_band, Dt, Options, Number_tile,
                Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "Mi"_a, "Number_band"_a, "Dt"_a,
          "Options"_a = "", "Number_tile"_a = 4, "Tile_number_line"_a = -1,
          "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::shared_ptr<Gdal<GByte>>& Data) {
            return std::make_shared<GdalRasterImage>(Data);
          }),
          "Data"_a);
    c.def(nb::new_([](const std::shared_ptr<Gdal<GUInt16>>& Data) {
            return std::make_shared<GdalRasterImage>(Data);
          }),
          "Data"_a);
    c.def(nb::new_([](const std::shared_ptr<Gdal<GInt16>>& Data) {
            return std::make_shared<GdalRasterImage>(Data);
          }),
          "Data"_a);
    c.def(nb::new_([](const std::shared_ptr<Gdal<GUInt32>>& Data) {
            return std::make_shared<GdalRasterImage>(Data);
          }),
          "Data"_a);
    c.def(nb::new_([](const std::shared_ptr<Gdal<GInt32>>& Data) {
            return std::make_shared<GdalRasterImage>(Data);
          }),
          "Data"_a);
    c.def(nb::new_([](const std::shared_ptr<Gdal<float>>& Data) {
            return std::make_shared<GdalRasterImage>(Data);
          }),
          "Data"_a);
    c.def(nb::new_([](const std::shared_ptr<Gdal<double>>& Data) {
            return std::make_shared<GdalRasterImage>(Data);
          }),
          "Data"_a);
    c.def(
        nb::new_([](const std::string& Fname, int Band_id, int Number_tile,
                    bool Update, int Tile_number_line, int Tile_number_sample) {
          return std::make_shared<GdalRasterImage>(Fname, Band_id, Number_tile,
                                                   Update, Tile_number_line,
                                                   Tile_number_sample);
        }),
        "Fname"_a, "Band_id"_a = 1, "Number_tile"_a = 4, "Update"_a = false,
        "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def(
        nb::new_([](const std::string& Fname, int Band_id,
                    const std::string& Allowed_drivers,
                    const std::string& Open_options,
                    const std::string& Sibling_files, int Number_tile,
                    bool Update, int Tile_number_line, int Tile_number_sample) {
          return std::make_shared<GdalRasterImage>(
              Fname, Band_id, Allowed_drivers, Open_options, Sibling_files,
              Number_tile, Update, Tile_number_line, Tile_number_sample);
        }),
        "Fname"_a, "Band_id"_a, "Allowed_drivers"_a, "Open_options"_a = "",
        "Sibling_files"_a = "", "Number_tile"_a = 4, "Update"_a = false,
        "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def(nb::new_([](const std::string& Fname, const std::string& Driver_name,
                      const GdalRasterImage& Source, const std::string& Options,
                      bool Log_progress, int Band_id, int Number_tile,
                      int Tile_number_line, int Tile_number_sample) {
            return std::make_shared<GdalRasterImage>(
                Fname, Driver_name, Source, Options, Log_progress, Band_id,
                Number_tile, Tile_number_line, Tile_number_sample);
          }),
          "Fname"_a, "Driver_name"_a, "Source"_a, "Options"_a = "",
          "Log_progress"_a = false, "Band_id"_a = 1, "Number_tile"_a = 4,
          "Tile_number_line"_a = -1, "Tile_number_sample"_a = -1);
    c.def_static("read_all_bands", &GdalRasterImage::read_all_bands, "Fname"_a,
                 doc("read_all_bands"));
    c.def("flush", nb::overload_cast<>(&GdalRasterImage::flush, nb::const_),
          doc("flush"));
    c.def("close", &GdalRasterImage::close, doc("close"));
    c.def("set_map_info", &GdalRasterImage::set_map_info, "Mi"_a,
          doc("set_map_info"));
    c.def("set_rpc", &GdalRasterImage::set_rpc, "R"_a, doc("set_rpc"));
    c.def("metadata_list", &GdalRasterImage::metadata_list, "Domain"_a = "",
          doc("metadata_list"));
    c.def("has_metadata", &GdalRasterImage::has_metadata, "M"_a,
          "Domain"_a = "", doc("has_metadata"));
    c.def("set_metadata", &GdalRasterImage::set_metadata, "M"_a, "Val"_a,
          "Domain"_a = "", doc("set_metadata"));
    c.def("map_info_from_nitf_corner",
          &GdalRasterImage::map_info_from_nitf_corner, "Approx_ok"_a = false,
          doc("map_info_from_nitf_corner"));
    c.def("set_fill_value", &GdalRasterImage::set_fill_value, "Fill_value"_a,
          doc("set_fill_value"));
    c.def("set_scale", &GdalRasterImage::set_scale, "Scale_value"_a,
          doc("set_scale"));
    c.def("set_offset", &GdalRasterImage::set_offset, "Offset_value"_a,
          doc("set_offset"));
    c.def("write_gdal", &GdalRasterImage::write_gdal, "Fname"_a,
          "Driver_name"_a, "Options"_a = "", doc("write_gdal"));
    c.def_static(
        "save_to_erdas",
        nb::overload_cast<const std::string&, const RasterImage&, int, int>(
            &GdalRasterImage::save_to_erdas),
        "Oname"_a, "Mi"_a, "Dt"_a = static_cast<int>(GDT_Byte),
        "Fill_value"_a = 0, doc("save_to_erdas"));
    c.def_static(
        "save_to_erdas",
        nb::overload_cast<const std::string&, const RasterImage&,
                          const RasterImage&, const RasterImage&, int, int>(
            &GdalRasterImage::save_to_erdas),
        "Oname"_a, "Mi_r"_a, "Mi_g"_a, "Mi_b"_a,
        "Dt"_a = static_cast<int>(GDT_Byte), "Fill_value"_a = 0,
        doc("save_to_erdas"));
    c.def_static("save_to_erdas",
                 nb::overload_cast<const std::string&, const RasterImage&,
                                   const RasterImage&, const RasterImage&,
                                   const RasterImage&, int, int>(
                     &GdalRasterImage::save_to_erdas),
                 "Oname"_a, "Mi_r"_a, "Mi_g"_a, "Mi_b"_a, "Mi_ir"_a,
                 "Dt"_a = static_cast<int>(GDT_Byte), "Fill_value"_a = 0,
                 doc("save_to_erdas"));
    c.def_static(
        "save_to_erdas",
        nb::overload_cast<const std::string&,
                          const std::vector<std::shared_ptr<RasterImage>>&, int,
                          int>(&GdalRasterImage::save_to_erdas),
        "Oname"_a, "d"_a, "Dt"_a = static_cast<int>(GDT_Byte),
        "Fill_value"_a = 0, doc("save_to_erdas"));
    c.def_static(
        "save_to_erdas",
        nb::overload_cast<const std::string&, const RasterImageMultiBand&, int,
                          int>(&GdalRasterImage::save_to_erdas),
        "Oname"_a, "d"_a, "Dt"_a = static_cast<int>(GDT_Byte),
        "Fill_value"_a = 0, doc("save_to_erdas"));
    c.def_static("save",
                 nb::overload_cast<const std::string&, const std::string&,
                                   const RasterImage&, int, const std::string&,
                                   bool, int>(&GdalRasterImage::save),
                 "Oname"_a, "Driver"_a, "Mi"_a,
                 "Dt"_a = static_cast<int>(GDT_Byte), "Option"_a = "",
                 "Require_copy"_a = false, "Fill_value"_a = -1000, doc("save"));
    c.def_prop_ro(
        "gdal_data_base",
        nb::overload_cast<>(&GdalRasterImage::gdal_data_base_ptr, nb::const_),
        doc("gdal_data_base_ptr"));
    c.def_prop_ro("is_closed",
                  nb::overload_cast<>(&GdalRasterImage::is_closed, nb::const_),
                  doc("is_closed"));
    c.def_prop_ro("file_names",
                  nb::overload_cast<>(&GdalRasterImage::file_names, nb::const_),
                  doc("file_names"));
    c.def_prop_ro("band_id",
                  nb::overload_cast<>(&GdalRasterImage::band_id, nb::const_),
                  doc("band_id"));
    c.def_prop_ro("offset",
                  nb::overload_cast<>(&GdalRasterImage::offset, nb::const_),
                  doc("offset"));
    c.def_prop_ro("scale",
                  nb::overload_cast<>(&GdalRasterImage::scale, nb::const_),
                  doc("scale"));
    c.def_prop_ro("unit_type",
                  nb::overload_cast<>(&GdalRasterImage::unit_type, nb::const_),
                  doc("unit_type"));
    c.def_prop_ro(
        "raster_data_type",
        nb::overload_cast<>(&GdalRasterImage::raster_data_type, nb::const_),
        doc("raster_data_type"));
    c.def_prop_ro("update",
                  nb::overload_cast<>(&GdalRasterImage::update, nb::const_),
                  doc("update"));
    c.def_prop_ro("rpc", nb::overload_cast<>(&GdalRasterImage::rpc, nb::const_),
                  doc("rpc"));
    c.def_prop_ro("map_info",
                  nb::overload_cast<>(&GdalRasterImage::map_info, nb::const_),
                  doc("map_info"));
    c.def_prop_ro("has_gcps",
                  nb::overload_cast<>(&GdalRasterImage::has_gcps, nb::const_),
                  doc("has_gcps"));
    c.def_prop_ro("gcps",
                  nb::overload_cast<>(&GdalRasterImage::gcps, nb::const_),
                  doc("gcps"));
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
    //       if(isinstance(key, list) or isinstance(key, tuple)):
    //         domain, ky = key
    //         return self.metadata(ky, domain)
    //       else:
    //         return self.metadata(key)
    //
    //   def __setitem__(self, key, v):
    //       if(isinstance(key, list) or isinstance(key, tuple)):
    //         domain, ky = key
    //         self.set_metadata(ky, v, domain)
    //       else:
    //         self.set_metadata(key, v)
    //
    //   def __contains__(self, key):
    //       if(isinstance(key, list) or isinstance(key, tuple)):
    //         domain, ky = key
    //         return self.has_metadata(ky, domain)
    //       else:
    //         return self.has_metadata(key)
    //
    //
    // HAND CONVERT: %extend  {
    //        std::string metadata(const std::string& Metadata_item) const
    //        {
    //           return $self->metadata<std::string>(Metadata_item);
    //        }
    //        std::string metadata(const std::string& Metadata_item, const std::string& D) const
    //        {
    //           return $self->metadata<std::string>(Metadata_item, D);
    //        }
    //        static void save_to_file(const char* Oname, const RasterImage& Ri,
    //   			      const char* Type, int Out_type = GDT_UInt16)
    //        {
    //           GDALDriver* driver = (GDALDriver*) GDALGetDriverByName(Type);
    //   	if(!driver) {
    //   	  Exception e("Unrecognized type ");
    //   	  e << Type;
    //   	  throw e;
    //           }
    //           boost::shared_ptr<GDALDataset> gd(
    //   	    driver->Create(Oname, Ri.number_sample(),
    //   			   Ri.number_line(), 1, GDALDataType(Out_type), 0));
    //           if(!gd.get()) {
    //               Exception e;
    //               e << "Creating GDAL file " << Oname << " failed";
    //               throw e;
    //           }
    //           GdalRasterImage out_img(gd);
    //   	if(Ri.has_map_info())
    //   	  out_img.set_map_info(Ri.map_info());
    //   	if(Ri.has_rpc())
    //   	  out_img.set_rpc(Ri.rpc());
    //
    //
    //
    //
    //
    //           copy(Ri, out_img);
    //        }
    //     }
    cxx_python_rules_nb::register_type<GdalRasterImage>();
  }
}

// Python bindings for raster_image.h, image_ground_connection.h (converted from raster_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "raster_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_image(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::RasterImageTileIterator");
    nb::class_<RasterImageTileIterator> c(m, "RasterImageTileIterator", doc(),
                                          nb::dynamic_attr(),
                                          nb::is_weak_referenceable());
    c.def(nb::new_([](const RasterImage& Ri) {
            return std::make_shared<RasterImageTileIterator>(Ri);
          }),
          "Ri"_a);
    c.def("next", &RasterImageTileIterator::operator++, doc("operator++"));
    c.def_prop_ro(
        "istart",
        nb::overload_cast<>(&RasterImageTileIterator::istart, nb::const_),
        doc("istart"));
    c.def_prop_ro(
        "jstart",
        nb::overload_cast<>(&RasterImageTileIterator::jstart, nb::const_),
        doc("jstart"));
    c.def_prop_ro(
        "iend", nb::overload_cast<>(&RasterImageTileIterator::iend, nb::const_),
        doc("iend"));
    c.def_prop_ro(
        "jend", nb::overload_cast<>(&RasterImageTileIterator::jend, nb::const_),
        doc("jend"));
    c.def_prop_ro(
        "number_line",
        nb::overload_cast<>(&RasterImageTileIterator::number_line, nb::const_),
        doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&RasterImageTileIterator::number_sample,
                                      nb::const_),
                  doc("number_sample"));
    c.def_prop_ro(
        "end", nb::overload_cast<>(&RasterImageTileIterator::end, nb::const_),
        doc("end"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RasterImageTileIterator>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterImage");
    nb::class_<RasterImage> c(m, "RasterImage", doc(), nb::dynamic_attr(),
                              nb::is_weak_referenceable());
    c.def("interpolate",
          nb::overload_cast<double, double>(&RasterImage::interpolate,
                                            nb::const_),
          "Line"_a, "Sample"_a, doc("interpolate"));
    c.def("overview", &RasterImage::overview, "Min_number_sample"_a,
          doc("overview"));
    c.def("interpolate",
          nb::overload_cast<const ImageCoordinate&>(&RasterImage::interpolate,
                                                    nb::const_),
          "Ic"_a, doc("interpolate"));
    c.def("read", nb::overload_cast<int, int>(&RasterImage::read, nb::const_),
          "Line"_a, "Sample"_a, doc("read"));
    c.def("unchecked_read_double",
          nb::overload_cast<int, int>(&RasterImage::unchecked_read_double,
                                      nb::const_),
          "Line"_a, "Sample"_a, doc("unchecked_read_double"));
    c.def("read",
          nb::overload_cast<int, int, int, int>(&RasterImage::read, nb::const_),
          "Lstart"_a, "Sstart"_a, "Number_line"_a, "Number_sample"_a,
          doc("read"));
    c.def("read_with_pad", &RasterImage::read_with_pad, "Lstart"_a, "Sstart"_a,
          "Number_line"_a, "Number_sample"_a, "Fill_value"_a = 0,
          doc("read_with_pad"));
    c.def("read_double", &RasterImage::read_double, "Lstart"_a, "Sstart"_a,
          "Number_line"_a, "Number_sample"_a, doc("read_double"));
    c.def("read_double_with_pad", &RasterImage::read_double_with_pad,
          "Lstart"_a, "Sstart"_a, "Number_line"_a, "Number_sample"_a,
          "Fill_value"_a = 0.0, doc("read_double_with_pad"));
    c.def("read",
          nb::overload_cast<const RasterImageTileIterator&>(&RasterImage::read,
                                                            nb::const_),
          "Ti"_a, doc("read"));
    // One pixel: double first (finding 18: only the int form was bound,
    // so a float value raised TypeError). A python int matches the int
    // form exactly; a float or numpy float scalar takes the double one.
    c.def("write", nb::overload_cast<int, int, double>(&RasterImage::write),
          "Line"_a, "Sample"_a, "Val"_a, doc("write"));
    c.def("write", nb::overload_cast<int, int, int>(&RasterImage::write),
          "Line"_a, "Sample"_a, "Val"_a, doc("write"));
    // double first: when no overload matches exactly, the first that
    // converts is used (the caster refuses float to int anyway)
    c.def("write",
          nb::overload_cast<int, int, const blitz::Array<double, 2>&>(
              &RasterImage::write),
          "Lstart"_a, "Sstart"_a, "A"_a, doc("write"));
    c.def("write",
          nb::overload_cast<int, int, const blitz::Array<int, 2>&>(
              &RasterImage::write),
          "Lstart"_a, "Sstart"_a, "A"_a, doc("write"));
    c.def("ground_coordinate",
          nb::overload_cast<const ImageCoordinate&>(
              &RasterImage::ground_coordinate, nb::const_),
          "Ic"_a, doc("ground_coordinate"));
    c.def("ground_coordinate",
          nb::overload_cast<const ImageCoordinate&, const Dem&>(
              &RasterImage::ground_coordinate, nb::const_),
          "Ic"_a, "D"_a, doc("ground_coordinate"));
    c.def("ground_coordinate",
          nb::overload_cast<double, double>(&RasterImage::ground_coordinate,
                                            nb::const_),
          "Line"_a, "Sample"_a, doc("ground_coordinate"));
    c.def("ground_coordinate",
          nb::overload_cast<double, double, const Dem&>(
              &RasterImage::ground_coordinate, nb::const_),
          "Line"_a, "Sample"_a, "D"_a, doc("ground_coordinate"));
    c.def("coordinate",
          nb::overload_cast<const GroundCoordinate&>(&RasterImage::coordinate,
                                                     nb::const_),
          "Gc"_a, doc("coordinate"));
    c.def("coordinate",
          nb::overload_cast<const blitz::Array<double, 1>&,
                            const blitz::Array<double, 1>&>(
              &RasterImage::coordinate, nb::const_),
          "Lat"_a, "Lon"_a, doc("coordinate"));
    c.def_prop_ro(
        "copy_needs_double",
        nb::overload_cast<>(&RasterImage::copy_needs_double, nb::const_),
        doc("copy_needs_double"));
    c.def_prop_ro("number_line",
                  nb::overload_cast<>(&RasterImage::number_line, nb::const_),
                  doc("number_line"));
    c.def_prop_ro("number_sample",
                  nb::overload_cast<>(&RasterImage::number_sample, nb::const_),
                  doc("number_sample"));
    c.def_prop_ro(
        "number_tile_line",
        nb::overload_cast<>(&RasterImage::number_tile_line, nb::const_),
        doc("number_tile_line"));
    c.def_prop_ro(
        "number_tile_sample",
        nb::overload_cast<>(&RasterImage::number_tile_sample, nb::const_),
        doc("number_tile_sample"));
    c.def_prop_ro("has_map_info",
                  nb::overload_cast<>(&RasterImage::has_map_info, nb::const_),
                  doc("has_map_info"));
    c.def_prop_ro("map_info",
                  nb::overload_cast<>(&RasterImage::map_info, nb::const_),
                  doc("map_info"));
    c.def_prop_ro("grid_center_line_resolution",
                  nb::overload_cast<>(&RasterImage::grid_center_line_resolution,
                                      nb::const_),
                  doc("grid_center_line_resolution"));
    c.def_prop_ro("grid_center_sample_resolution",
                  nb::overload_cast<>(
                      &RasterImage::grid_center_sample_resolution, nb::const_),
                  doc("grid_center_sample_resolution"));
    c.def_prop_ro("has_rpc",
                  nb::overload_cast<>(&RasterImage::has_rpc, nb::const_),
                  doc("has_rpc"));
    c.def_prop_ro("rpc", nb::overload_cast<>(&RasterImage::rpc_ptr, nb::const_),
                  doc("rpc_ptr"));
    c.def_prop_ro("has_rsm",
                  nb::overload_cast<>(&RasterImage::has_rsm, nb::const_),
                  doc("has_rsm"));
    c.def_prop_ro("rsm", nb::overload_cast<>(&RasterImage::rsm, nb::const_),
                  doc("rsm"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RasterImage>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ArrayRasterImage");
    nb::class_<ArrayRasterImage> c(m, "ArrayRasterImage", doc(),
                                   nb::dynamic_attr(),
                                   nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<ArrayRasterImage>(); }));
    c.def("append", &ArrayRasterImage::push_back, "Img"_a, doc("push_back"));
    c.def("size", nb::overload_cast<>(&ArrayRasterImage::size, nb::const_),
          doc("size"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend and %pythoncode of raster_image.i.
    auto check = [](const ArrayRasterImage& self, int i) {
      if(i < 0 || i >= self.size())
        throw nb::index_error();
    };
    c.def(
        "get",
        [check](const ArrayRasterImage& self, int i) {
          check(self, i);
          return self(i);
        },
        "i"_a);
    c.def(
        "set",
        [check](ArrayRasterImage& self, int i,
                const std::shared_ptr<RasterImage>& V) {
          check(self, i);
          self(i) = V;
        },
        "i"_a, "V"_a);
    c.def("__getitem__", [check](const ArrayRasterImage& self, int i) {
      check(self, i);
      return self(i);
    });
    c.def("__setitem__", [check](ArrayRasterImage& self, int i,
                                 const std::shared_ptr<RasterImage>& V) {
      check(self, i);
      self(i) = V;
    });
    c.def("__len__", &ArrayRasterImage::size);
    cxx_python_rules_nb::register_type<ArrayRasterImage>();
  }
  m.def("copy_no_fill", &copy_no_fill, "Img_in"_a, "Img_out"_a,
        "Fill_value"_a = 0, "diagnostic"_a = false,
        cxx_python_rules_nb::doc("GeoCal::copy_no_fill"));
  m.def("fill_image", &fill_image, "Img"_a, "Fill_value"_a = 0,
        "diagnostic"_a = false, "Tile_nline"_a = -1, "Tile_nsamp"_a = -1,
        cxx_python_rules_nb::doc("GeoCal::fill_image"));
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<RasterImage>>>(
            m, "Vector_RasterImage", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}

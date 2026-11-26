// Python bindings for cart_lab_multifile.h, image_ground_connection.h (converted from cart_lab_multifile.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "cart_lab_multifile.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_cart_lab_multifile(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CartLabMultifile");
    nb::class_<CartLabMultifile, RasterMultifile> c(m, "CartLabMultifile",
                                                    doc());
    c.def("create_subset_file", &CartLabMultifile::create_subset_file,
          "Oname"_a, "Driver"_a, "Pt"_a,
          "Desired_map_info"_a.none() = std::shared_ptr<MapInfo>(),
          "Translate_arg"_a = "", "Options"_a = "", "boundary"_a = 0,
          "Verbose"_a = false, doc("create_subset_file"));
    c.def("set_tile_size", &CartLabMultifile::set_tile_size,
          "Number_tile_line"_a, "Number_tile_sample"_a, doc("set_tile_size"));
    c.def("change_to_geodetic360", &CartLabMultifile::change_to_geodetic360,
          doc("change_to_geodetic360"));
    c.def("change_to_geodetic", &CartLabMultifile::change_to_geodetic,
          doc("change_to_geodetic"));
    c.def_prop_ro(
        "directory_base",
        nb::overload_cast<>(&CartLabMultifile::directory_base, nb::const_),
        doc("directory_base"));
    c.def_prop_ro("resolved_directory_base",
                  &CartLabMultifile::resolved_directory_base,
                  doc("resolved_directory_base"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CartLabMultifile>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalCartLabMultifile");
    nb::class_<GdalCartLabMultifile, CartLabMultifile> c(
        m, "GdalCartLabMultifile", doc());
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<GdalCartLabMultifile>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarCartLabMultifile");
    nb::class_<VicarCartLabMultifile, CartLabMultifile> c(
        m, "VicarCartLabMultifile", doc());
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VicarCartLabMultifile>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::VicarCartLabMultifileSetup");
    nb::class_<VicarCartLabMultifileSetup, VicarCartLabMultifile> c(
        m, "VicarCartLabMultifileSetup", doc());
    // A python class derives from VicarCartLabMultifileSetup with an __init__ of its own
    // (geocal's python): constructed in __init__, not nb::new_.
    c.def(
        "__init__",
        [](VicarCartLabMultifileSetup* self,
           const std::shared_ptr<MapInfo>& Minfo, int Number_line_per_tile,
           int Number_sample_per_tile, int Number_tile_each_file,
           int Number_tile, bool Favor_memory_mapped, bool No_coverage_is_error,
           int No_coverage_fill_value, bool Force_area_pixel) {
          new(self) VicarCartLabMultifileSetup(
              Minfo, Number_line_per_tile, Number_sample_per_tile,
              Number_tile_each_file, Number_tile, Favor_memory_mapped,
              No_coverage_is_error, No_coverage_fill_value, Force_area_pixel);
        },
        "Minfo"_a, "Number_line_per_tile"_a = 100,
        "Number_sample_per_tile"_a = -1, "Number_tile_each_file"_a = 4,
        "Number_tile"_a = 4, "Favor_memory_mapped"_a = true,
        "No_coverage_is_error"_a = true, "No_coverage_fill_value"_a = -1,
        "Force_area_pixel"_a = false);
    c.def("file_add", &VicarCartLabMultifileSetup::file_add, "x1"_a, "y1"_a,
          "x2"_a, "y2"_a, "fname"_a, doc("file_add"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<VicarCartLabMultifileSetup>();
  }
}

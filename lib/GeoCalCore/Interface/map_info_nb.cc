// Python bindings for map_info.h (converted from map_info.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "map_info.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_map_info(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MapInfo");
    nb::class_<MapInfo> c(m, "MapInfo", doc(), nb::dynamic_attr(),
                          nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<MapInfo>(); }));
    c.def(nb::new_([](const std::shared_ptr<CoordinateConverter>& Conv,
                      double Ulc_x, double Ulc_y, double Lrc_x, double Lrc_y,
                      int Number_x_pixel, int Number_y_pixel, bool Is_point) {
            return std::make_shared<MapInfo>(Conv, Ulc_x, Ulc_y, Lrc_x, Lrc_y,
                                             Number_x_pixel, Number_y_pixel,
                                             Is_point);
          }),
          "Conv"_a, "Ulc_x"_a, "Ulc_y"_a, "Lrc_x"_a, "Lrc_y"_a,
          "Number_x_pixel"_a, "Number_y_pixel"_a, "Is_point"_a = false);
    c.def(nb::new_([](const std::shared_ptr<CoordinateConverter>& Conv,
                      const blitz::Array<double, 1>& Param, int Number_x_pixel,
                      int Number_y_pixel, bool Is_point) {
            return std::make_shared<MapInfo>(Conv, Param, Number_x_pixel,
                                             Number_y_pixel, Is_point);
          }),
          "Conv"_a, "Param"_a, "Number_x_pixel"_a, "Number_y_pixel"_a,
          "Is_point"_a = false);
    c.def("change_to_geodetic360", &MapInfo::change_to_geodetic360,
          doc("change_to_geodetic360"));
    c.def("change_to_geodetic", &MapInfo::change_to_geodetic,
          doc("change_to_geodetic"));
    c.def(
        "coordinate",
        [](const MapInfo& self, const GroundCoordinate& Gc) {
          double out0{};
          double out1{};
          self.coordinate(Gc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gc"_a, doc("coordinate"));
    c.def("cover", &MapInfo::cover, "Pt"_a, "boundary"_a = 0, doc("cover"));
    c.def("ground_coordinate",
          nb::overload_cast<double, double, const Dem&>(
              &MapInfo::ground_coordinate, nb::const_),
          "Pixel_x_index"_a, "Pixel_y_index"_a, "D"_a,
          doc("ground_coordinate"));
    c.def("ground_coordinate",
          nb::overload_cast<double, double>(&MapInfo::ground_coordinate,
                                            nb::const_),
          "Pixel_x_index"_a, "Pixel_y_index"_a, doc("ground_coordinate"));
    c.def("intersection", &MapInfo::intersection, "Mi"_a, doc("intersection"));
    c.def("map_union", &MapInfo::map_union, "Mi"_a, doc("map_union"));
    c.def(
        "index_to_coordinate",
        [](const MapInfo& self, double Pixel_x_index, double Pixel_y_index) {
          double out0{};
          double out1{};
          self.index_to_coordinate(Pixel_x_index, Pixel_y_index, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Pixel_x_index"_a, "Pixel_y_index"_a, doc("index_to_coordinate"));
    c.def(
        "index_to_coordinate",
        [](const MapInfo& self, const blitz::Array<double, 1>& Pixel_x_index,
           const blitz::Array<double, 1>& Pixel_y_index) {
          blitz::Array<double, 1> out0{};
          blitz::Array<double, 1> out1{};
          self.index_to_coordinate(Pixel_x_index, Pixel_y_index, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Pixel_x_index"_a, "Pixel_y_index"_a, doc("index_to_coordinate"));
    c.def(
        "index_to_coordinate",
        [](const MapInfo& self, const blitz::Array<double, 2>& Pixel_x_index,
           const blitz::Array<double, 2>& Pixel_y_index) {
          blitz::Array<double, 2> out0{};
          blitz::Array<double, 2> out1{};
          self.index_to_coordinate(Pixel_x_index, Pixel_y_index, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Pixel_x_index"_a, "Pixel_y_index"_a, doc("index_to_coordinate"));
    c.def(
        "coordinate_to_index",
        [](const MapInfo& self, double Pixel_x_coordinate,
           double Pixel_y_coordinate) {
          double out0{};
          double out1{};
          self.coordinate_to_index(Pixel_x_coordinate, Pixel_y_coordinate, out0,
                                   out1);
          return nb::make_tuple(out0, out1);
        },
        "Pixel_x_coordinate"_a, "Pixel_y_coordinate"_a,
        doc("coordinate_to_index"));
    // The results are returned (bound directly, the output arguments were
    // views that the C++ resized away from, finding 113)
    c.def(
        "coordinate_to_index",
        [](const MapInfo& self,
           const blitz::Array<double, 1>& Pixel_x_coordinate,
           const blitz::Array<double, 1>& Pixel_y_coordinate) {
          blitz::Array<double, 1> out0{};
          blitz::Array<double, 1> out1{};
          self.coordinate_to_index(Pixel_x_coordinate, Pixel_y_coordinate, out0,
                                   out1);
          return nb::make_tuple(out0, out1);
        },
        "Pixel_x_coordinate"_a, "Pixel_y_coordinate"_a,
        doc("coordinate_to_index"));
    // The results are returned (bound directly, the output arguments were
    // views that the C++ resized away from, finding 113)
    c.def(
        "coordinate_to_index",
        [](const MapInfo& self,
           const blitz::Array<double, 2>& Pixel_x_coordinate,
           const blitz::Array<double, 2>& Pixel_y_coordinate) {
          blitz::Array<double, 2> out0{};
          blitz::Array<double, 2> out1{};
          self.coordinate_to_index(Pixel_x_coordinate, Pixel_y_coordinate, out0,
                                   out1);
          return nb::make_tuple(out0, out1);
        },
        "Pixel_x_coordinate"_a, "Pixel_y_coordinate"_a,
        doc("coordinate_to_index"));
    c.def("subset",
          nb::overload_cast<int, int, int, int>(&MapInfo::subset, nb::const_),
          "x_index"_a, "y_index"_a, "nx_pixel"_a, "ny_pixel"_a, doc("subset"));
    c.def("subset",
          nb::overload_cast<double, double, int, int>(&MapInfo::subset,
                                                      nb::const_),
          "x_index"_a, "y_index"_a, "nx_pixel"_a, "ny_pixel"_a, doc("subset"));
    c.def("scale", &MapInfo::scale, "Number_x_per_pixel"_a,
          "Number_y_per_pixel"_a, doc("scale"));
    c.def_prop_ro("is_geodetic_360",
                  nb::overload_cast<>(&MapInfo::is_geodetic_360, nb::const_),
                  doc("is_geodetic_360"));
    c.def_prop_ro(
        "coordinate_converter",
        nb::overload_cast<>(&MapInfo::coordinate_converter_ptr, nb::const_),
        doc("coordinate_converter_ptr"));
    c.def_prop_ro("is_point",
                  nb::overload_cast<>(&MapInfo::is_point, nb::const_),
                  doc("is_point"));
    c.def_prop_ro("lrc_x", nb::overload_cast<>(&MapInfo::lrc_x, nb::const_),
                  doc("lrc_x"));
    c.def_prop_ro("lrc_y", nb::overload_cast<>(&MapInfo::lrc_y, nb::const_),
                  doc("lrc_y"));
    c.def_prop_ro("number_x_pixel",
                  nb::overload_cast<>(&MapInfo::number_x_pixel, nb::const_),
                  doc("number_x_pixel"));
    c.def_prop_ro("number_y_pixel",
                  nb::overload_cast<>(&MapInfo::number_y_pixel, nb::const_),
                  doc("number_y_pixel"));
    c.def_prop_ro("resolution_meter",
                  nb::overload_cast<>(&MapInfo::resolution_meter, nb::const_),
                  doc("resolution_meter"));
    c.def_prop_ro("resolution_x",
                  nb::overload_cast<>(&MapInfo::resolution_x, nb::const_),
                  doc("resolution_x"));
    c.def_prop_ro("resolution_y",
                  nb::overload_cast<>(&MapInfo::resolution_y, nb::const_),
                  doc("resolution_y"));
    c.def_prop_ro("ulc_x", nb::overload_cast<>(&MapInfo::ulc_x, nb::const_),
                  doc("ulc_x"));
    c.def_prop_ro("ulc_y", nb::overload_cast<>(&MapInfo::ulc_y, nb::const_),
                  doc("ulc_y"));
    c.def_prop_ro("transform",
                  nb::overload_cast<>(&MapInfo::transform, nb::const_),
                  doc("transform"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<MapInfo>();
  }
}

// Python bindings for map_info_image_ground_connection.h, image_ground_connection.h (converted from map_info_image_ground_connection.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "map_info_image_ground_connection.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_map_info_image_ground_connection(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::MapInfoImageGroundConnection");
    nb::class_<MapInfoImageGroundConnection, ImageGroundConnection> c(
        m, "MapInfoImageGroundConnection", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Img,
                      const std::shared_ptr<Dem>& D, const std::string& Title) {
            return std::make_shared<MapInfoImageGroundConnection>(Img, D,
                                                                  Title);
          }),
          "Img"_a.none(), "D"_a, "Title"_a = "Image");
    c.def(nb::new_([](const std::shared_ptr<RasterImageMultiBand>& Img_mb,
                      const std::shared_ptr<Dem>& D, const std::string& Title) {
            return std::make_shared<MapInfoImageGroundConnection>(Img_mb, D,
                                                                  Title);
          }),
          "Img_mb"_a.none(), "D"_a, "Title"_a = "Image");
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Img,
                      const std::shared_ptr<RasterImageMultiBand>& Img_mb,
                      const std::shared_ptr<Dem>& D, const std::string& Title) {
            return std::make_shared<MapInfoImageGroundConnection>(Img, Img_mb,
                                                                  D, Title);
          }),
          "Img"_a.none(), "Img_mb"_a.none(), "D"_a, "Title"_a = "Image");
    c.def(
        "cf_look_vector",
        [](const MapInfoImageGroundConnection& self,
           const ImageCoordinate& Ic) {
          CartesianFixedLookVector out0{};
          std::shared_ptr<CartesianFixed> out1{};
          self.cf_look_vector(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("cf_look_vector"));
    c.def("ground_coordinate_dem",
          &MapInfoImageGroundConnection::ground_coordinate_dem, "Ic"_a, "D"_a,
          doc("ground_coordinate_dem"));
    c.def("image_coordinate",
          nb::overload_cast<const GroundCoordinate&>(
              &MapInfoImageGroundConnection::image_coordinate, nb::const_),
          "Gc"_a, doc("image_coordinate"));
    cxx_python_rules_nb::printable(c);
    // Pickled as the constructor arguments, as pickle_init does, plus the
    // values these leave out (the GLAS/GFM ids, dynamic range and
    // covariance, P16 S25) as the pickle state.
    c.def_static("pickle_format_version", []() { return 2; });
    c.def("__reduce__", [](nb::handle self) {
      nb::list args;
      args.append(self.type());
      args.append(2);
      for(const char* a : {"image", "image_multi_band", "dem", "title"})
        args.append(self.attr(a));
      return nb::make_tuple(
          cxx_python_rules_nb::support().attr("_new_from_init"),
          nb::tuple(args),
          nb::module_::import_("geocal.image_ground_connection")
              .attr("_igc_extra_state")(self));
    });
    c.def("__setstate__", [](nb::handle self, nb::handle state) {
      nb::module_::import_("geocal.image_ground_connection")
          .attr("_igc_set_extra_state")(self, state);
    });
    cxx_python_rules_nb::register_type<MapInfoImageGroundConnection>();
  }
}

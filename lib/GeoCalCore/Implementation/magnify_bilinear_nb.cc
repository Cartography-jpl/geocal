// Python bindings for magnify_bilinear.h, image_ground_connection.h (converted from magnify_bilinear.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "magnify_bilinear.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_magnify_bilinear(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MagnifyBilinear");
    nb::class_<MagnifyBilinear, CalcRaster> c(m, "MagnifyBilinear", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage>& Data, int Magfactor,
                      int Number_tile) {
            return std::make_shared<MagnifyBilinear>(Data, Magfactor,
                                                     Number_tile);
          }),
          "Data"_a, "Magfactor"_a, "Number_tile"_a = 4);
    c.def_prop_ro(
        "underlying_data",
        nb::overload_cast<>(&MagnifyBilinear::underlying_data, nb::const_),
        doc("underlying_data"));
    c.def_prop_ro(
        "magnification_factor",
        nb::overload_cast<>(&MagnifyBilinear::magnification_factor, nb::const_),
        doc("magnification_factor"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_init(
        c, 1, {"underlying_data", "magnification_factor"});
    cxx_python_rules_nb::register_type<MagnifyBilinear>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs(
        "GeoCal::MagnifyBilinearImageGroundConnection");
    nb::class_<MagnifyBilinearImageGroundConnection, ImageGroundConnection> c(
        m, "MagnifyBilinearImageGroundConnection", doc());
    c.def(nb::new_([](const std::shared_ptr<ImageGroundConnection>& Ig_original,
                      int Magfactor) {
            return std::make_shared<MagnifyBilinearImageGroundConnection>(
                Ig_original, Magfactor);
          }),
          "Ig_original"_a, "Magfactor"_a);
    c.def(
        "cf_look_vector",
        [](const MagnifyBilinearImageGroundConnection& self,
           const ImageCoordinate& Ic) {
          CartesianFixedLookVector out0{};
          std::shared_ptr<CartesianFixed> out1{};
          self.cf_look_vector(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("cf_look_vector"));
    c.def("ground_coordinate_dem",
          &MagnifyBilinearImageGroundConnection::ground_coordinate_dem, "Ic"_a,
          "D"_a, doc("ground_coordinate_dem"));
    c.def("image_coordinate",
          &MagnifyBilinearImageGroundConnection::image_coordinate, "Gc"_a,
          doc("image_coordinate"));
    c.def_prop_ro("original_image_ground_connection",
                  nb::overload_cast<>(&MagnifyBilinearImageGroundConnection::
                                          original_image_ground_connection,
                                      nb::const_),
                  doc("original_image_ground_connection"));
    c.def_prop_ro(
        "magnification_factor",
        nb::overload_cast<>(
            &MagnifyBilinearImageGroundConnection::magnification_factor,
            nb::const_),
        doc("magnification_factor"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Pickles of 2.0 before finding 31 hold the constructor arguments
    // (format version 1, read by _new_from_init); keep reading them.
    c.def_static("pickle_format_version", []() { return 1; });
    cxx_python_rules_nb::register_type<MagnifyBilinearImageGroundConnection>();
  }
}

// Python bindings for raster_image_multi_band.h, raster_image_multi_band_variable.h, image_ground_connection.h (converted from raster_image_multi_band.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "raster_image_multi_band.h"
#include "raster_image_multi_band_variable.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_image_multi_band(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterImageMultiBand");
    nb::class_<RasterImageMultiBand> c(m, "RasterImageMultiBand", doc(),
                                       nb::dynamic_attr(),
                                       nb::is_weak_referenceable());
    c.def("raster_image", &RasterImageMultiBand::raster_image_ptr, "band"_a,
          doc("raster_image_ptr"));
    c.def("read", &RasterImageMultiBand::read, "Lstart"_a, "Sstart"_a,
          "Nline"_a, "Nsamp"_a, doc("read"));
    c.def("read_double", &RasterImageMultiBand::read_double, "Lstart"_a,
          "Sstart"_a, "Nline"_a, "Nsamp"_a, doc("read_double"));
    // double first, as RasterImage.write (before 2.0 only the int one was
    // bound, so float data was truncated)
    c.def("write",
          nb::overload_cast<int, int, const blitz::Array<double, 3>&>(
              &RasterImageMultiBand::write),
          "Lstart"_a, "Sstart"_a, "Data"_a, doc("write"));
    c.def("write",
          nb::overload_cast<int, int, const blitz::Array<int, 3>&>(
              &RasterImageMultiBand::write),
          "Lstart"_a, "Sstart"_a, "Data"_a, doc("write"));
    c.def("overview", &RasterImageMultiBand::overview, "Min_number_sample"_a,
          doc("overview"));
    c.def_prop_ro(
        "number_band",
        nb::overload_cast<>(&RasterImageMultiBand::number_band, nb::const_),
        doc("number_band"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RasterImageMultiBand>();
  }
  m.def("copy_raster",
        nb::overload_cast<const RasterImage&, RasterImage&, bool, int, int>(
            &copy),
        "Img_in"_a, "Img_out"_a, "Diagnostic"_a = false, "Tile_nline"_a = -1,
        "Tile_nsamp"_a = -1, cxx_python_rules_nb::doc("GeoCal::copy"));
  m.def("copy_raster",
        nb::overload_cast<const RasterImageMultiBand&, RasterImageMultiBand&,
                          bool>(&copy),
        "Img_in"_a, "Img_out"_a, "Log_progress"_a = false,
        cxx_python_rules_nb::doc("GeoCal::copy"));
}

// Python bindings for raster_multifile.h, image_ground_connection.h (converted from raster_multifile.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "raster_multifile.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_raster_multifile(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RasterMultifile");
    nb::class_<RasterMultifile, RasterImageVariable> c(m, "RasterMultifile",
                                                       doc());
    c.def("reset_number_file_read", &RasterMultifile::reset_number_file_read,
          doc("reset_number_file_read"));
    c.def_prop_ro(
        "number_file_read",
        nb::overload_cast<>(&RasterMultifile::number_file_read, nb::const_),
        doc("number_file_read"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RasterMultifile>();
  }
}

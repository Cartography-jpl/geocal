// Python bindings for memory_raster_image_float.h, image_ground_connection.h (converted from memory_raster_image_float.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "memory_raster_image_float.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_memory_raster_image_float(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::MemoryRasterImageFloat");
    nb::class_<MemoryRasterImageFloat, RasterImageVariable> c(
        m, "MemoryRasterImageFloat", doc());
    c.def(nb::new_([](int Number_line, int Number_sample) {
            return std::make_shared<MemoryRasterImageFloat>(Number_line,
                                                            Number_sample);
          }),
          "Number_line"_a = 0, "Number_sample"_a = 0);
    c.def(nb::new_([](int Number_line, int Number_sample, double Fill_value) {
            return std::make_shared<MemoryRasterImageFloat>(
                Number_line, Number_sample, Fill_value);
          }),
          "Number_line"_a, "Number_sample"_a, "Fill_value"_a);
    c.def(nb::new_([](const MapInfo& Mi) {
            return std::make_shared<MemoryRasterImageFloat>(Mi);
          }),
          "Mi"_a);
    // double first: when no overload matches exactly, the first that
    // converts is used (the caster refuses float to int anyway)
    c.def("write",
          nb::overload_cast<int, int, const blitz::Array<double, 2>&>(
              &MemoryRasterImageFloat::write),
          "Lstart"_a, "Sstart"_a, "A"_a, doc("write"));
    c.def("write",
          nb::overload_cast<int, int, const blitz::Array<int, 2>&>(
              &MemoryRasterImageFloat::write),
          "Lstart"_a, "Sstart"_a, "A"_a, doc("write"));
    c.def_prop_ro(
        "data", nb::overload_cast<>(&MemoryRasterImageFloat::data, nb::const_),
        doc("data"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // Overloads of a base class that the class's own declaration hides
    // (SWIG's python kept them).
    // One pixel: double first (finding 18: only the int form was bound,
    // so a float value raised TypeError). A python int matches the int
    // form exactly; a float or numpy float scalar takes the double one.
    c.def("write", nb::overload_cast<int, int, double>(&RasterImage::write),
          "Line"_a, "Sample"_a, "Val"_a, doc("write"));
    c.def("write", nb::overload_cast<int, int, int>(&RasterImage::write),
          "Line"_a, "Sample"_a, "Val"_a, doc("write"));
    cxx_python_rules_nb::register_type<MemoryRasterImageFloat>();
  }
}

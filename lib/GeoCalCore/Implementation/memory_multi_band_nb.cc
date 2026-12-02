// Python bindings for memory_multi_band.h, image_ground_connection.h (converted from memory_multi_band.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "memory_multi_band.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_memory_multi_band(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MemoryMultiBand");
    nb::class_<MemoryMultiBand, RasterImageMultiBandVariable> c(
        m, "MemoryMultiBand", doc());
    c.def(nb::new_([](const RasterImageMultiBand& R) {
            return std::make_shared<MemoryMultiBand>(R);
          }),
          "R"_a);
    // The data in the type it is kept in: int for an integer source,
    // double for a real one (P16 S1)
    c.def_prop_ro(
        "data",
        [](const MemoryMultiBand& M) -> nb::object {
          if(M.is_real())
            return nb::cast(M.data_double());
          return nb::cast(M.data());
        },
        nb::for_getter(nb::sig("def data(self, /) -> numpy.typing.NDArray")),
        doc("data"));
    c.def_prop_ro("data_double", &MemoryMultiBand::data_double,
                  doc("data_double"));
    c.def_prop_ro("is_real", &MemoryMultiBand::is_real, doc("is_real"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<MemoryMultiBand>();
  }
}

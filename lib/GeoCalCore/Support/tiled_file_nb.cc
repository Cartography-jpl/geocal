// Python bindings for tiled_file.h (converted from tiled_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "tiled_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// tiled_file.i's typemaps for std::array<std::ptrdiff_t, 2> (a sequence in,
// a numpy intp array out) are what cxx_python_rules' std::array caster does.
void init_tiled_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TiledFileBase<2>");
    nb::class_<TiledFileBase<2>> c(m, "TiledFileBase_2", doc(),
                                   nb::dynamic_attr(),
                                   nb::is_weak_referenceable());
    c.def("reset_number_swap", &TiledFileBase<2>::reset_number_swap,
          doc("reset_number_swap"));
    c.def("get_int", &TiledFileBase<2>::get_int, "Index"_a, doc("get_int"));
    c.def("get_double", &TiledFileBase<2>::get_double, "Index"_a,
          doc("get_double"));
    c.def("read_int", &TiledFileBase<2>::read_int, "Min_index"_a, "Max_index"_a,
          "Res"_a, doc("read_int"));
    c.def("read_double", &TiledFileBase<2>::read_double, "Min_index"_a,
          "Max_index"_a, "Res"_a, doc("read_double"));
    c.def("write_int", &TiledFileBase<2>::write_int, "Index"_a, "Val"_a,
          doc("write_int"));
    c.def("write_double", &TiledFileBase<2>::write_double, "Index"_a, "Val"_a,
          doc("write_double"));
    c.def_prop_ro(
        "number_swap",
        nb::overload_cast<>(&TiledFileBase<2>::number_swap, nb::const_),
        doc("number_swap"));
    c.def_prop_ro("size",
                  nb::overload_cast<>(&TiledFileBase<2>::size, nb::const_),
                  doc("size"));
    c.def_prop_ro("tile_size",
                  nb::overload_cast<>(&TiledFileBase<2>::tile_size, nb::const_),
                  doc("tile_size"));
    cxx_python_rules_nb::register_type<TiledFileBase<2>>();
  }
}

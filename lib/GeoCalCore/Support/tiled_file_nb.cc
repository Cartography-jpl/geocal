// Python bindings for tiled_file.h (converted from tiled_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "tiled_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// HAND CONVERT: %typemap(in) const std::array<std::ptrdiff_t, 2>& (std::array<std::ptrdiff_t, 2> a)
//   {
//     PyObject* seq = PySequence_Fast($input, "expected a sequence of integers of the array length");
//     if(!seq)
//       SWIG_fail;
//     if(PySequence_Fast_GET_SIZE(seq) != 2) {
//       Py_DECREF(seq);
//       SWIG_exception_fail(SWIG_ValueError, "expected a sequence of integers of the array length");
//     }
//     for(std::size_t i = 0; i < 2; ++i) {
//       PyObject* v = PyNumber_Index(PySequence_Fast_GET_ITEM(seq, (Py_ssize_t) i));
//       if(!v) {
//         Py_DECREF(seq);
//         SWIG_fail;
//       }
//       a[i] = (std::ptrdiff_t) PyLong_AsSsize_t(v);
//       Py_DECREF(v);
//       if(PyErr_Occurred()) {
//         Py_DECREF(seq);
//         SWIG_fail;
//       }
//     }
//     Py_DECREF(seq);
//     $1 = &a;
//   }
// HAND CONVERT: %typecheck(1261) const std::array<std::ptrdiff_t, 2>& {
//     $1 = (PySequence_Check($input) && PySequence_Size($input) == 2) ? 1 : 0;
//     if(!$1)
//       PyErr_Clear();
//   }
// HAND CONVERT: %typemap(out) std::array<std::ptrdiff_t, 2> {
//     npy_intp dims[1] = {2};
//     $result = PyArray_SimpleNew(1, dims, NPY_INTP);
//     if(!$result)
//       SWIG_fail;
//     std::copy($1.begin(), $1.end(),
//               static_cast<npy_intp*>(PyArray_DATA((PyArrayObject*) $result)));
//   }
// HAND CONVERT: %typemap(out) const std::array<std::ptrdiff_t, 2>& {
//     npy_intp dims[1] = {2};
//     $result = PyArray_SimpleNew(1, dims, NPY_INTP);
//     if(!$result)
//       SWIG_fail;
//     std::copy($1->begin(), $1->end(),
//               static_cast<npy_intp*>(PyArray_DATA((PyArrayObject*) $result)));
//   }
void init_tiled_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TiledFileBase<2>");
    nb::class_<TiledFileBase<2>> c(m, "TiledFileBase_2", doc());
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

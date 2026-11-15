%include "geocal_common.i"

%{
#include "tiled_file.h"
%}

%base_import(generic_object)

// The index arrays (std::array<std::ptrdiff_t, D>). numpy has no typemaps
// for std::ptrdiff_t in swig_rules, so these are here: in, any sequence of
// D integers (list, tuple, numpy array); out, a numpy array of intp.
%define %tiled_file_index_array(LEN, PRECEDENCE)
%typemap(in) const std::array<std::ptrdiff_t, LEN>& (std::array<std::ptrdiff_t, LEN> a)
{
  PyObject* seq = PySequence_Fast($input, "expected a sequence of integers of the array length");
  if(!seq)
    SWIG_fail;
  if(PySequence_Fast_GET_SIZE(seq) != LEN) {
    Py_DECREF(seq);
    SWIG_exception_fail(SWIG_ValueError, "expected a sequence of integers of the array length");
  }
  for(std::size_t i = 0; i < LEN; ++i) {
    PyObject* v = PyNumber_Index(PySequence_Fast_GET_ITEM(seq, (Py_ssize_t) i));
    if(!v) {
      Py_DECREF(seq);
      SWIG_fail;
    }
    a[i] = (std::ptrdiff_t) PyLong_AsSsize_t(v);
    Py_DECREF(v);
    if(PyErr_Occurred()) {
      Py_DECREF(seq);
      SWIG_fail;
    }
  }
  Py_DECREF(seq);
  $1 = &a;
}
%typecheck(PRECEDENCE) const std::array<std::ptrdiff_t, LEN>& {
  $1 = (PySequence_Check($input) && PySequence_Size($input) == LEN) ? 1 : 0;
  if(!$1)
    PyErr_Clear();
}
%typemap(out) std::array<std::ptrdiff_t, LEN> {
  npy_intp dims[1] = {LEN};
  $result = PyArray_SimpleNew(1, dims, NPY_INTP);
  if(!$result)
    SWIG_fail;
  std::copy($1.begin(), $1.end(),
            static_cast<npy_intp*>(PyArray_DATA((PyArrayObject*) $result)));
}
%typemap(out) const std::array<std::ptrdiff_t, LEN>& {
  npy_intp dims[1] = {LEN};
  $result = PyArray_SimpleNew(1, dims, NPY_INTP);
  if(!$result)
    SWIG_fail;
  std::copy($1->begin(), $1->end(),
            static_cast<npy_intp*>(PyArray_DATA((PyArrayObject*) $result)));
}
%enddef
%tiled_file_index_array(2, 1261)

namespace GeoCal {
  template<std::size_t D> class TiledFileBase : public GenericObject {
public:
  typedef std::ptrdiff_t index;
  %python_attribute(number_swap, int)
  void reset_number_swap();
  %python_attribute(size, std::array<std::ptrdiff_t, D>)
  %python_attribute(tile_size, std::array<std::ptrdiff_t, D>)
  virtual int get_int(const std::array<std::ptrdiff_t, D>& Index) const = 0;
  virtual double get_double(const std::array<std::ptrdiff_t, D>& Index) const = 0;
  virtual void read_int(const std::array<std::ptrdiff_t, D>& Min_index, 
			const std::array<std::ptrdiff_t, D>& Max_index, 
			int* Res) const = 0;
  virtual void read_double(const std::array<std::ptrdiff_t, D>& Min_index, 
			   const std::array<std::ptrdiff_t, D>& Max_index, 
			   double* Res) const = 0;
  virtual void write_int(const std::array<std::ptrdiff_t, D>& Index, int Val) = 0;
  virtual void write_double(const std::array<std::ptrdiff_t, D>& Index, 
			    double Val) = 0;
};

}

%geocal_shared_ptr(GeoCal::TiledFileBase<2>);
%template(TiledFileBase_2) GeoCal::TiledFileBase<2>;
// List of things "import *" will include
%python_export("TiledFileBase_2")

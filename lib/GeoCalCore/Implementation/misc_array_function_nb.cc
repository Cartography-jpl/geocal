// Python bindings for misc_array_function.h (converted from misc_array_function.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "misc_array_function.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_misc_array_function(nb::module_& m)
{
  nb::enum_<array_local_edge_handle>(m, "array_local_edge_handle",
                                     nb::is_arithmetic())
      .value("ARRAY_LOCAL_MEDIAN_TRUNCATE", ARRAY_LOCAL_MEDIAN_TRUNCATE)
      .value("ARRAY_LOCAL_MEDIAN_ZEROPAD", ARRAY_LOCAL_MEDIAN_ZEROPAD)
      .value("ARRAY_LOCAL_MEDIAN_REPEAT", ARRAY_LOCAL_MEDIAN_REPEAT)
      .export_values();
  m.def("array_local_median", &array_local_median, "In"_a, "Window_nrow"_a,
        "Window_ncol"_a, "Edge_handle"_a = ARRAY_LOCAL_MEDIAN_TRUNCATE,
        "Number_task"_a = 1,
        // Runs on the ThreadPool, so it releases the GIL (no python here).
        nb::call_guard<nb::gil_scoped_release>(),
        cxx_python_rules_nb::doc("GeoCal::array_local_median"));
  m.def(
      "linear_gradient_bad_pixel_detection",
      &linear_gradient_bad_pixel_detection, "Img"_a, "Window_size"_a = 7,
      "Percentile"_a = 90.0, "Thresh_fact"_a = 2.0,
      "Nfail_thresh_percentage"_a = 75.0,
      "Edge_handle"_a = ARRAY_LOCAL_MEDIAN_TRUNCATE, "Number_task"_a = 1,
      // Runs on the ThreadPool, so it releases the GIL (no python here).
      nb::call_guard<nb::gil_scoped_release>(),
      cxx_python_rules_nb::doc("GeoCal::linear_gradient_bad_pixel_detection"));
  m.def("ray_cast_ground_coordinate", &ray_cast_ground_coordinate, "Igc"_a,
        "Cconv"_a,
        cxx_python_rules_nb::doc("GeoCal::ray_cast_ground_coordinate"));
}

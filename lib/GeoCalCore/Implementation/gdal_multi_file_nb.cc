// Python bindings for gdal_multi_file.h (converted from gdal_multi_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "gdal_multi_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_gdal_multi_file(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): MapProjectedMultifile; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::GdalMultiFile");
    nb::class_<GdalMultiFile> c(m, "GdalMultiFile", doc());
    c.def(nb::new_([](const std::vector<std::string> & File_list, int band, bool No_coverage_is_error, int Size_multiple_of, int Number_line_per_tile, int Number_sample_per_tile, int Number_tile_each_file, int Number_file, int No_coverage_fill_value) { return std::make_shared<GdalMultiFile>(File_list, band, No_coverage_is_error, Size_multiple_of, Number_line_per_tile, Number_sample_per_tile, Number_tile_each_file, Number_file, No_coverage_fill_value); }), "File_list"_a, "band"_a = 1, "No_coverage_is_error"_a = true, "Size_multiple_of"_a = 1, "Number_line_per_tile"_a = -1, "Number_sample_per_tile"_a = -1, "Number_tile_each_file"_a = 4, "Number_file"_a = 4, "No_coverage_fill_value"_a = 0);
    c.def("write", &GdalMultiFile::write, "Line"_a, "Sample"_a, "Val"_a, doc("write"));
    cxx_python_rules_nb::register_type<GdalMultiFile>();
  }
}

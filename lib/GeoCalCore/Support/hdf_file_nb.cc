// Python bindings for hdf_file.h (converted from hdf_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "hdf_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_hdf_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::HdfFile");
    nb::class_<HdfFile> c(m, "HdfFile", doc(), nb::dynamic_attr(),
                          nb::is_weak_referenceable());
    nb::enum_<HdfFile::Mode>(c, "Mode", nb::is_arithmetic())
        .value("READ", HdfFile::READ)
        .value("CREATE", HdfFile::CREATE)
        .value("READ_WRITE", HdfFile::READ_WRITE)
        .export_values();
    c.def(nb::new_([](const std::string& Fname, HdfFile::Mode M) {
            return std::make_shared<HdfFile>(Fname, M);
          }),
          "Fname"_a, "M"_a = HdfFile::READ);
    c.def("close", nb::overload_cast<>(&HdfFile::close), doc("close"));
    c.def_static("is_hdf", &HdfFile::is_hdf, "Fname"_a, doc("is_hdf"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&HdfFile::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("resolved_file_name", &HdfFile::resolved_file_name,
                  doc("resolved_file_name"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of hdf_file.i.
    c.def(
        "read_double_1d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<double, 1>(fname);
        },
        "fname"_a);
    c.def(
        "read_double_2d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<double, 2>(fname);
        },
        "fname"_a);
    c.def(
        "read_double_3d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<double, 3>(fname);
        },
        "fname"_a);
    c.def(
        "read_double_4d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<double, 4>(fname);
        },
        "fname"_a);
    c.def(
        "read_int_1d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<int, 1>(fname);
        },
        "fname"_a);
    c.def(
        "read_int_2d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<int, 2>(fname);
        },
        "fname"_a);
    c.def(
        "read_int_3d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<int, 3>(fname);
        },
        "fname"_a);
    c.def(
        "read_int_4d",
        [](const HdfFile& self, const std::string& fname) {
          return self.read_field<int, 4>(fname);
        },
        "fname"_a);
    cxx_python_rules_nb::register_type<HdfFile>();
  }
}

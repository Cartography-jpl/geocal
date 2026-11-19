// Python bindings for mspi_config_file.h (converted from mspi_config_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "mspi_config_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_mspi_config_file(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MspiConfigFile");
    nb::class_<MspiConfigFile> c(m, "MspiConfigFile", doc(), nb::dynamic_attr(),
                                 nb::is_weak_referenceable());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<MspiConfigFile>(Fname);
          }),
          "Fname"_a);
    c.def("add_file", &MspiConfigFile::add_file, "Fname"_a, doc("add_file"));
    c.def("add", &MspiConfigFile::add, "Keyword"_a, "Value"_a, doc("add"));
    c.def("have_key", &MspiConfigFile::have_key, "Key"_a, doc("have_key"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of mspi_config_file.i (value_vector_bool was an opaque
    // return under SWIG, triage #73; it is a list now).
    c.def(
        "value_double",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<double>(Key);
        },
        "Key"_a);
    c.def(
        "value_vector_double",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<std::vector<double>>(Key);
        },
        "Key"_a);
    c.def(
        "value_int",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<int>(Key);
        },
        "Key"_a);
    c.def(
        "value_vector_int",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<std::vector<int>>(Key);
        },
        "Key"_a);
    c.def(
        "value_string",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<std::string>(Key);
        },
        "Key"_a);
    c.def(
        "value_vector_string",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<std::vector<std::string>>(Key);
        },
        "Key"_a);
    c.def(
        "value_bool",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<bool>(Key);
        },
        "Key"_a);
    c.def(
        "value_vector_bool",
        [](const MspiConfigFile& self, const std::string& Key) {
          return self.value<std::vector<bool>>(Key);
        },
        "Key"_a);
    cxx_python_rules_nb::register_type<MspiConfigFile>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MspiConfigTable");
    nb::class_<MspiConfigTable> c(m, "MspiConfigTable", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def(nb::new_(
              [](const MspiConfigFile& Config, const std::string& Table_name) {
                return std::make_shared<MspiConfigTable>(Config, Table_name);
              }),
          "Config"_a, "Table_name"_a);
    c.def_prop_ro("number_row",
                  nb::overload_cast<>(&MspiConfigTable::number_row, nb::const_),
                  doc("number_row"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of mspi_config_file.i.
    c.def(
        "value_double",
        [](const MspiConfigTable& self, int Index, const std::string& Column) {
          return self.value<double>(Index, Column);
        },
        "Index"_a, "Column"_a);
    c.def(
        "value_int",
        [](const MspiConfigTable& self, int Index, const std::string& Column) {
          return self.value<int>(Index, Column);
        },
        "Index"_a, "Column"_a);
    c.def(
        "value_string",
        [](const MspiConfigTable& self, int Index, const std::string& Column) {
          return self.value<std::string>(Index, Column);
        },
        "Index"_a, "Column"_a);
    cxx_python_rules_nb::register_type<MspiConfigTable>();
  }
}

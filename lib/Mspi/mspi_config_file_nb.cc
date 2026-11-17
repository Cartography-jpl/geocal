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
    nb::class_<MspiConfigFile> c(m, "MspiConfigFile", doc());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<MspiConfigFile>(Fname);
          }),
          "Fname"_a);
    c.def("add_file", &MspiConfigFile::add_file, "Fname"_a, doc("add_file"));
    c.def("add", &MspiConfigFile::add, "Keyword"_a, "Value"_a, doc("add"));
    c.def("have_key", &MspiConfigFile::have_key, "Key"_a, doc("have_key"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %extend  {
    //       double value_double(const std::string& Key) const
    //       { return $self->value<double>(Key); }
    //       std::vector<double> value_vector_double(const std::string& Key) const
    //       { return $self->value<std::vector<double> >(Key); }
    //       int value_int(const std::string& Key) const
    //       { return $self->value<int>(Key); }
    //       std::vector<int> value_vector_int(const std::string& Key) const
    //       { return $self->value<std::vector<int> >(Key); }
    //       std::string value_string(const std::string& Key) const
    //       { return $self->value<std::string>(Key); }
    //       std::vector<std::string> value_vector_string(const std::string& Key) const
    //       { return $self->value<std::vector<std::string> >(Key); }
    //       bool value_bool(const std::string& Key) const
    //       { return $self->value<bool>(Key); }
    //       std::vector<bool> value_vector_bool(const std::string& Key) const
    //       { return $self->value<std::vector<bool> >(Key); }
    //     }
    cxx_python_rules_nb::register_type<MspiConfigFile>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MspiConfigTable");
    nb::class_<MspiConfigTable> c(m, "MspiConfigTable", doc());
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
    // HAND CONVERT: %extend  {
    //       double value_double(int Index, const std::string& Column) const
    //       { return $self->value<double>(Index, Column); }
    //       int value_int(int Index, const std::string& Column) const
    //       { return $self->value<int>(Index, Column); }
    //       std::string value_string(int Index, const std::string& Column) const
    //       { return $self->value<std::string>(Index, Column); }
    //     }
    cxx_python_rules_nb::register_type<MspiConfigTable>();
  }
}

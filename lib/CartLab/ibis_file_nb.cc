// Python bindings for ibis_file.h (converted from ibis_file.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ibis_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// HAND CONVERT: %pythoncode(
//   import numpy as np
//   )
void init_ibis_file(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::IbisColumn<unsigned char>");
    nb::class_<IbisColumn<unsigned char>> c(m, "IbisColumn_byte", doc());
    c.def("ibis_file", &IbisColumn<unsigned char>::ibis_file, doc("ibis_file"));
    c.def("data_get", &IbisColumn<unsigned char>::data_get, "i"_a,
          doc("data_get"));
    c.def("data_set", &IbisColumn<unsigned char>::data_set, "i"_a, "V"_a,
          doc("data_set"));
    c.def_prop_ro("column_index",
                  nb::overload_cast<>(&IbisColumn<unsigned char>::column_index,
                                      nb::const_),
                  doc("column_index"));
    c.def_prop_ro(
        "size_byte",
        nb::overload_cast<>(&IbisColumn<unsigned char>::size_byte, nb::const_),
        doc("size_byte"));
    c.def_prop_ro(
        "data_size",
        nb::overload_cast<>(&IbisColumn<unsigned char>::data_size, nb::const_),
        doc("data_size"));
    c.def_rw("update", &IbisColumn<unsigned char>::update);
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, i):
    //     if isinstance(i, slice):
    //        return [self.data_get(j) for j in range(*i.indices(self.data_size)) ]
    //     else:
    //        return self.data_get(i)
    //
    //   def __setitem__(self, i, v):
    //     self.update = True
    //     if isinstance(i, slice):
    //       for j,k in enumerate(range(*i.indices(self.data_size))):
    //          self.data_set(k, v[j])
    //     else:
    //       self.data_set(i,v)
    //
    cxx_python_rules_nb::register_type<IbisColumn<unsigned char>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IbisColumn<short int>");
    nb::class_<IbisColumn<short int>> c(m, "IbisColumn_half", doc());
    c.def("ibis_file", &IbisColumn<short int>::ibis_file, doc("ibis_file"));
    c.def("data_get", &IbisColumn<short int>::data_get, "i"_a, doc("data_get"));
    c.def("data_set", &IbisColumn<short int>::data_set, "i"_a, "V"_a,
          doc("data_set"));
    c.def_prop_ro(
        "column_index",
        nb::overload_cast<>(&IbisColumn<short int>::column_index, nb::const_),
        doc("column_index"));
    c.def_prop_ro(
        "size_byte",
        nb::overload_cast<>(&IbisColumn<short int>::size_byte, nb::const_),
        doc("size_byte"));
    c.def_prop_ro(
        "data_size",
        nb::overload_cast<>(&IbisColumn<short int>::data_size, nb::const_),
        doc("data_size"));
    c.def_rw("update", &IbisColumn<short int>::update);
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, i):
    //     if isinstance(i, slice):
    //        return [self.data_get(j) for j in range(*i.indices(self.data_size)) ]
    //     else:
    //        return self.data_get(i)
    //
    //   def __setitem__(self, i, v):
    //     self.update = True
    //     if isinstance(i, slice):
    //       for j,k in enumerate(range(*i.indices(self.data_size))):
    //          self.data_set(k, v[j])
    //     else:
    //       self.data_set(i,v)
    //
    cxx_python_rules_nb::register_type<IbisColumn<short int>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IbisColumn<int>");
    nb::class_<IbisColumn<int>> c(m, "IbisColumn_full", doc());
    c.def("ibis_file", &IbisColumn<int>::ibis_file, doc("ibis_file"));
    c.def("data_get", &IbisColumn<int>::data_get, "i"_a, doc("data_get"));
    c.def("data_set", &IbisColumn<int>::data_set, "i"_a, "V"_a,
          doc("data_set"));
    c.def_prop_ro(
        "column_index",
        nb::overload_cast<>(&IbisColumn<int>::column_index, nb::const_),
        doc("column_index"));
    c.def_prop_ro("size_byte",
                  nb::overload_cast<>(&IbisColumn<int>::size_byte, nb::const_),
                  doc("size_byte"));
    c.def_prop_ro("data_size",
                  nb::overload_cast<>(&IbisColumn<int>::data_size, nb::const_),
                  doc("data_size"));
    c.def_rw("update", &IbisColumn<int>::update);
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, i):
    //     if isinstance(i, slice):
    //        return [self.data_get(j) for j in range(*i.indices(self.data_size)) ]
    //     else:
    //        return self.data_get(i)
    //
    //   def __setitem__(self, i, v):
    //     self.update = True
    //     if isinstance(i, slice):
    //       for j,k in enumerate(range(*i.indices(self.data_size))):
    //          self.data_set(k, v[j])
    //     else:
    //       self.data_set(i,v)
    //
    cxx_python_rules_nb::register_type<IbisColumn<int>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IbisColumn<float>");
    nb::class_<IbisColumn<float>> c(m, "IbisColumn_float", doc());
    c.def("ibis_file", &IbisColumn<float>::ibis_file, doc("ibis_file"));
    c.def("data_get", &IbisColumn<float>::data_get, "i"_a, doc("data_get"));
    c.def("data_set", &IbisColumn<float>::data_set, "i"_a, "V"_a,
          doc("data_set"));
    c.def_prop_ro(
        "column_index",
        nb::overload_cast<>(&IbisColumn<float>::column_index, nb::const_),
        doc("column_index"));
    c.def_prop_ro(
        "size_byte",
        nb::overload_cast<>(&IbisColumn<float>::size_byte, nb::const_),
        doc("size_byte"));
    c.def_prop_ro(
        "data_size",
        nb::overload_cast<>(&IbisColumn<float>::data_size, nb::const_),
        doc("data_size"));
    c.def_rw("update", &IbisColumn<float>::update);
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, i):
    //     if isinstance(i, slice):
    //        return [self.data_get(j) for j in range(*i.indices(self.data_size)) ]
    //     else:
    //        return self.data_get(i)
    //
    //   def __setitem__(self, i, v):
    //     self.update = True
    //     if isinstance(i, slice):
    //       for j,k in enumerate(range(*i.indices(self.data_size))):
    //          self.data_set(k, v[j])
    //     else:
    //       self.data_set(i,v)
    //
    cxx_python_rules_nb::register_type<IbisColumn<float>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IbisColumn<double>");
    nb::class_<IbisColumn<double>> c(m, "IbisColumn_double", doc());
    c.def("ibis_file", &IbisColumn<double>::ibis_file, doc("ibis_file"));
    c.def("data_get", &IbisColumn<double>::data_get, "i"_a, doc("data_get"));
    c.def("data_set", &IbisColumn<double>::data_set, "i"_a, "V"_a,
          doc("data_set"));
    c.def_prop_ro(
        "column_index",
        nb::overload_cast<>(&IbisColumn<double>::column_index, nb::const_),
        doc("column_index"));
    c.def_prop_ro(
        "size_byte",
        nb::overload_cast<>(&IbisColumn<double>::size_byte, nb::const_),
        doc("size_byte"));
    c.def_prop_ro(
        "data_size",
        nb::overload_cast<>(&IbisColumn<double>::data_size, nb::const_),
        doc("data_size"));
    c.def_rw("update", &IbisColumn<double>::update);
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, i):
    //     if isinstance(i, slice):
    //        return [self.data_get(j) for j in range(*i.indices(self.data_size)) ]
    //     else:
    //        return self.data_get(i)
    //
    //   def __setitem__(self, i, v):
    //     self.update = True
    //     if isinstance(i, slice):
    //       for j,k in enumerate(range(*i.indices(self.data_size))):
    //          self.data_set(k, v[j])
    //     else:
    //       self.data_set(i,v)
    //
    cxx_python_rules_nb::register_type<IbisColumn<double>>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::IbisColumn<std::string>");
    nb::class_<IbisColumn<std::string>> c(m, "IbisColumn_string", doc());
    c.def("ibis_file", &IbisColumn<std::string>::ibis_file, doc("ibis_file"));
    c.def("data_get", &IbisColumn<std::string>::data_get, "i"_a,
          doc("data_get"));
    c.def("data_set", &IbisColumn<std::string>::data_set, "i"_a, "V"_a,
          doc("data_set"));
    c.def_prop_ro(
        "column_index",
        nb::overload_cast<>(&IbisColumn<std::string>::column_index, nb::const_),
        doc("column_index"));
    c.def_prop_ro(
        "size_byte",
        nb::overload_cast<>(&IbisColumn<std::string>::size_byte, nb::const_),
        doc("size_byte"));
    c.def_prop_ro(
        "data_size",
        nb::overload_cast<>(&IbisColumn<std::string>::data_size, nb::const_),
        doc("data_size"));
    c.def_rw("update", &IbisColumn<std::string>::update);
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, i):
    //     if isinstance(i, slice):
    //        return [self.data_get(j) for j in range(*i.indices(self.data_size)) ]
    //     else:
    //        return self.data_get(i)
    //
    //   def __setitem__(self, i, v):
    //     self.update = True
    //     if isinstance(i, slice):
    //       for j,k in enumerate(range(*i.indices(self.data_size))):
    //          self.data_set(k, v[j])
    //     else:
    //       self.data_set(i,v)
    //
    cxx_python_rules_nb::register_type<IbisColumn<std::string>>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::IbisFile");
    nb::class_<IbisFile> c(m, "IbisFile", doc());
    nb::enum_<IbisFile::access_type>(c, "access_type", nb::is_arithmetic())
        .value("READ", IbisFile::READ)
        .value("WRITE", IbisFile::WRITE)
        .value("UPDATE", IbisFile::UPDATE)
        .export_values();
    nb::enum_<IbisFile::data_type>(c, "data_type", nb::is_arithmetic())
        .value("VICAR_BYTE", IbisFile::VICAR_BYTE)
        .value("VICAR_HALF", IbisFile::VICAR_HALF)
        .value("VICAR_FULL", IbisFile::VICAR_FULL)
        .value("VICAR_FLOAT", IbisFile::VICAR_FLOAT)
        .value("VICAR_DOUBLE", IbisFile::VICAR_DOUBLE)
        .value("VICAR_ASCII", IbisFile::VICAR_ASCII)
        .export_values();
    c.def(nb::new_([](const std::string& Fname, int Number_row,
                      const std::vector<std::string>& Format,
                      const std::string& Organization) {
            return std::make_shared<IbisFile>(Fname, Number_row, Format,
                                              Organization);
          }),
          "Fname"_a, "Number_row"_a, "Format"_a, "Organization"_a = "COLUMN");
    c.def(nb::new_([](const std::string& Fname, IbisFile::access_type Access) {
            return std::make_shared<IbisFile>(Fname, Access);
          }),
          "Fname"_a, "Access"_a = IbisFile::READ);
    c.def("close", &IbisFile::close, doc("close"));
    c.def("column_data_type",
          nb::overload_cast<int>(&IbisFile::column_data_type, nb::const_),
          "I"_a, doc("column_data_type"));
    c.def("set_column_type", &IbisFile::set_column_type, "I"_a, "Dt"_a,
          doc("set_column_type"));
    c.def("mark_updated", nb::overload_cast<>(&IbisFile::mark_updated),
          doc("mark_updated"));
    c.def("mark_updated", nb::overload_cast<int>(&IbisFile::mark_updated),
          "I"_a, doc("mark_updated"));
    c.def("flush", &IbisFile::flush, doc("flush"));
    c.def_prop_ro("access", nb::overload_cast<>(&IbisFile::access, nb::const_),
                  doc("access"));
    c.def_prop_ro("file_name",
                  nb::overload_cast<>(&IbisFile::file_name, nb::const_),
                  doc("file_name"));
    c.def_prop_ro("ibis_fh",
                  nb::overload_cast<>(&IbisFile::ibis_fh, nb::const_),
                  doc("ibis_fh"));
    c.def_prop_ro("number_row",
                  nb::overload_cast<>(&IbisFile::number_row, nb::const_),
                  doc("number_row"));
    c.def_prop_ro("number_col",
                  nb::overload_cast<>(&IbisFile::number_col, nb::const_),
                  doc("number_col"));
    c.def_prop_ro("unit", nb::overload_cast<>(&IbisFile::unit, nb::const_),
                  doc("unit"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %extend  {
    //
    //
    //
    //
    //
    //
    //       IbisColumn<unsigned char>& column_byte(int I)
    //       { return $self->column<VicarByte>(I); }
    //       IbisColumn<short int>& column_half(int I)
    //       { return $self->column<VicarHalf>(I); }
    //       IbisColumn<int>& column_full(int I)
    //       { return $self->column<VicarFull>(I); }
    //       IbisColumn<float>& column_float(int I)
    //       { return $self->column<VicarFloat>(I); }
    //       IbisColumn<double>& column_double(int I)
    //       { return $self->column<VicarDouble>(I); }
    //       IbisColumn<std::string>& column_string(int I)
    //       { return $self->column<std::string>(I); }
    //     }
    cxx_python_rules_nb::register_type<IbisFile>();
  }
}

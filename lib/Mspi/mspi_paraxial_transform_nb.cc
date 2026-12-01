// Python bindings for mspi_paraxial_transform.h (converted from mspi_paraxial_transform.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "mspi_paraxial_transform.h"
#include "mspi_config_file.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_mspi_paraxial_transform(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MspiParaxialTransform");
    nb::class_<MspiParaxialTransform> c(m, "MspiParaxialTransform", doc(),
                                        nb::dynamic_attr(),
                                        nb::is_weak_referenceable());
    c.def(nb::new_([](const std::string& Fname) {
            return std::make_shared<MspiParaxialTransform>(Fname);
          }),
          "Fname"_a);
    c.def(nb::new_([](const MspiConfigFile& Config, const std::string& Fname) {
            return std::make_shared<MspiParaxialTransform>(Config, Fname);
          }),
          "Config"_a, "Fname"_a);
    c.def(
        "paraxial_to_real",
        [](MspiParaxialTransform& self, int Row_number, double Paraxial_x,
           double Paraxial_y) {
          double out0{};
          double out1{};
          self.paraxial_to_real(Row_number, Paraxial_x, Paraxial_y, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Row_number"_a, "Paraxial_x"_a, "Paraxial_y"_a,
        doc("paraxial_to_real"));
    c.def(
        "paraxial_to_real",
        [](const MspiParaxialTransform& self, int Row_number,
           const AutoDerivative<double>& Paraxial_x,
           const AutoDerivative<double>& Paraxial_y) {
          AutoDerivative<double> out0{};
          AutoDerivative<double> out1{};
          self.paraxial_to_real(Row_number, Paraxial_x, Paraxial_y, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Row_number"_a, "Paraxial_x"_a, "Paraxial_y"_a,
        doc("paraxial_to_real"));
    c.def(
        "real_to_paraxial",
        [](MspiParaxialTransform& self, int Row_number, double Real_x,
           double Real_y) {
          double out0{};
          double out1{};
          self.real_to_paraxial(Row_number, Real_x, Real_y, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Row_number"_a, "Real_x"_a, "Real_y"_a, doc("real_to_paraxial"));
    c.def(
        "real_to_paraxial",
        [](const MspiParaxialTransform& self, int Row_number,
           const AutoDerivative<double>& Real_x,
           const AutoDerivative<double>& Real_y) {
          AutoDerivative<double> out0{};
          AutoDerivative<double> out1{};
          self.real_to_paraxial(Row_number, Real_x, Real_y, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Row_number"_a, "Real_x"_a, "Real_y"_a, doc("real_to_paraxial"));
    c.def("has_row", &MspiParaxialTransform::has_row, "Row_number"_a,
          doc("has_row"));
    c.def_prop_rw(
        "file_name",
        nb::overload_cast<>(&MspiParaxialTransform::file_name, nb::const_),
        [](MspiParaxialTransform& self, const std::string& v) {
          self.file_name(v);
        },
        doc("file_name"));
    c.def_prop_ro("a",
                  nb::overload_cast<>(&MspiParaxialTransform::a, nb::const_),
                  doc("a"));
    c.def_prop_ro("b",
                  nb::overload_cast<>(&MspiParaxialTransform::b, nb::const_),
                  doc("b"));
    c.def_prop_ro("c",
                  nb::overload_cast<>(&MspiParaxialTransform::c, nb::const_),
                  doc("c"));
    c.def_prop_ro("d",
                  nb::overload_cast<>(&MspiParaxialTransform::d, nb::const_),
                  doc("d"));
    c.def_prop_ro("y0",
                  nb::overload_cast<>(&MspiParaxialTransform::y0, nb::const_),
                  doc("y0"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<MspiParaxialTransform>();
  }
}

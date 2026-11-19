// Python bindings for vicar_argument.h (converted from vicar_argument.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "vicar_argument.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_vicar_argument(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarArgument");
    nb::class_<VicarArgument> c(m, "VicarArgument", doc(), nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    // SWIG's argcargv.i: one python list of strings for argc and argv.
    c.def(nb::new_([](const std::vector<std::string>& Argv,
                      bool copy_primary_input_label) {
            std::vector<char*> argv;
            argv.reserve(Argv.size() + 1);
            for(const auto& a : Argv)
              argv.push_back(const_cast<char*>(a.c_str()));
            argv.push_back(nullptr);
            return std::make_shared<VicarArgument>(
                static_cast<int>(Argv.size()), argv.data(),
                copy_primary_input_label);
          }),
          "Argv"_a, "copy_primary_input_label"_a = false);
    c.def("write_out",
          nb::overload_cast<const std::string&, int>(&VicarArgument::write_out),
          "Keyword"_a, "Val"_a, doc("write_out"));
    c.def("write_out",
          nb::overload_cast<const std::string&, double>(
              &VicarArgument::write_out),
          "Keyword"_a, "Val"_a, doc("write_out"));
    c.def("write_out",
          nb::overload_cast<const std::string&, const std::string&, int>(
              &VicarArgument::write_out),
          "Keyword"_a, "Val"_a, "Max_lin"_a = 250, doc("write_out"));
    cxx_python_rules_nb::printable(c);
    // The %extend of vicar_argument.i; its %pythoncode (__getitem__,
    // __setitem__) is in python/geocal/binding_extension.py.
    c.def(
        "type_string",
        [](VicarArgument& self, const std::string& Keyword) {
          std::string type("b");
          int count = 0;
          self.type(Keyword, type, count);
          return type;
        },
        "Keyword"_a);
    c.def(
        "type_count",
        [](VicarArgument& self, const std::string& Keyword) {
          std::string type("b");
          int count = 0;
          self.type(Keyword, type, count);
          return count;
        },
        "Keyword"_a);
    c.def(
        "arg_str",
        [](VicarArgument& self, const std::string& Keyword) {
          return self.arg<std::vector<std::string>>(Keyword);
        },
        "Keyword"_a);
    c.def(
        "arg_int",
        [](VicarArgument& self, const std::string& Keyword) {
          return self.arg<std::vector<int>>(Keyword);
        },
        "Keyword"_a);
    c.def(
        "arg_real",
        [](VicarArgument& self, const std::string& Keyword) {
          return self.arg<std::vector<double>>(Keyword);
        },
        "Keyword"_a);
    cxx_python_rules_nb::register_type<VicarArgument>();
  }
}

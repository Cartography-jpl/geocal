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
    nb::class_<VicarArgument> c(m, "VicarArgument", doc());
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
    // HAND CONVERT: %extend  {
    //       std::string type_string(const std::string& Keyword)
    //       { std::string res1("b"); int res2;
    //         $self->type(Keyword, res1, res2);
    //         return res1;
    //       }
    //       int type_count(const std::string& Keyword)
    //       { std::string res1("b"); int res2;
    //         $self->type(Keyword, res1, res2);
    //         return res2;
    //       }
    //
    //        std::vector<std::string> arg_str(const std::string& Keyword)
    //        { return $self->arg<std::vector<std::string> >(Keyword); }
    //        std::vector<int> arg_int(const std::string& Keyword)
    //        { return $self->arg<std::vector<int> >(Keyword); }
    //        std::vector<double> arg_real(const std::string& Keyword)
    //        { return $self->arg<std::vector<double> >(Keyword); }
    //     }
    // HAND CONVERT: %pythoncode
    //   def __getitem__(self, key):
    //     k = str(key).upper()
    //     t = self.type_string(k)
    //     if(t == "STRING"):
    //       r = self.arg_str(k)
    //     elif(t == "REAL"):
    //       r = self.arg_real(k)
    //     elif(t == "INT"):
    //       r = self.arg_int(k)
    //     if(self.type_count(k) == 1):
    //       r = r[0]
    //     return r
    //
    //   def __setitem__(self, key, val):
    //     k = str(key).upper()
    //     t = self.type_string(k)
    //     if(t == "STRING"):
    //       self.write_out(k, str(val))
    //     elif(t == "REAL"):
    //       self.write_out(k, float(val))
    //     elif(t == "INT"):
    //       self.write_out(k, int(val))
    //
    //
    cxx_python_rules_nb::register_type<VicarArgument>();
  }
}

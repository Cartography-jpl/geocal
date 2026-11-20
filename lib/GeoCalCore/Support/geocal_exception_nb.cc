// Python bindings for geocal_exception.h (converted from geocal_exception.i by
// cxx_python_rules/nanobind/i_to_nanobind.py). A C++ Exception thrown to
// python becomes a RuntimeError (TypeError for GeoCal::TypeError), with a
// copy of the C++ object as its cpp_exception attribute
// (cxx_python_rules_nb::register_exceptions, in geocal_nb_module.cc).
#include "geocal_nb_opaque.h"
#include "geocal_exception.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_exception(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Exception");
    // Not "Exception", which "from geocal import *" would put in place of
    // the python builtin (review pass 2, 3.12).
    nb::class_<Exception> c(m, "GeoCalException", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
    c.def(nb::new_([](const std::string& W) {
            return std::make_shared<Exception>(W);
          }),
          "W"_a);
    c.def("what", &Exception::what, doc("what"));
    c.def("stacktrace", &Exception::stacktrace, doc("stacktrace"));
    c.def_static("capture_stacktrace",
                 nb::overload_cast<bool>(&Exception::capture_stacktrace), "V"_a,
                 doc("capture_stacktrace"));
    c.def_static("capture_stacktrace",
                 nb::overload_cast<>(&Exception::capture_stacktrace),
                 doc("capture_stacktrace"));
    // std::source_location isn't bound; give its parts.
    c.def("source_file", [](const Exception& self) {
      return std::string(self.source_location().file_name());
    });
    c.def("source_line", [](const Exception& self) {
      return static_cast<int>(self.source_location().line());
    });
    c.def("source_function", [](const Exception& self) {
      return std::string(self.source_location().function_name());
    });
    cxx_python_rules_nb::printable(c);
    // Picklable, so a library error can come back from a multiprocessing
    // worker (Phase 10 finding 12).
    cxx_python_rules_nb::exception_pickle(c);
    cxx_python_rules_nb::register_type<Exception>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ConvergenceFailure");
    nb::class_<ConvergenceFailure, Exception> c(m, "ConvergenceFailure", doc());
    c.def(nb::new_([](const std::string& W) {
            return std::make_shared<ConvergenceFailure>(W);
          }),
          "W"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<ConvergenceFailure>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::NoCoverage");
    nb::class_<NoCoverage, Exception> c(m, "NoCoverage", doc());
    c.def(nb::new_([](const std::string& W) {
            return std::make_shared<NoCoverage>(W);
          }),
          "W"_a = "");
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<NoCoverage>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MetadataMissing");
    nb::class_<MetadataMissing, Exception> c(m, "MetadataMissing", doc());
    c.def(nb::new_([](const std::string& W) {
            return std::make_shared<MetadataMissing>(W);
          }),
          "W"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<MetadataMissing>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarException");
    nb::class_<VicarException, Exception> c(m, "VicarException", doc());
    c.def(nb::new_([](int status, const std::string& W) {
            return std::make_shared<VicarException>(status, W);
          }),
          "status"_a, "W"_a = "");
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<VicarException>();
  }
}

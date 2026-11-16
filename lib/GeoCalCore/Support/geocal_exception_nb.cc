// Python bindings for geocal_exception.h (converted from geocal_exception.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_exception.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_exception(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Exception");
    nb::class_<Exception> c(m, "Exception", doc());
    c.def(nb::new_([](const std::string & W) { return std::make_shared<Exception>(W); }), "W"_a);
    c.def("what", &Exception::what, doc("what"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<Exception>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::ConvergenceFailure");
    nb::class_<ConvergenceFailure, Exception> c(m, "ConvergenceFailure", doc());
    c.def(nb::new_([](const std::string & W) { return std::make_shared<ConvergenceFailure>(W); }), "W"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<ConvergenceFailure>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::NoCoverage");
    nb::class_<NoCoverage, Exception> c(m, "NoCoverage", doc());
    c.def(nb::new_([](const std::string & W) { return std::make_shared<NoCoverage>(W); }), "W"_a = "");
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<NoCoverage>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MetadataMissing");
    nb::class_<MetadataMissing, Exception> c(m, "MetadataMissing", doc());
    c.def(nb::new_([](const std::string & W) { return std::make_shared<MetadataMissing>(W); }), "W"_a);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<MetadataMissing>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::VicarException");
    nb::class_<VicarException, Exception> c(m, "VicarException", doc());
    c.def(nb::new_([](int status, const std::string & W) { return std::make_shared<VicarException>(status, W); }), "status"_a, "W"_a = "");
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<VicarException>();
  }
}

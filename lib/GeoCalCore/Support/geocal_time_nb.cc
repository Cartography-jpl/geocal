// Python bindings for geocal_time.h (converted from geocal_time.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include <nanobind/operators.h>
#include <functional>
#include "geocal_time.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// geocal_time.i's %pythoncode (_new_time, _new_time_with_derivative) isn't
// needed: nothing uses them (Time pickles as a Boost archive).
// Not converted, not needed: an OUTPUT typemap (the converter returns OUTPUT arguments) (4x)
void init_geocal_time(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Time");
    nb::class_<Time> c(m, "Time", doc(), nb::dynamic_attr(),
                       nb::is_weak_referenceable());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<Time>(); }));
    c.def_static("time_et", &Time::time_et, "et"_a, doc("time_et"));
    c.def_static("time_pgs", nb::overload_cast<double>(&Time::time_pgs),
                 "pgs"_a, doc("time_pgs"));
    c.def_static("time_j2000", &Time::time_j2000, "j2000"_a, doc("time_j2000"));
    c.def_static("time_gps", nb::overload_cast<double>(&Time::time_gps),
                 "gps"_a, doc("time_gps"));
    c.def_static("time_gps", nb::overload_cast<int, double>(&Time::time_gps),
                 "week"_a, "week_offset"_a, doc("time_gps"));
    c.def_static("time_unix", nb::overload_cast<double>(&Time::time_unix),
                 "unix_time"_a, doc("time_unix"));
    c.def_static("time_acs", &Time::time_acs, "acs"_a, doc("time_acs"));
    c.def_static("time_sclk", &Time::time_sclk, "Sclk"_a, "Spacecraft_name"_a,
                 doc("time_sclk"));
    c.def("sclk", &Time::sclk, "Spacecraft_name"_a, doc("sclk"));
    c.def_static("parse_time", &Time::parse_time, "Time_string"_a,
                 doc("parse_time"));
    c.def_prop_ro("acs", nb::overload_cast<>(&Time::acs, nb::const_),
                  doc("acs"));
    c.def_prop_ro("pgs", nb::overload_cast<>(&Time::pgs, nb::const_),
                  doc("pgs"));
    c.def_prop_ro("gps", nb::overload_cast<>(&Time::gps, nb::const_),
                  doc("gps"));
    c.def_prop_ro("gps_week", nb::overload_cast<>(&Time::gps_week, nb::const_),
                  doc("gps_week"));
    c.def_prop_ro("gps_week_offset",
                  nb::overload_cast<>(&Time::gps_week_offset, nb::const_),
                  doc("gps_week_offset"));
    c.def_prop_ro("j2000", nb::overload_cast<>(&Time::j2000, nb::const_),
                  doc("j2000"));
    c.def_prop_ro("et", nb::overload_cast<>(&Time::et, nb::const_), doc("et"));
    c.def_ro_static("min_valid_time", &Time::min_valid_time);
    c.def_ro_static("max_valid_time", &Time::max_valid_time);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of geocal_time.i (by hand).
    c.def(nb::self < nb::self);
    c.def(nb::self <= nb::self);
    c.def(nb::self > nb::self);
    c.def(nb::self >= nb::self);
    c.def(
        "__eq__",
        [](const Time& A, const Time& B) { return !(A < B || A > B); },
        nb::is_operator());
    c.def(
        "__ne__", [](const Time& A, const Time& B) { return A < B || A > B; },
        nb::is_operator());
    c.def("__hash__",
          [](const Time& A) { return std::hash<double>{}(A.pgs()); });
    c.def(
        "__add__", [](const Time& A, double T) { return A + T; },
        nb::is_operator());
    c.def(
        "__radd__", [](const Time& A, double T) { return A + T; },
        nb::is_operator());
    c.def(
        "__sub__", [](const Time& A, const Time& B) { return A - B; },
        nb::is_operator());
    c.def(
        "__sub__", [](const Time& A, double T) { return A - T; },
        nb::is_operator());
    c.def("unix_time", &Time::unix_time_double);
    cxx_python_rules_nb::register_type<Time>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TimeWithDerivative");
    nb::class_<TimeWithDerivative> c(m, "TimeWithDerivative", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    cxx_python_rules_nb::unhashable(c);
    c.def(nb::new_([]() { return std::make_shared<TimeWithDerivative>(); }));
    c.def(nb::new_([](const Time& T) {
            return std::make_shared<TimeWithDerivative>(T);
          }),
          "T"_a);
    c.def_static("time_pgs",
                 nb::overload_cast<const AutoDerivative<double>&>(
                     &TimeWithDerivative::time_pgs),
                 "pgs"_a, doc("time_pgs"));
    c.def_static("time_j2000", &TimeWithDerivative::time_j2000, "j2000"_a,
                 doc("time_j2000"));
    c.def_static("time_gps",
                 nb::overload_cast<const AutoDerivative<double>&>(
                     &TimeWithDerivative::time_gps),
                 "gps"_a, doc("time_gps"));
    c.def_static("time_gps",
                 nb::overload_cast<int, const AutoDerivative<double>&>(
                     &TimeWithDerivative::time_gps),
                 "week"_a, "week_offset"_a, doc("time_gps"));
    c.def_prop_ro("pgs",
                  nb::overload_cast<>(&TimeWithDerivative::pgs, nb::const_),
                  doc("pgs"));
    c.def_prop_ro("gps",
                  nb::overload_cast<>(&TimeWithDerivative::gps, nb::const_),
                  doc("gps"));
    c.def_prop_ro(
        "gps_week",
        nb::overload_cast<>(&TimeWithDerivative::gps_week, nb::const_),
        doc("gps_week"));
    c.def_prop_ro(
        "gps_week_offset",
        nb::overload_cast<>(&TimeWithDerivative::gps_week_offset, nb::const_),
        doc("gps_week_offset"));
    c.def_prop_ro("j2000",
                  nb::overload_cast<>(&TimeWithDerivative::j2000, nb::const_),
                  doc("j2000"));
    c.def_prop_ro("value",
                  nb::overload_cast<>(&TimeWithDerivative::value, nb::const_),
                  doc("value"));
    c.def_prop_ro(
        "gradient",
        nb::overload_cast<>(&TimeWithDerivative::gradient, nb::const_),
        doc("gradient"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // The %extend of geocal_time.i (by hand). SWIG had python 2's __cmp__
    // and no "+ float" (triage #70): rich comparisons, and a float is an
    // AutoDerivative with no gradient.
    using TWD = TimeWithDerivative;
    using AD = AutoDerivative<double>;
    c.def(nb::self < nb::self);
    c.def(nb::self > nb::self);
    c.def(
        "__le__", [](const TWD& A, const TWD& B) { return !(B < A); },
        nb::is_operator());
    c.def(
        "__ge__", [](const TWD& A, const TWD& B) { return !(A < B); },
        nb::is_operator());
    c.def(
        "__eq__",
        [](const TWD& A, const TWD& B) { return !(A < B) && !(B < A); },
        nb::is_operator());
    c.def(
        "__ne__", [](const TWD& A, const TWD& B) { return A < B || B < A; },
        nb::is_operator());
    c.def(
        "__add__", [](const TWD& A, const AD& T) { return A + T; },
        nb::is_operator());
    c.def(
        "__add__", [](const TWD& A, double T) { return A + AD(T); },
        nb::is_operator());
    c.def(
        "__radd__", [](const TWD& A, const AD& T) { return A + T; },
        nb::is_operator());
    c.def(
        "__radd__", [](const TWD& A, double T) { return A + AD(T); },
        nb::is_operator());
    c.def(
        "__sub__", [](const TWD& A, const TWD& B) { return A - B; },
        nb::is_operator());
    c.def(
        "__sub__", [](const TWD& A, const AD& T) { return A - T; },
        nb::is_operator());
    c.def(
        "__sub__", [](const TWD& A, double T) { return A - AD(T); },
        nb::is_operator());
    cxx_python_rules_nb::register_type<TimeWithDerivative>();
  }
}

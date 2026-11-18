// Python bindings for orbit_piecewise_correction.h (converted from orbit_piecewise_correction.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_piecewise_correction.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_orbit_piecewise_correction(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::OrbitPiecewiseCorrection");
    nb::class_<OrbitPiecewiseCorrection, OrbitCorrection> c(
        m, "OrbitPiecewiseCorrection", doc());
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb_uncorr,
                      const std::shared_ptr<PiecewiseLinear>& E_corr,
                      const std::shared_ptr<PiecewiseLinear>& N_corr,
                      const std::shared_ptr<PiecewiseLinear>& U_corr) {
            return std::make_shared<OrbitPiecewiseCorrection>(
                Orb_uncorr, E_corr, N_corr, U_corr);
          }),
          "Orb_uncorr"_a, "E_corr"_a, "N_corr"_a, "U_corr"_a);
    c.def("pcorr_with_derivative",
          &OrbitPiecewiseCorrection::pcorr_with_derivative, "Tm"_a,
          "Pos_uncorr"_a, doc("pcorr_with_derivative"));
    c.def("pcorr", &OrbitPiecewiseCorrection::pcorr, "Tm"_a, "Pos_uncorr"_a,
          doc("pcorr"));
    c.def("acorr_with_derivative",
          &OrbitPiecewiseCorrection::acorr_with_derivative, "T"_a,
          doc("acorr_with_derivative"));
    c.def("acorr", &OrbitPiecewiseCorrection::acorr, "T"_a, doc("acorr"));
    c.def_prop_ro(
        "e_corr",
        nb::overload_cast<>(&OrbitPiecewiseCorrection::e_corr, nb::const_),
        doc("e_corr"));
    c.def_prop_ro(
        "n_corr",
        nb::overload_cast<>(&OrbitPiecewiseCorrection::n_corr, nb::const_),
        doc("n_corr"));
    c.def_prop_ro(
        "u_corr",
        nb::overload_cast<>(&OrbitPiecewiseCorrection::u_corr, nb::const_),
        doc("u_corr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitPiecewiseCorrection>();
  }
}

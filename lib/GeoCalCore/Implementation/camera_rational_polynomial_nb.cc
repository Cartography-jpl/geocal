// Python bindings for geocal_time.h, camera_rational_polynomial.h (converted from camera_rational_polynomial.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "camera_rational_polynomial.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_camera_rational_polynomial(nb::module_& m)
{
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::CameraRationalPolyomial");
    nb::class_<CameraRationalPolyomial, QuaternionCamera> c(
        m, "CameraRationalPolyomial", doc());
    c.def(nb::new_([](int Nu, int Nv, double Xi, double U0, double V0,
                      const boost::math::quaternion<double>& Pld_q_c,
                      const blitz::Array<double, 2>& Kappa,
                      const blitz::Array<double, 2>& Kappa_inverse) {
            return std::make_shared<CameraRationalPolyomial>(
                Nu, Nv, Xi, U0, V0, Pld_q_c, Kappa, Kappa_inverse);
          }),
          "Nu"_a, "Nv"_a, "Xi"_a, "U0"_a, "V0"_a, "Pld_q_c"_a, "Kappa"_a,
          "Kappa_inverse"_a);
    c.def("apply_rational", &CameraRationalPolyomial::apply_rational, "X"_a,
          "Coeff"_a, doc("apply_rational"));
    c.def("construct_chi_matrix",
          &CameraRationalPolyomial::construct_chi_matrix, "X"_a, "ord"_a,
          doc("construct_chi_matrix"));
    c.def_prop_ro(
        "kappa",
        nb::overload_cast<>(&CameraRationalPolyomial::kappa, nb::const_),
        doc("kappa"));
    c.def_prop_ro("kappa_inverse",
                  nb::overload_cast<>(&CameraRationalPolyomial::kappa_inverse,
                                      nb::const_),
                  doc("kappa_inverse"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CameraRationalPolyomial>();
  }
}

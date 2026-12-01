// Python bindings for rational_fit.h.
#include "geocal_nb_opaque.h"
#include "rational_fit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rational_fit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::FitConditioning");
    nb::class_<FitConditioning> c(m, "FitConditioning", doc(),
                                  nb::dynamic_attr(),
                                  nb::is_weak_referenceable());
    c.def(nb::new_([](const blitz::Array<double, 2>& Jac,
                      int Number_denominator, double Image_scale,
                      double Lambda, double Tolerance_pixel) {
            return std::make_shared<FitConditioning>(
                Jac, Number_denominator, Image_scale, Lambda, Tolerance_pixel);
          }),
          "Jac"_a, "Number_denominator"_a, "Image_scale"_a, "Lambda"_a = 0.0,
          "Tolerance_pixel"_a = RationalFit::tolerance_pixel);
    c.def_prop_ro("singular_value_pixel",
                  &FitConditioning::singular_value_pixel,
                  doc("singular_value_pixel"));
    c.def_prop_ro("number_flat", &FitConditioning::number_flat,
                  doc("number_flat"));
    c.def_prop_ro("number_flat_denominator",
                  &FitConditioning::number_flat_denominator,
                  doc("number_flat_denominator"));
    c.def_prop_ro("smallest_pixel", &FitConditioning::smallest_pixel,
                  doc("smallest_pixel"));
    c.def_prop_ro("condition_number", &FitConditioning::condition_number,
                  doc("condition_number"));
    c.def_prop_ro("tolerance_pixel", &FitConditioning::tolerance_pixel,
                  doc("tolerance_pixel"));
    c.def_prop_ro("ridge_lambda", &FitConditioning::ridge_lambda,
                  doc("ridge_lambda"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<FitConditioning>();
  }
  m.def(
      "rational_fit_lambda_start",
      [](double Image_scale, double Tolerance_pixel) {
        return RationalFit::lambda_start(Image_scale, Tolerance_pixel);
      },
      "Image_scale"_a, "Tolerance_pixel"_a = RationalFit::tolerance_pixel,
      "The starting lambda of the regularized rational polynomial fit, "
      "Tolerance_pixel / Image_scale (see FitConditioning).");
}

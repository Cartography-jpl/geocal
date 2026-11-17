// Python bindings for geocal_fftw.h (converted from geocal_fftw.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_fftw.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_fftw(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Fftw2dForward");
    nb::class_<Fftw2dForward> c(m, "Fftw2dForward", doc(), nb::dynamic_attr());
    c.def(nb::new_([](int Nrow, int Ncol) {
            return std::make_shared<Fftw2dForward>(Nrow, Ncol);
          }),
          "Nrow"_a, "Ncol"_a);
    c.def("run_fft", &Fftw2dForward::run_fft, doc("run_fft"));
    c.def_rw("data_in", &Fftw2dForward::data_in);
    c.def_rw("data_out", &Fftw2dForward::data_out);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<Fftw2dForward>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Fftw2dBackward");
    nb::class_<Fftw2dBackward> c(m, "Fftw2dBackward", doc(),
                                 nb::dynamic_attr());
    c.def(nb::new_([](int Nrow, int Ncol) {
            return std::make_shared<Fftw2dBackward>(Nrow, Ncol);
          }),
          "Nrow"_a, "Ncol"_a);
    c.def("run_fft", &Fftw2dBackward::run_fft, doc("run_fft"));
    c.def_rw("data_in", &Fftw2dBackward::data_in);
    c.def_rw("data_out", &Fftw2dBackward::data_out);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<Fftw2dBackward>();
  }
}

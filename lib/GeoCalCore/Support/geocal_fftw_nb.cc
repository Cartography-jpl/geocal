// Python bindings for geocal_fftw.h (converted from geocal_fftw.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_fftw.h"
#include "blitz_shape_check.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// data_in and data_out are FFTW's buffers: setting one copies the values
// into it, so it needs the buffer's shape (def_rw read past a smaller
// array). Getting one gives a writable view, as def_rw did.
namespace {
template<class C, class A>
void buffer_property(C& c, const char* Name, A C::Type::* Member)
{
  using T = C::Type;
  c.def_prop_rw(
      Name, [Member](T& self) -> A& { return self.*Member; },
      [Member](T& self, const A& V) {
        same_shape_check(self.*Member, V);
        self.*Member = V;
      });
}
} // namespace

void init_geocal_fftw(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Fftw2dForward");
    nb::class_<Fftw2dForward> c(m, "Fftw2dForward", doc(), nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    c.def(nb::new_([](int Nrow, int Ncol) {
            return std::make_shared<Fftw2dForward>(Nrow, Ncol);
          }),
          "Nrow"_a, "Ncol"_a);
    c.def("run_fft", &Fftw2dForward::run_fft, doc("run_fft"));
    buffer_property(c, "data_in", &Fftw2dForward::data_in);
    buffer_property(c, "data_out", &Fftw2dForward::data_out);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<Fftw2dForward>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Fftw2dBackward");
    nb::class_<Fftw2dBackward> c(m, "Fftw2dBackward", doc(), nb::dynamic_attr(),
                                 nb::is_weak_referenceable());
    c.def(nb::new_([](int Nrow, int Ncol) {
            return std::make_shared<Fftw2dBackward>(Nrow, Ncol);
          }),
          "Nrow"_a, "Ncol"_a);
    c.def("run_fft", &Fftw2dBackward::run_fft, doc("run_fft"));
    buffer_property(c, "data_in", &Fftw2dBackward::data_in);
    buffer_property(c, "data_out", &Fftw2dBackward::data_out);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<Fftw2dBackward>();
  }
}

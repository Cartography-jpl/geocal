// Python bindings for geocal_quaternion.h, geocal_exception.h (converted from swig_quaternion.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_quaternion.h"
#include "geocal_exception.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

// HAND CONVERT: %template(Quaternion_double_abs) abs<double>: not a class template of these .i files; bind it, or use a caster
void init_swig_quaternion(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("quaternion<double>");
    nb::class_<quaternion<double>> c(m, "Quaternion_double", doc());
    c.def(nb::new_([](double a, double b, double c, double d) { return std::make_shared<quaternion<double>>(a, b, c, d); }), "a"_a, "b"_a, "c"_a, "d"_a);
    c.def_prop_ro("R_component_1", nb::overload_cast<>(&quaternion<double>::R_component_1, nb::const_), doc("R_component_1"));
    c.def_prop_ro("R_component_2", nb::overload_cast<>(&quaternion<double>::R_component_2, nb::const_), doc("R_component_2"));
    c.def_prop_ro("R_component_3", nb::overload_cast<>(&quaternion<double>::R_component_3, nb::const_), doc("R_component_3"));
    c.def_prop_ro("R_component_4", nb::overload_cast<>(&quaternion<double>::R_component_4, nb::const_), doc("R_component_4"));
    cxx_python_rules_nb::pickle_init(c, 1, {"R_component_1", "R_component_2", "R_component_3", "R_component_4"});
    // HAND CONVERT: %extend  {
    //            quaternion<double > __add__(double x) {return (boost::math::quaternion<double >(*$self) += x); }
    //            quaternion<double > __add__(const quaternion<double >& x) {return (boost::math::quaternion<double >(*$self) += x); }
    //            quaternion<double > __sub__(double x) {return (boost::math::quaternion<double >(*$self) -= x); }
    //            quaternion<double > __sub__(const quaternion<double >& x) {return (boost::math::quaternion<double >(*$self) -= x); }
    //            quaternion<double > __mul__(double x) {return (boost::math::quaternion<double >(*$self) *= x); }
    //            quaternion<double > __mul__(const quaternion<double >& x) {return (boost::math::quaternion<double >(*$self) *= x); }
    //            quaternion<double > __div__(double x) {return (boost::math::quaternion<double >(*$self) /= x); }
    //            quaternion<double > __div__(const quaternion<double >& x) {return (boost::math::quaternion<double >(*$self) /= x); }
    //   	 quaternion<double > conj() { return conj(*$self); }
    //   	 blitz::Array<double, 2> to_matrix() const
    //   	   { 
    //   	     return quaternion_to_matrix(*$self);
    //   	   }
    //   	 static quaternion<double > 
    //   	   from_matrix(const blitz::Array<double, 2>& Mat)
    //   	 {
    //   	   return matrix_to_quaternion(Mat);
    //   	 }
    //            std::string print_to_string() const
    //            { 
    //              std::ostringstream os;
    //              os << *$self;
    //              return os.str();
    //            }
    //         }
    // HAND CONVERT: %pythoncode 
    //   def __str__(self):
    //       return "Quaternion (" + str(self.R_component_1) + ", " + str(self.R_component_2) + ", " + str(self.R_component_3) + ", " + str(self.R_component_4) + ")"
    //   
    cxx_python_rules_nb::register_type<quaternion<double>>();
  }
}

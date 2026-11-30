// Python bindings for orbit_correction.h (converted from orbit_correction.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit_correction.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyOrbitCorrection : public OrbitCorrection {
public:
  NB_TRAMPOLINE(OrbitCorrection);
  PyOrbitCorrection() : OrbitCorrection() {}
  explicit PyOrbitCorrection(const std::shared_ptr<Orbit>& Orb_uncorr)
    : OrbitCorrection(not_null(Orb_uncorr))
  {
  }
  static const std::shared_ptr<Orbit>&
  not_null(const std::shared_ptr<Orbit>& Orb)
  {
    if(!Orb)
      throw Exception("OrbitCorrection needs an orbit, not None");
    return Orb;
  }
  std::string desc() const override { NB_OVERRIDE_NAME("desc", desc); }
  void add_observer(Observer<Orbit>& Obs) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("add_observer", add_observer, Obs);
  }
  void remove_observer(Observer<Orbit>& Obs) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("remove_observer", remove_observer, Obs);
  }
  CartesianInertialLookVector
  ci_look_vector(Time T, const ScLookVector& Sl) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("ci_look_vector", ci_look_vector, T, Sl);
  }
  CartesianInertialLookVectorWithDerivative
  ci_look_vector(const TimeWithDerivative& T,
                 const ScLookVectorWithDerivative& Sl) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("ci_look_vector", ci_look_vector, T, Sl);
  }
  CartesianFixedLookVector cf_look_vector(Time T,
                                          const ScLookVector& Sl) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("cf_look_vector", cf_look_vector, T, Sl);
  }
  CartesianFixedLookVectorWithDerivative
  cf_look_vector(const TimeWithDerivative& T,
                 const ScLookVectorWithDerivative& Sl) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("cf_look_vector", cf_look_vector, T, Sl);
  }
  ScLookVector
  sc_look_vector(Time T, const CartesianInertialLookVector& Ci) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("sc_look_vector", sc_look_vector, T, Ci);
  }
  ScLookVectorWithDerivative sc_look_vector(
      const TimeWithDerivative& T,
      const CartesianInertialLookVectorWithDerivative& Ci) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("sc_look_vector", sc_look_vector, T, Ci);
  }
  ScLookVector sc_look_vector(Time T,
                              const CartesianFixedLookVector& Cf) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("sc_look_vector", sc_look_vector, T, Cf);
  }
  ScLookVectorWithDerivative sc_look_vector(
      const TimeWithDerivative& T,
      const CartesianFixedLookVectorWithDerivative& Cf) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("sc_look_vector", sc_look_vector, T, Cf);
  }
  ScLookVector
  sc_look_vector(Time T, const CartesianFixed& Pt,
                 const std::shared_ptr<Refraction>& Ref,
                 const std::shared_ptr<VelocityAberration>& Vabb) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("sc_look_vector", sc_look_vector, T, Pt,
                                      Ref, Vabb);
  }
  std::shared_ptr<CartesianInertial> position_ci(Time T) const override
  {
    NB_OVERRIDE_NAME("position_ci", position_ci, T);
  }
  std::shared_ptr<CartesianFixed> position_cf(Time T) const override
  {
    NB_OVERRIDE_NAME("position_cf", position_cf, T);
  }
  std::shared_ptr<OrbitData> orbit_data(Time T) const override
  {
    NB_OVERRIDE_NAME("orbit_data", orbit_data, T);
  }
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("orbit_data", orbit_data, T);
  }
  std::array<AutoDerivative<double>, 3>
  pcorr_with_derivative(const TimeWithDerivative& Tm,
                        const CartesianFixed& Pos_uncorr) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS(
        "pcorr_with_derivative", pcorr_with_derivative, Tm, Pos_uncorr);
  }
  std::array<double, 3> pcorr(const Time& Tm,
                              const CartesianFixed& Pos_uncorr) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("pcorr", pcorr, Tm, Pos_uncorr);
  }
  boost::math::quaternion<AutoDerivative<double>>
  acorr_with_derivative(const TimeWithDerivative& T) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("acorr_with_derivative",
                                           acorr_with_derivative, T);
  }
  boost::math::quaternion<double> acorr(const Time& T) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("acorr", acorr, T);
  }
  blitz::Array<double, 1> parameter() const override
  {
    NB_OVERRIDE_NAME("_v_parameter", parameter);
  }
  void parameter(const blitz::Array<double, 1>& V) override
  {
    NB_OVERRIDE_NAME("_v_parameter", parameter, V);
  }
  ArrayAd<double, 1> parameter_with_derivative() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_with_derivative", parameter_with_derivative);
  }
  void parameter_with_derivative(const ArrayAd<double, 1>& V) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("_v_parameter_with_derivative",
                                     parameter_with_derivative, V);
  }
  std::vector<std::string> parameter_name() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_name", parameter_name);
  }
  blitz::Array<double, 1> parameter_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_subset", parameter_subset);
  }
  void parameter_subset(const blitz::Array<double, 1>& V) override
  {
    NB_OVERRIDE_NAME("_v_parameter_subset", parameter_subset, V);
  }
  ArrayAd<double, 1> parameter_with_derivative_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_with_derivative_subset",
                     parameter_with_derivative_subset);
  }
  void parameter_with_derivative_subset(const ArrayAd<double, 1>& V) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("_v_parameter_with_derivative_subset",
                                     parameter_with_derivative_subset, V);
  }
  std::vector<std::string> parameter_name_subset() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_name_subset", parameter_name_subset);
  }
  blitz::Array<bool, 1> parameter_mask() const override
  {
    NB_OVERRIDE_NAME("_v_parameter_mask", parameter_mask);
  }
};
}

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyOrbitCorrection, OrbitCorrection,
                                           OrbitCorrection)

void init_orbit_correction(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitCorrection");
    nb::class_<OrbitCorrection, Orbit, PyOrbitCorrection> c(
        m, "OrbitCorrection", doc());
    cxx_python_rules_nb::abstract_init<>(c);
    // So a python subclass can pass its orbit up (finding 93)
    cxx_python_rules_nb::abstract_init<const std::shared_ptr<Orbit>&>(
        c, "Orb_uncorr"_a);
    // The names the trampoline overrides (a python subclass may define
    // them); without a binding nanobind's lookup fails.
    c.def("_v_parameter_mask",
          [](const OrbitCorrection& self) { return self.parameter_mask(); });
    c.def("_v_parameter_name",
          [](const OrbitCorrection& self) { return self.parameter_name(); });
    c.def("_v_parameter_name_subset", [](const OrbitCorrection& self) {
      return self.parameter_name_subset();
    });

    c.def(
        "desc",
        [](const OrbitCorrection& self) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::desc();
          return self.desc();
        },
        doc("desc"));
    c.def(
        "add_observer",
        [](OrbitCorrection& self, Observer<Orbit>& Obs) -> decltype(auto) {
          if(dynamic_cast<PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::add_observer(Obs);
          return self.add_observer(Obs);
        },
        "Obs"_a, doc("add_observer"));
    c.def(
        "remove_observer",
        [](OrbitCorrection& self, Observer<Orbit>& Obs) -> decltype(auto) {
          if(dynamic_cast<PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::remove_observer(Obs);
          return self.remove_observer(Obs);
        },
        "Obs"_a, doc("remove_observer"));
    c.def(
        "ci_look_vector",
        [](const OrbitCorrection& self, const Time& T,
           const ScLookVector& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::ci_look_vector(T, Sl);
          return self.ci_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("ci_look_vector"));
    c.def(
        "ci_look_vector",
        [](const OrbitCorrection& self, const TimeWithDerivative& T,
           const ScLookVectorWithDerivative& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::ci_look_vector(T, Sl);
          return self.ci_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("ci_look_vector"));
    c.def(
        "cf_look_vector",
        [](const OrbitCorrection& self, const Time& T,
           const ScLookVector& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::cf_look_vector(T, Sl);
          return self.cf_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("cf_look_vector"));
    c.def(
        "cf_look_vector",
        [](const OrbitCorrection& self, const TimeWithDerivative& T,
           const ScLookVectorWithDerivative& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::cf_look_vector(T, Sl);
          return self.cf_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("cf_look_vector"));
    c.def("frame_coordinate", &OrbitCorrection::frame_coordinate, "T"_a, "Gc"_a,
          "C"_a, "Band"_a = 0, "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &OrbitCorrection::frame_coordinate_with_derivative, "T"_a, "Gc"_a,
          "C"_a, "Band"_a = 0, "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("frame_coordinate_with_derivative"));
    c.def("reference_surface_intersect_approximate",
          &OrbitCorrection::reference_surface_intersect_approximate, "T"_a,
          "C"_a, "Fc"_a, "Band"_a = 0, "Height_reference_surface"_a = 0.0,
          doc("reference_surface_intersect_approximate"));
    c.def(
        "sc_look_vector",
        [](const OrbitCorrection& self, const Time& T,
           const CartesianInertialLookVector& Ci) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::sc_look_vector(T, Ci);
          return self.sc_look_vector(T, Ci);
        },
        "T"_a, "Ci"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const OrbitCorrection& self, const TimeWithDerivative& T,
           const CartesianInertialLookVectorWithDerivative& Ci)
            -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::sc_look_vector(T, Ci);
          return self.sc_look_vector(T, Ci);
        },
        "T"_a, "Ci"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const OrbitCorrection& self, const Time& T,
           const CartesianFixedLookVector& Cf) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::sc_look_vector(T, Cf);
          return self.sc_look_vector(T, Cf);
        },
        "T"_a, "Cf"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const OrbitCorrection& self, const TimeWithDerivative& T,
           const CartesianFixedLookVectorWithDerivative& Cf) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::sc_look_vector(T, Cf);
          return self.sc_look_vector(T, Cf);
        },
        "T"_a, "Cf"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const OrbitCorrection& self, const Time& T, const CartesianFixed& Pt,
           const std::shared_ptr<Refraction>& Ref,
           const std::shared_ptr<VelocityAberration>& Vabb) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::sc_look_vector(T, Pt, Ref, Vabb);
          return self.sc_look_vector(T, Pt, Ref, Vabb);
        },
        "T"_a, "Pt"_a, "Ref"_a.none() = std::shared_ptr<Refraction>(),
        "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
        doc("sc_look_vector"));
    c.def(
        "position_ci",
        [](const OrbitCorrection& self, const Time& T) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::position_ci(T);
          return self.position_ci(T);
        },
        "T"_a, doc("position_ci"));
    c.def(
        "position_cf",
        [](const OrbitCorrection& self, const Time& T) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::position_cf(T);
          return self.position_cf(T);
        },
        "T"_a, doc("position_cf"));
    c.def(
        "orbit_data",
        [](const OrbitCorrection& self, const Time& T) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::orbit_data(T);
          return self.orbit_data(T);
        },
        "T"_a, doc("orbit_data"));
    c.def(
        "orbit_data",
        [](const OrbitCorrection& self,
           const TimeWithDerivative& T) -> decltype(auto) {
          if(dynamic_cast<const PyOrbitCorrection*>(&self))
            return self.OrbitCorrection::orbit_data(T);
          return self.orbit_data(T);
        },
        "T"_a, doc("orbit_data"));
    c.def("pcorr_with_derivative", &OrbitCorrection::pcorr_with_derivative,
          "Tm"_a, "Pos_uncorr"_a, doc("pcorr_with_derivative"));
    c.def("pcorr", &OrbitCorrection::pcorr, "Tm"_a, "Pos_uncorr"_a,
          doc("pcorr"));
    c.def("acorr_with_derivative", &OrbitCorrection::acorr_with_derivative,
          "T"_a, doc("acorr_with_derivative"));
    c.def("acorr", &OrbitCorrection::acorr, "T"_a, doc("acorr"));
    c.def("_v_parameter", [](const OrbitCorrection& self) -> decltype(auto) {
      if(dynamic_cast<const PyOrbitCorrection*>(&self))
        return self.OrbitCorrection::parameter();
      return self.parameter();
    });
    c.def(
        "_v_parameter",
        [](OrbitCorrection& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyOrbitCorrection*>(&self))
            self.OrbitCorrection::parameter(v);
          else
            self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def("_v_parameter_with_derivative",
          [](const OrbitCorrection& self) -> decltype(auto) {
            if(dynamic_cast<const PyOrbitCorrection*>(&self))
              return self.OrbitCorrection::parameter_with_derivative();
            return self.parameter_with_derivative();
          });
    c.def(
        "_v_parameter_with_derivative",
        [](OrbitCorrection& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyOrbitCorrection*>(&self))
            self.OrbitCorrection::parameter_with_derivative(v);
          else
            self.parameter_with_derivative(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative")(v);
        },
        doc("parameter_with_derivative"));
    c.def_prop_ro(
        "parameter_name",
        nb::overload_cast<>(&OrbitCorrection::parameter_name, nb::const_),
        doc("parameter_name"));
    c.def("_v_parameter_subset",
          [](const OrbitCorrection& self) -> decltype(auto) {
            if(dynamic_cast<const PyOrbitCorrection*>(&self))
              return self.OrbitCorrection::parameter_subset();
            return self.parameter_subset();
          });
    c.def(
        "_v_parameter_subset",
        [](OrbitCorrection& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyOrbitCorrection*>(&self))
            self.OrbitCorrection::parameter_subset(v);
          else
            self.parameter_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_subset",
        [](nb::handle self) { return self.attr("_v_parameter_subset")(); },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_subset")(v);
        },
        doc("parameter_subset"));
    c.def("_v_parameter_with_derivative_subset",
          [](const OrbitCorrection& self) -> decltype(auto) {
            if(dynamic_cast<const PyOrbitCorrection*>(&self))
              return self.OrbitCorrection::parameter_with_derivative_subset();
            return self.parameter_with_derivative_subset();
          });
    c.def(
        "_v_parameter_with_derivative_subset",
        [](OrbitCorrection& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyOrbitCorrection*>(&self))
            self.OrbitCorrection::parameter_with_derivative_subset(v);
          else
            self.parameter_with_derivative_subset(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter_with_derivative_subset",
        [](nb::handle self) {
          return self.attr("_v_parameter_with_derivative_subset")();
        },
        [](nb::handle self, nb::handle v) {
          self.attr("_v_parameter_with_derivative_subset")(v);
        },
        doc("parameter_with_derivative_subset"));
    c.def_prop_ro("parameter_name_subset",
                  nb::overload_cast<>(&OrbitCorrection::parameter_name_subset,
                                      nb::const_),
                  doc("parameter_name_subset"));
    c.def_prop_ro(
        "parameter_mask",
        nb::overload_cast<>(&OrbitCorrection::parameter_mask, nb::const_),
        doc("parameter_mask"));
    c.def_prop_ro(
        "orbit_uncorrected",
        nb::overload_cast<>(&OrbitCorrection::orbit_uncorrected, nb::const_),
        doc("orbit_uncorrected"));
    c.def_prop_ro(
        "pos_corr_is_cf",
        nb::overload_cast<>(&OrbitCorrection::pos_corr_is_cf, nb::const_),
        doc("pos_corr_is_cf"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<OrbitCorrection>();
    cxx_python_rules_nb::register_alias<PyOrbitCorrection, OrbitCorrection>();
  }
}

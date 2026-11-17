// Python bindings for orbit.h (converted from orbit.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "orbit.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyOrbit : public Orbit {
public:
  NB_TRAMPOLINE(Orbit);
  PyOrbit() : Orbit() {}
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
    NB_OVERRIDE_PURE_NAME("orbit_data", orbit_data, T);
  }
  std::shared_ptr<OrbitData>
  orbit_data(const TimeWithDerivative& T) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("orbit_data", orbit_data, T);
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

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyOrbit, Orbit, Orbit)

// HAND CONVERT: %extend std::vector<boost::shared_ptr<QuaternionOrbitData> > {
//     %pickle_serialization();
//   }
void init_orbit(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::OrbitData");
    nb::class_<OrbitData> c(m, "OrbitData", doc());
    c.def("resolution_meter",
          nb::overload_cast<const Camera&, int>(&OrbitData::resolution_meter,
                                                nb::const_),
          "C"_a, "Band"_a = 0, doc("resolution_meter"));
    c.def("resolution_meter",
          nb::overload_cast<const Camera&, const FrameCoordinate&, int>(
              &OrbitData::resolution_meter, nb::const_),
          "C"_a, "Fc"_a, "Band"_a, doc("resolution_meter"));
    c.def("ci_look_vector",
          nb::overload_cast<const ScLookVector&, bool>(
              &OrbitData::ci_look_vector, nb::const_),
          "Sl"_a, "Include_velocity_aberration"_a = true,
          doc("ci_look_vector"));
    c.def("ci_look_vector",
          nb::overload_cast<const ScLookVectorWithDerivative&, bool>(
              &OrbitData::ci_look_vector, nb::const_),
          "Sl"_a, "Include_velocity_aberration"_a = true,
          doc("ci_look_vector"));
    c.def("cf_look_vector",
          nb::overload_cast<const ScLookVector&, bool>(
              &OrbitData::cf_look_vector, nb::const_),
          "Sl"_a, "Include_velocity_aberration"_a = true,
          doc("cf_look_vector"));
    c.def("cf_look_vector",
          nb::overload_cast<const ScLookVectorWithDerivative&, bool>(
              &OrbitData::cf_look_vector, nb::const_),
          "Sl"_a, "Include_velocity_aberration"_a = true,
          doc("cf_look_vector"));
    c.def("sc_look_vector",
          nb::overload_cast<const CartesianFixed&,
                            const std::shared_ptr<Refraction>&,
                            const std::shared_ptr<VelocityAberration>&>(
              &OrbitData::sc_look_vector, nb::const_),
          "Gc"_a, "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("sc_look_vector"));
    c.def("sc_look_vector_with_derivative",
          &OrbitData::sc_look_vector_with_derivative, "Gc"_a,
          "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("sc_look_vector_with_derivative"));
    c.def("sc_look_vector",
          nb::overload_cast<const CartesianInertialLookVector&, bool>(
              &OrbitData::sc_look_vector, nb::const_),
          "Ci"_a, "Include_velocity_aberration"_a = true,
          doc("sc_look_vector"));
    c.def("sc_look_vector",
          nb::overload_cast<const CartesianInertialLookVectorWithDerivative&,
                            bool>(&OrbitData::sc_look_vector, nb::const_),
          "Ci"_a, "Include_velocity_aberration"_a = true,
          doc("sc_look_vector"));
    c.def("sc_look_vector",
          nb::overload_cast<const CartesianFixedLookVector&, bool>(
              &OrbitData::sc_look_vector, nb::const_),
          "Cf"_a, "Include_velocity_aberration"_a = true,
          doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        nb::overload_cast<const CartesianFixedLookVectorWithDerivative&, bool>(
            &OrbitData::sc_look_vector, nb::const_),
        "Cf"_a, "Include_velocity_aberration"_a = true, doc("sc_look_vector"));
    c.def("frame_coordinate", &OrbitData::frame_coordinate, "Gc"_a, "C"_a,
          "Band"_a = 0, "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &OrbitData::frame_coordinate_with_derivative, "Gc"_a, "C"_a,
          "Band"_a = 0, "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("frame_coordinate_with_derivative"));
    c.def("reference_surface_intersect_approximate",
          &OrbitData::reference_surface_intersect_approximate, "C"_a, "Fc"_a,
          "Band"_a = 0, "Height_reference_surface"_a = 0.0,
          "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("reference_surface_intersect_approximate"));
    c.def("footprint", &OrbitData::footprint, "C"_a, "D"_a, "Resolution"_a = 30,
          "Band"_a = 0, "Max_height"_a = 9000, doc("footprint"));
    c.def("surface_intersect", &OrbitData::surface_intersect, "C"_a, "Fc"_a,
          "D"_a, "Resolution"_a = 30, "Band"_a = 0, "Max_height"_a = 9000,
          "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("surface_intersect"));
    c.def_prop_ro("position_ci",
                  nb::overload_cast<>(&OrbitData::position_ci, nb::const_),
                  doc("position_ci"));
    c.def_prop_ro("position_cf",
                  nb::overload_cast<>(&OrbitData::position_cf, nb::const_),
                  doc("position_cf"));
    c.def_prop_ro("time", nb::overload_cast<>(&OrbitData::time, nb::const_),
                  doc("time"));
    c.def_prop_ro(
        "time_with_derivative",
        nb::overload_cast<>(&OrbitData::time_with_derivative, nb::const_),
        doc("time_with_derivative"));
    c.def_prop_ro("prefer_cf",
                  nb::overload_cast<>(&OrbitData::prefer_cf, nb::const_),
                  doc("prefer_cf"));
    cxx_python_rules_nb::printable(c);
    // HAND CONVERT: %extend  {
    //       blitz::Array<double, 1> _velocity_ci() const {
    //         blitz::Array<double, 1> res(3);
    //         std::array<double, 3> v = $self->velocity_ci();
    //         for(int i = 0; i < 3; ++i)
    //   	res(i) = v[i];
    //         return res;
    //       }
    //     }
    // HAND CONVERT: %extend  {
    //       ArrayAd<double, 1> _velocity_ci_with_derivative() const {
    //         blitz::Array<AutoDerivative<double>, 1> res(3);
    //         std::array<AutoDerivative<double>, 3> v = $self->velocity_ci_with_derivative();
    //         for(int i = 0; i < 3; ++i)
    //   	res(i) = v[i];
    //         return ArrayAd<double, 1>(res);
    //       }
    //       ArrayAd<double, 1> _position_ci_with_derivative() const {
    //         blitz::Array<AutoDerivative<double>, 1> res(3);
    //         std::array<AutoDerivative<double>, 3> v = $self->position_ci_with_derivative();
    //         for(int i = 0; i < 3; ++i)
    //   	res(i) = v[i];
    //         return ArrayAd<double, 1>(res);
    //       }
    //       ArrayAd<double, 1> _position_cf_with_derivative() const {
    //         blitz::Array<AutoDerivative<double>, 1> res(3);
    //         std::array<AutoDerivative<double>, 3> v = $self->position_cf_with_derivative();
    //         for(int i = 0; i < 3; ++i)
    //   	res(i) = v[i];
    //         return ArrayAd<double, 1>(res);
    //       }
    //     }
    // HAND CONVERT: %pythoncode
    //   @property
    //   def velocity_ci(self):
    //       return self._velocity_ci()
    //
    //   @property
    //   def velocity_ci_with_derivative(self):
    //       return self._velocity_ci_with_derivative()
    //
    //   @property
    //   def position_ci_with_derivative(self):
    //       return self._position_ci_with_derivative()
    //
    //   @property
    //   def position_cf_with_derivative(self):
    //       return self._position_cf_with_derivative()
    //
    // HAND CONVERT: %extend  {
    //       blitz::Array<double, 1> _velocity_cf() const {
    //         blitz::Array<double, 1> res(3);
    //         std::array<double, 3> v = $self->velocity_cf();
    //         for(int i = 0; i < 3; ++i)
    //   	res(i) = v[i];
    //         return res;
    //       }
    //       ArrayAd<double, 1> _velocity_cf_with_derivative() const {
    //         blitz::Array<AutoDerivative<double>, 1> res(3);
    //         std::array<AutoDerivative<double>, 3> v = $self->velocity_cf_with_derivative();
    //         for(int i = 0; i < 3; ++i)
    //   	res(i) = v[i];
    //         return ArrayAd<double, 1>(res);
    //       }
    //     }
    // HAND CONVERT: %pythoncode
    //   @property
    //   def velocity_cf(self):
    //       return self._velocity_cf()
    //
    //   @property
    //   def velocity_cf_with_derivative(self):
    //       return self._velocity_cf_with_derivative()
    //
    cxx_python_rules_nb::register_type<OrbitData>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::QuaternionOrbitData");
    nb::class_<QuaternionOrbitData, OrbitData> c(m, "QuaternionOrbitData",
                                                 doc());
    c.def(nb::new_([](const QuaternionOrbitData& Start,
                      const std::array<AutoDerivative<double>, 3>& Pos_off,
                      const boost::math::quaternion<AutoDerivative<double>>&
                          Sc_to_sc_corr) {
            return std::make_shared<QuaternionOrbitData>(Start, Pos_off,
                                                         Sc_to_sc_corr);
          }),
          "Start"_a, "Pos_off"_a, "Sc_to_sc_corr"_a);
    c.def(nb::new_([](const QuaternionOrbitData& Start,
                      const std::array<double, 3>& Pos_off,
                      const boost::math::quaternion<double>& Sc_to_sc_corr) {
            return std::make_shared<QuaternionOrbitData>(Start, Pos_off,
                                                         Sc_to_sc_corr);
          }),
          "Start"_a, "Pos_off"_a, "Sc_to_sc_corr"_a);
    c.def(nb::new_([](Time Tm, const std::shared_ptr<CartesianFixed>& pos_cf,
                      const std::array<double, 3>& vel_fixed,
                      const boost::math::quaternion<double>& sc_to_cf_q) {
            return std::make_shared<QuaternionOrbitData>(Tm, pos_cf, vel_fixed,
                                                         sc_to_cf_q);
          }),
          "Tm"_a, "pos_cf"_a, "vel_fixed"_a, "sc_to_cf_q"_a);
    c.def(nb::new_(
              [](const TimeWithDerivative& Tm,
                 const std::shared_ptr<CartesianFixed>& pos_cf,
                 const std::array<AutoDerivative<double>, 3>& pos_cf_with_der,
                 const std::array<AutoDerivative<double>, 3>& vel_fixed,
                 const boost::math::quaternion<AutoDerivative<double>>&
                     sc_to_cf_q) {
                return std::make_shared<QuaternionOrbitData>(
                    Tm, pos_cf, pos_cf_with_der, vel_fixed, sc_to_cf_q);
              }),
          "Tm"_a, "pos_cf"_a, "pos_cf_with_der"_a, "vel_fixed"_a,
          "sc_to_cf_q"_a);
    c.def(nb::new_([](Time Tm, const std::shared_ptr<CartesianInertial>& pos_ci,
                      const std::array<double, 3>& vel_inertial,
                      const boost::math::quaternion<double>& sc_to_ci_q) {
            return std::make_shared<QuaternionOrbitData>(
                Tm, pos_ci, vel_inertial, sc_to_ci_q);
          }),
          "Tm"_a, "pos_ci"_a, "vel_inertial"_a, "sc_to_ci_q"_a);
    c.def(nb::new_(
              [](const TimeWithDerivative& Tm,
                 const std::shared_ptr<CartesianInertial>& pos_ci,
                 const std::array<AutoDerivative<double>, 3>& pos_ci_with_der,
                 const std::array<AutoDerivative<double>, 3>& vel_inertial,
                 const boost::math::quaternion<AutoDerivative<double>>&
                     sc_to_ci_q) {
                return std::make_shared<QuaternionOrbitData>(
                    Tm, pos_ci, pos_ci_with_der, vel_inertial, sc_to_ci_q);
              }),
          "Tm"_a, "pos_ci"_a, "pos_ci_with_der"_a, "vel_inertial"_a,
          "sc_to_ci_q"_a);
    c.def("ci_look_vector",
          nb::overload_cast<const ScLookVector&, bool>(
              &QuaternionOrbitData::ci_look_vector, nb::const_),
          "Sl"_a, "Include_velocity_aberration"_a = true,
          doc("ci_look_vector"));
    c.def("ci_look_vector",
          nb::overload_cast<const ScLookVectorWithDerivative&, bool>(
              &QuaternionOrbitData::ci_look_vector, nb::const_),
          "Sl"_a, "Include_velocity_aberration"_a = true,
          doc("ci_look_vector"));
    c.def_static(
        "interpolate",
        nb::overload_cast<const QuaternionOrbitData&,
                          const QuaternionOrbitData&, const TimeWithDerivative&,
                          bool>(&QuaternionOrbitData::interpolate),
        "t1"_a, "t2"_a, "tm"_a, "Extrapolation_ok"_a = false,
        doc("interpolate"));
    c.def_static(
        "interpolate",
        nb::overload_cast<const QuaternionOrbitData&,
                          const QuaternionOrbitData&, const Time&, bool>(
            &QuaternionOrbitData::interpolate),
        "t1"_a, "t2"_a, "tm"_a, "Extrapolation_ok"_a = false,
        doc("interpolate"));
    c.def_prop_rw(
        "sc_to_ci",
        nb::overload_cast<>(&QuaternionOrbitData::sc_to_ci, nb::const_),
        [](QuaternionOrbitData& self,
           const boost::math::quaternion<double>& v) { self.sc_to_ci(v); },
        doc("sc_to_ci"));
    c.def_prop_rw(
        "sc_to_ci_with_derivative",
        nb::overload_cast<>(&QuaternionOrbitData::sc_to_ci_with_derivative,
                            nb::const_),
        [](QuaternionOrbitData& self,
           const boost::math::quaternion<AutoDerivative<double>>& v) {
          self.sc_to_ci_with_derivative(v);
        },
        doc("sc_to_ci_with_derivative"));
    c.def_prop_rw(
        "sc_to_cf",
        nb::overload_cast<>(&QuaternionOrbitData::sc_to_cf, nb::const_),
        [](QuaternionOrbitData& self,
           const boost::math::quaternion<double>& v) { self.sc_to_cf(v); },
        doc("sc_to_cf"));
    c.def_prop_rw(
        "sc_to_cf_with_derivative",
        nb::overload_cast<>(&QuaternionOrbitData::sc_to_cf_with_derivative,
                            nb::const_),
        [](QuaternionOrbitData& self,
           const boost::math::quaternion<AutoDerivative<double>>& v) {
          self.sc_to_cf_with_derivative(v);
        },
        doc("sc_to_cf_with_derivative"));
    c.def_prop_ro(
        "from_cf",
        nb::overload_cast<>(&QuaternionOrbitData::from_cf, nb::const_),
        doc("from_cf"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<QuaternionOrbitData>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::Observable<GeoCal::Orbit>");
    nb::class_<Observable<Orbit>> c(m, "ObservableOrbit", doc());
    c.def("add_observer_and_keep_reference",
          &Observable<Orbit>::add_observer_and_keep_reference, "Obs"_a,
          doc("add_observer_and_keep_reference"));
    c.def("add_observer",
          nb::overload_cast<Observer<Orbit>&>(&Observable<Orbit>::add_observer),
          "Obs"_a, doc("add_observer"));
    c.def("remove_observer", &Observable<Orbit>::remove_observer, "Obs"_a,
          doc("remove_observer"));
    cxx_python_rules_nb::register_type<Observable<Orbit>>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::Observer<GeoCal::Orbit>");
    nb::class_<Observer<Orbit>> c(m, "ObserverOrbit", doc());
    c.def(nb::new_([]() { return std::make_shared<Observer<Orbit>>(); }));
    c.def("notify_update", &Observer<Orbit>::notify_update, "Observed_object"_a,
          doc("notify_update"));
    c.def("notify_add", nb::overload_cast<Orbit&>(&Observer<Orbit>::notify_add),
          "Observed_object"_a, doc("notify_add"));
    c.def("notify_remove",
          nb::overload_cast<Orbit&>(&Observer<Orbit>::notify_remove),
          "Observed_object"_a, doc("notify_remove"));
    cxx_python_rules_nb::register_type<Observer<Orbit>>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Orbit");
    nb::class_<Orbit, Observable<Orbit>, PyOrbit> c(m, "Orbit", doc());
    c.def(nb::init<Time, Time>(), "Min_time"_a = Time::min_valid_time,
          "Max_time"_a = Time::max_valid_time);
    c.def(
        "desc",
        [](const Orbit& self) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::desc();
          return self.desc();
        },
        doc("desc"));
    c.def(
        "add_observer",
        [](Orbit& self, Observer<Orbit>& Obs) -> decltype(auto) {
          if(dynamic_cast<PyOrbit*>(&self))
            return self.Orbit::add_observer(Obs);
          return self.add_observer(Obs);
        },
        "Obs"_a, doc("add_observer"));
    c.def(
        "remove_observer",
        [](Orbit& self, Observer<Orbit>& Obs) -> decltype(auto) {
          if(dynamic_cast<PyOrbit*>(&self))
            return self.Orbit::remove_observer(Obs);
          return self.remove_observer(Obs);
        },
        "Obs"_a, doc("remove_observer"));
    c.def(
        "ci_look_vector",
        [](const Orbit& self, Time T,
           const ScLookVector& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::ci_look_vector(T, Sl);
          return self.ci_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("ci_look_vector"));
    c.def(
        "ci_look_vector",
        [](const Orbit& self, const TimeWithDerivative& T,
           const ScLookVectorWithDerivative& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::ci_look_vector(T, Sl);
          return self.ci_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("ci_look_vector"));
    c.def(
        "cf_look_vector",
        [](const Orbit& self, Time T,
           const ScLookVector& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::cf_look_vector(T, Sl);
          return self.cf_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("cf_look_vector"));
    c.def(
        "cf_look_vector",
        [](const Orbit& self, const TimeWithDerivative& T,
           const ScLookVectorWithDerivative& Sl) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::cf_look_vector(T, Sl);
          return self.cf_look_vector(T, Sl);
        },
        "T"_a, "Sl"_a, doc("cf_look_vector"));
    c.def("frame_coordinate", &Orbit::frame_coordinate, "T"_a, "Gc"_a, "C"_a,
          "Band"_a = 0, "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &Orbit::frame_coordinate_with_derivative, "T"_a, "Gc"_a, "C"_a,
          "Band"_a = 0, "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          doc("frame_coordinate_with_derivative"));
    c.def("reference_surface_intersect_approximate",
          &Orbit::reference_surface_intersect_approximate, "T"_a, "C"_a, "Fc"_a,
          "Band"_a = 0, "Height_reference_surface"_a = 0.0,
          doc("reference_surface_intersect_approximate"));
    c.def(
        "sc_look_vector",
        [](const Orbit& self, Time T,
           const CartesianInertialLookVector& Ci) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::sc_look_vector(T, Ci);
          return self.sc_look_vector(T, Ci);
        },
        "T"_a, "Ci"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const Orbit& self, const TimeWithDerivative& T,
           const CartesianInertialLookVectorWithDerivative& Ci)
            -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::sc_look_vector(T, Ci);
          return self.sc_look_vector(T, Ci);
        },
        "T"_a, "Ci"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const Orbit& self, Time T,
           const CartesianFixedLookVector& Cf) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::sc_look_vector(T, Cf);
          return self.sc_look_vector(T, Cf);
        },
        "T"_a, "Cf"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const Orbit& self, const TimeWithDerivative& T,
           const CartesianFixedLookVectorWithDerivative& Cf) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::sc_look_vector(T, Cf);
          return self.sc_look_vector(T, Cf);
        },
        "T"_a, "Cf"_a, doc("sc_look_vector"));
    c.def(
        "sc_look_vector",
        [](const Orbit& self, Time T, const CartesianFixed& Pt,
           const std::shared_ptr<Refraction>& Ref,
           const std::shared_ptr<VelocityAberration>& Vabb) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::sc_look_vector(T, Pt, Ref, Vabb);
          return self.sc_look_vector(T, Pt, Ref, Vabb);
        },
        "T"_a, "Pt"_a, "Ref"_a.none() = std::shared_ptr<Refraction>(),
        "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
        doc("sc_look_vector"));
    c.def(
        "position_ci",
        [](const Orbit& self, Time T) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::position_ci(T);
          return self.position_ci(T);
        },
        "T"_a, doc("position_ci"));
    c.def(
        "position_cf",
        [](const Orbit& self, Time T) -> decltype(auto) {
          if(dynamic_cast<const PyOrbit*>(&self))
            return self.Orbit::position_cf(T);
          return self.position_cf(T);
        },
        "T"_a, doc("position_cf"));
    c.def("orbit_data", nb::overload_cast<Time>(&Orbit::orbit_data, nb::const_),
          "T"_a, doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(&Orbit::orbit_data,
                                                       nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_static("interpolate",
                 nb::overload_cast<const boost::math::quaternion<double>&,
                                   const boost::math::quaternion<double>&,
                                   double, double>(&Orbit::interpolate),
                 "Q1"_a, "Q2"_a, "toffset"_a, "tspace"_a, doc("interpolate"));
    c.def_static(
        "interpolate",
        nb::overload_cast<
            const boost::math::quaternion<AutoDerivative<double>>&,
            const boost::math::quaternion<AutoDerivative<double>>&,
            const AutoDerivative<double>&, double>(&Orbit::interpolate),
        "Q1"_a, "Q2"_a, "toffset"_a, "tspace"_a, doc("interpolate"));
    c.def("add_identity_gradient", &Orbit::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro("min_time", nb::overload_cast<>(&Orbit::min_time, nb::const_),
                  doc("min_time"));
    c.def_prop_ro("max_time", nb::overload_cast<>(&Orbit::max_time, nb::const_),
                  doc("max_time"));
    c.def("_v_parameter", [](const Orbit& self) -> decltype(auto) {
      if(dynamic_cast<const PyOrbit*>(&self))
        return self.Orbit::parameter();
      return self.parameter();
    });
    c.def(
        "_v_parameter",
        [](Orbit& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyOrbit*>(&self))
            self.Orbit::parameter(v);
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
          [](const Orbit& self) -> decltype(auto) {
            if(dynamic_cast<const PyOrbit*>(&self))
              return self.Orbit::parameter_with_derivative();
            return self.parameter_with_derivative();
          });
    c.def(
        "_v_parameter_with_derivative",
        [](Orbit& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyOrbit*>(&self))
            self.Orbit::parameter_with_derivative(v);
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
    c.def_prop_ro("parameter_name",
                  nb::overload_cast<>(&Orbit::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset", [](const Orbit& self) -> decltype(auto) {
      if(dynamic_cast<const PyOrbit*>(&self))
        return self.Orbit::parameter_subset();
      return self.parameter_subset();
    });
    c.def(
        "_v_parameter_subset",
        [](Orbit& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyOrbit*>(&self))
            self.Orbit::parameter_subset(v);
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
          [](const Orbit& self) -> decltype(auto) {
            if(dynamic_cast<const PyOrbit*>(&self))
              return self.Orbit::parameter_with_derivative_subset();
            return self.parameter_with_derivative_subset();
          });
    c.def(
        "_v_parameter_with_derivative_subset",
        [](Orbit& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyOrbit*>(&self))
            self.Orbit::parameter_with_derivative_subset(v);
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
    c.def_prop_ro(
        "parameter_name_subset",
        nb::overload_cast<>(&Orbit::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(&Orbit::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // HAND CONVERT: %extend  {
    //       static void interpolate(const blitz::Array<double, 1>& P1,
    //   			    const blitz::Array<double, 1>& V1,
    //   			    const blitz::Array<double, 1>& P2,
    //   			    const blitz::Array<double, 1>& V2,
    //   			    double toffset, double tspace,
    //   			    blitz::Array<double, 1>& OUTPUT1,
    //   			    blitz::Array<double, 1>& OUTPUT2)
    //       { if(P1.rows() != 3 || V1.rows() !=3 || P2.rows() != 3 || V2.rows() !=3)
    //   	throw Exception("Array size must be exactly 3");
    //         std::array<double, 3> p1, v1, p2, v2, p, v;
    //         for(int i = 0; i < 3; ++i) {
    //   	p1[i] = P1(i);
    //   	p2[i] = P2(i);
    //   	v1[i] = V1(i);
    //   	v2[i] = V2(i);
    //         }
    //         Orbit::interpolate(p1, v1, p2, v2, toffset, tspace, p, v);
    //         OUTPUT1.resize(3);
    //         OUTPUT2.resize(3);
    //         for(int i = 0; i < 3; ++i) {
    //   	OUTPUT1(i) = p[i];
    //   	OUTPUT2(i) = v[i];
    //         }
    //       }
    //       static void interpolate(const blitz::Array<AutoDerivative<double>, 1>& P1,
    //   			    const blitz::Array<AutoDerivative<double>, 1>& V1,
    //   			    const blitz::Array<AutoDerivative<double>, 1>& P2,
    //   			    const blitz::Array<AutoDerivative<double>, 1>& V2,
    //   			    const AutoDerivative<double> toffset, double tspace,
    //   			    blitz::Array<AutoDerivative<double>, 1>& OUTPUT1,
    //   			    blitz::Array<AutoDerivative<double>, 1>& OUTPUT2)
    //       { if(P1.rows() != 3 || V1.rows() !=3 || P2.rows() != 3 || V2.rows() !=3)
    //   	throw Exception("Array size must be exactly 3");
    //         std::array<AutoDerivative<double>, 3> p1, v1, p2, v2, p, v;
    //         for(int i = 0; i < 3; ++i) {
    //   	p1[i] = P1(i);
    //   	p2[i] = P2(i);
    //   	v1[i] = V1(i);
    //   	v2[i] = V2(i);
    //         }
    //         Orbit::interpolate(p1, v1, p2, v2, toffset, tspace, p, v);
    //         OUTPUT1.resize(3);
    //         OUTPUT2.resize(3);
    //         for(int i = 0; i < 3; ++i) {
    //   	OUTPUT1(i) = p[i];
    //   	OUTPUT2(i) = v[i];
    //         }
    //       }
    //     }
    cxx_python_rules_nb::register_type<Orbit>();
    cxx_python_rules_nb::register_alias<PyOrbit, Orbit>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::KeplerOrbit");
    nb::class_<KeplerOrbit, Orbit> c(m, "KeplerOrbit", doc());
    c.def(nb::new_([](Time Min_time, Time Max_time, Time Epoch,
                      double Semimajor_axis, double Eccentricity,
                      double Inclination, double Ra_ascending_node,
                      double Ap_at_epoch, double Mean_anomaly_at_epoch) {
            return std::make_shared<KeplerOrbit>(
                Min_time, Max_time, Epoch, Semimajor_axis, Eccentricity,
                Inclination, Ra_ascending_node, Ap_at_epoch,
                Mean_anomaly_at_epoch);
          }),
          "Min_time"_a = Time::min_valid_time,
          "Max_time"_a = Time::max_valid_time,
          "Epoch"_a = Time::time_pgs(173357492.32),
          "Semimajor_axis"_a = 7086930, "Eccentricity"_a = 0.001281620,
          "Inclination"_a = 98.199990, "Ra_ascending_node"_a = 255.355971130,
          "Ap_at_epoch"_a = 69.086962170,
          "Mean_anomaly_at_epoch"_a = 290.912925280);
    c.def("orbit_data",
          nb::overload_cast<Time>(&KeplerOrbit::orbit_data, nb::const_), "T"_a,
          doc("orbit_data"));
    c.def("orbit_data",
          nb::overload_cast<const TimeWithDerivative&>(&KeplerOrbit::orbit_data,
                                                       nb::const_),
          "T"_a, doc("orbit_data"));
    c.def_prop_rw(
        "epoch", nb::overload_cast<>(&KeplerOrbit::epoch, nb::const_),
        [](KeplerOrbit& self, const Time& v) { self.epoch(v); }, doc("epoch"));
    c.def_prop_rw(
        "semimajor_axis",
        nb::overload_cast<>(&KeplerOrbit::semimajor_axis, nb::const_),
        [](KeplerOrbit& self, const double& v) { self.semimajor_axis(v); },
        doc("semimajor_axis"));
    c.def_prop_rw(
        "argument_of_perigee",
        nb::overload_cast<>(&KeplerOrbit::argument_of_perigee, nb::const_),
        [](KeplerOrbit& self, const double& v) { self.argument_of_perigee(v); },
        doc("argument_of_perigee"));
    c.def_prop_rw(
        "eccentricity",
        nb::overload_cast<>(&KeplerOrbit::eccentricity, nb::const_),
        [](KeplerOrbit& self, const double& v) { self.eccentricity(v); },
        doc("eccentricity"));
    c.def_prop_rw(
        "mean_anomoly",
        nb::overload_cast<>(&KeplerOrbit::mean_anomoly, nb::const_),
        [](KeplerOrbit& self, const double& v) { self.mean_anomoly(v); },
        doc("mean_anomoly"));
    c.def_prop_rw(
        "inclination",
        nb::overload_cast<>(&KeplerOrbit::inclination, nb::const_),
        [](KeplerOrbit& self, const double& v) { self.inclination(v); },
        doc("inclination"));
    c.def_prop_rw(
        "right_ascension",
        nb::overload_cast<>(&KeplerOrbit::right_ascension, nb::const_),
        [](KeplerOrbit& self, const double& v) { self.right_ascension(v); },
        doc("right_ascension"));
    c.def_prop_ro("period",
                  nb::overload_cast<>(&KeplerOrbit::period, nb::const_),
                  doc("period"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<KeplerOrbit>();
  }
  nb::bind_vector<std::vector<std::shared_ptr<QuaternionOrbitData>>>(
      m, "Vector_QuaternionOrbitData");
}

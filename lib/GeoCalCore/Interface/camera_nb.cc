// Python bindings for geocal_time.h, camera.h (converted from camera.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_time.h"
#include "camera.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyCamera : public Camera {
public:
  NB_TRAMPOLINE(Camera);
  PyCamera() : Camera() {}
  std::string desc() const override { NB_OVERRIDE_NAME("desc", desc); }
  void add_observer(Observer<Camera>& Obs) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("add_observer", add_observer, Obs);
  }
  void remove_observer(Observer<Camera>& Obs) override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REF("remove_observer", remove_observer, Obs);
  }
  double integration_time(int Band) const override
  {
    NB_OVERRIDE_NAME("integration_time", integration_time, Band);
  }
  int number_line(int Band) const override
  {
    NB_OVERRIDE_PURE_NAME("number_line", number_line, Band);
  }
  int number_sample(int Band) const override
  {
    NB_OVERRIDE_PURE_NAME("number_sample", number_sample, Band);
  }
  int number_band() const override
  {
    NB_OVERRIDE_NAME("_v_number_band", number_band);
  }
  FrameCoordinate frame_coordinate(const ScLookVector& Sl,
                                   int Band) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("frame_coordinate", frame_coordinate,
                                           Sl, Band);
  }
  FrameCoordinateWithDerivative
  frame_coordinate_with_derivative(const ScLookVectorWithDerivative& Sl,
                                   int Band) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("frame_coordinate_with_derivative",
                                           frame_coordinate_with_derivative, Sl,
                                           Band);
  }
  double frame_line_coordinate(const ScLookVector& Sl, int Band) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_REFS("frame_line_coordinate",
                                      frame_line_coordinate, Sl, Band);
  }
  ScLookVector sc_look_vector(const FrameCoordinate& F, int Band) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("sc_look_vector", sc_look_vector, F,
                                           Band);
  }
  ScLookVectorWithDerivative
  sc_look_vector_with_derivative(const FrameCoordinateWithDerivative& F,
                                 int Band) const override
  {
    CXX_PYTHON_RULES_NB_OVERRIDE_PURE_REFS("sc_look_vector_with_derivative",
                                           sc_look_vector_with_derivative, F,
                                           Band);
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

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyCamera, Camera, Camera)

void init_camera(nb::module_& m)
{
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::Observable<GeoCal::Camera>");
    nb::class_<Observable<Camera>> c(m, "ObservableCamera", doc(),
                                     nb::dynamic_attr(),
                                     nb::is_weak_referenceable());
    c.def("add_observer_and_keep_reference",
          &Observable<Camera>::add_observer_and_keep_reference, "Obs"_a,
          doc("add_observer_and_keep_reference"));
    c.def(
        "add_observer",
        nb::overload_cast<Observer<Camera>&>(&Observable<Camera>::add_observer),
        "Obs"_a, doc("add_observer"));
    c.def("remove_observer", &Observable<Camera>::remove_observer, "Obs"_a,
          doc("remove_observer"));
    cxx_python_rules_nb::register_type<Observable<Camera>>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): GenericObject; their methods are bound here.
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::Observer<GeoCal::Camera>");
    nb::class_<Observer<Camera>> c(m, "ObserverCamera", doc(),
                                   nb::dynamic_attr(),
                                   nb::is_weak_referenceable());
    c.def(nb::new_([]() { return std::make_shared<Observer<Camera>>(); }));
    c.def("notify_update", &Observer<Camera>::notify_update,
          "Observed_object"_a, doc("notify_update"));
    c.def("notify_add",
          nb::overload_cast<Camera&>(&Observer<Camera>::notify_add),
          "Observed_object"_a, doc("notify_add"));
    c.def("notify_remove",
          nb::overload_cast<Camera&>(&Observer<Camera>::notify_remove),
          "Observed_object"_a, doc("notify_remove"));
    cxx_python_rules_nb::register_type<Observer<Camera>>();
  }
  {
    // Not nanobind bases (nanobind allows one, never a virtual one): WithParameter; their methods are bound here.
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Camera");
    // Not nanobind bases: Observable<Camera> (not at offset 0 in the C++ object, which
    // nanobind needs; their methods are bound here).
    nb::class_<Camera, PyCamera> c(m, "Camera", doc(), nb::dynamic_attr(),
                                   nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"ObservableCamera", "WithParameter"});
    c.def("add_observer_and_keep_reference",
          &Observable<Camera>::add_observer_and_keep_reference, "Obs"_a,
          doc("add_observer_and_keep_reference"));
    // The names the trampoline overrides (a python subclass may define
    // them); without a binding nanobind's lookup fails.
    c.def("_v_parameter_mask",
          [](const Camera& self) { return self.parameter_mask(); });
    c.def("_v_parameter_name",
          [](const Camera& self) { return self.parameter_name(); });
    c.def("_v_parameter_name_subset",
          [](const Camera& self) { return self.parameter_name_subset(); });

    cxx_python_rules_nb::abstract_init<>(c);
    c.def(
        "desc",
        [](const Camera& self) -> decltype(auto) {
          if(dynamic_cast<const PyCamera*>(&self))
            return self.Camera::desc();
          return self.desc();
        },
        doc("desc"));
    c.def(
        "add_observer",
        [](Camera& self, Observer<Camera>& Obs) -> decltype(auto) {
          if(dynamic_cast<PyCamera*>(&self))
            return self.Camera::add_observer(Obs);
          return self.add_observer(Obs);
        },
        "Obs"_a, doc("add_observer"));
    c.def(
        "remove_observer",
        [](Camera& self, Observer<Camera>& Obs) -> decltype(auto) {
          if(dynamic_cast<PyCamera*>(&self))
            return self.Camera::remove_observer(Obs);
          return self.remove_observer(Obs);
        },
        "Obs"_a, doc("remove_observer"));
    c.def(
        "integration_time",
        [](const Camera& self, int Band) -> decltype(auto) {
          if(dynamic_cast<const PyCamera*>(&self))
            return self.Camera::integration_time(Band);
          return self.integration_time(Band);
        },
        "Band"_a, doc("integration_time"));
    c.def("number_line",
          nb::overload_cast<int>(&Camera::number_line, nb::const_), "Band"_a,
          doc("number_line"));
    c.def("number_sample",
          nb::overload_cast<int>(&Camera::number_sample, nb::const_), "Band"_a,
          doc("number_sample"));
    // A virtual property: a python subclass overrides _v_number_band
    // (nanobind README, "A virtual property"). Binding the method as
    // "number_band" too let the property replace it, and the trampoline
    // then took the property for an override.
    c.def("_v_number_band", [](const Camera& self) -> decltype(auto) {
      if(dynamic_cast<const PyCamera*>(&self))
        return self.Camera::number_band();
      return self.number_band();
    });
    c.def("frame_coordinate",
          nb::overload_cast<const ScLookVector&, int>(&Camera::frame_coordinate,
                                                      nb::const_),
          "Sl"_a, "Band"_a, doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &Camera::frame_coordinate_with_derivative, "Sl"_a, "Band"_a,
          doc("frame_coordinate_with_derivative"));
    c.def(
        "frame_line_coordinate",
        [](const Camera& self, const ScLookVector& Sl,
           int Band) -> decltype(auto) {
          if(dynamic_cast<const PyCamera*>(&self))
            return self.Camera::frame_line_coordinate(Sl, Band);
          return self.frame_line_coordinate(Sl, Band);
        },
        "Sl"_a, "Band"_a, doc("frame_line_coordinate"));
    c.def("sc_look_vector", &Camera::sc_look_vector, "F"_a, "Band"_a,
          doc("sc_look_vector"));
    c.def("sc_look_vector_with_derivative",
          &Camera::sc_look_vector_with_derivative, "F"_a, "Band"_a,
          doc("sc_look_vector_with_derivative"));
    c.def("add_identity_gradient", &Camera::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def_prop_ro("number_band",
                  nb::overload_cast<>(&Camera::number_band, nb::const_),
                  doc("number_band"));
    c.def("_v_parameter", [](const Camera& self) -> decltype(auto) {
      if(dynamic_cast<const PyCamera*>(&self))
        return self.Camera::parameter();
      return self.parameter();
    });
    c.def(
        "_v_parameter",
        [](Camera& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyCamera*>(&self))
            self.Camera::parameter(v);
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
          [](const Camera& self) -> decltype(auto) {
            if(dynamic_cast<const PyCamera*>(&self))
              return self.Camera::parameter_with_derivative();
            return self.parameter_with_derivative();
          });
    c.def(
        "_v_parameter_with_derivative",
        [](Camera& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyCamera*>(&self))
            self.Camera::parameter_with_derivative(v);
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
                  nb::overload_cast<>(&Camera::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset", [](const Camera& self) -> decltype(auto) {
      if(dynamic_cast<const PyCamera*>(&self))
        return self.Camera::parameter_subset();
      return self.parameter_subset();
    });
    c.def(
        "_v_parameter_subset",
        [](Camera& self, const blitz::Array<double, 1>& v) {
          if(dynamic_cast<PyCamera*>(&self))
            self.Camera::parameter_subset(v);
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
          [](const Camera& self) -> decltype(auto) {
            if(dynamic_cast<const PyCamera*>(&self))
              return self.Camera::parameter_with_derivative_subset();
            return self.parameter_with_derivative_subset();
          });
    c.def(
        "_v_parameter_with_derivative_subset",
        [](Camera& self, const ArrayAd<double, 1>& v) {
          if(dynamic_cast<PyCamera*>(&self))
            self.Camera::parameter_with_derivative_subset(v);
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
        nb::overload_cast<>(&Camera::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(&Camera::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Camera>();
    cxx_python_rules_nb::register_alias<PyCamera, Camera>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SubCamera");
    nb::class_<SubCamera, Camera> c(m, "SubCamera", doc());
    c.def(nb::new_([](const std::shared_ptr<Camera>& Cam, int Start_line,
                      int Start_sample, int Number_line, int Number_sample) {
            return std::make_shared<SubCamera>(Cam, Start_line, Start_sample,
                                               Number_line, Number_sample);
          }),
          "Cam"_a, "Start_line"_a, "Start_sample"_a, "Number_line"_a,
          "Number_sample"_a);
    c.def("number_line", &SubCamera::number_line, "Band"_a, doc("number_line"));
    c.def("number_sample", &SubCamera::number_sample, "Band"_a,
          doc("number_sample"));
    c.def("frame_coordinate", &SubCamera::frame_coordinate, "Sl"_a, "Band"_a,
          doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &SubCamera::frame_coordinate_with_derivative, "Sl"_a, "Band"_a,
          doc("frame_coordinate_with_derivative"));
    c.def("sc_look_vector", &SubCamera::sc_look_vector, "F"_a, "Band"_a,
          doc("sc_look_vector"));
    c.def("sc_look_vector_with_derivative",
          &SubCamera::sc_look_vector_with_derivative, "F"_a, "Band"_a,
          doc("sc_look_vector_with_derivative"));
    c.def_prop_ro("full_camera",
                  nb::overload_cast<>(&SubCamera::full_camera, nb::const_),
                  doc("full_camera"));
    c.def_prop_ro("start_line",
                  nb::overload_cast<>(&SubCamera::start_line, nb::const_),
                  doc("start_line"));
    c.def_prop_ro("start_sample",
                  nb::overload_cast<>(&SubCamera::start_sample, nb::const_),
                  doc("start_sample"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<SubCamera>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::SimpleCamera");
    nb::class_<SimpleCamera, Camera> c(m, "SimpleCamera", doc());
    c.def(nb::new_([]() { return std::make_shared<SimpleCamera>(); }));
    c.def(nb::new_(
              [](double Beta) { return std::make_shared<SimpleCamera>(Beta); }),
          "Beta"_a);
    c.def(nb::new_([](double Beta, double Delta, double Epsilon, double Focal,
                      double Pitch_line, double Pitch_sample, int Number_line,
                      int Number_sample) {
            return std::make_shared<SimpleCamera>(Beta, Delta, Epsilon, Focal,
                                                  Pitch_line, Pitch_sample,
                                                  Number_line, Number_sample);
          }),
          "Beta"_a, "Delta"_a, "Epsilon"_a = 0, "Focal"_a = 123.8e-3,
          "Pitch_line"_a = 18e-6, "Pitch_sample"_a = 21e-6, "Number_line"_a = 1,
          "Number_sample"_a = 1504);
    c.def("number_line", &SimpleCamera::number_line, "Band"_a,
          doc("number_line"));
    c.def("number_sample", &SimpleCamera::number_sample, "Band"_a,
          doc("number_sample"));
    c.def("frame_coordinate", &SimpleCamera::frame_coordinate, "Sl"_a, "Band"_a,
          doc("frame_coordinate"));
    c.def("frame_coordinate_with_derivative",
          &SimpleCamera::frame_coordinate_with_derivative, "Sl"_a, "Band"_a,
          doc("frame_coordinate_with_derivative"));
    c.def("sc_look_vector", &SimpleCamera::sc_look_vector, "F"_a, "Band"_a,
          doc("sc_look_vector"));
    c.def("sc_look_vector_with_derivative",
          &SimpleCamera::sc_look_vector_with_derivative, "F"_a, "Band"_a,
          doc("sc_look_vector_with_derivative"));
    c.def_prop_ro("beta", nb::overload_cast<>(&SimpleCamera::beta, nb::const_),
                  doc("beta"));
    c.def_prop_ro("delta",
                  nb::overload_cast<>(&SimpleCamera::delta, nb::const_),
                  doc("delta"));
    c.def_prop_ro("epsilon",
                  nb::overload_cast<>(&SimpleCamera::epsilon, nb::const_),
                  doc("epsilon"));
    c.def_prop_ro("focal_length",
                  nb::overload_cast<>(&SimpleCamera::focal_length, nb::const_),
                  doc("focal_length"));
    c.def_prop_ro("line_pitch",
                  nb::overload_cast<>(&SimpleCamera::line_pitch, nb::const_),
                  doc("line_pitch"));
    c.def_prop_ro("sample_pitch",
                  nb::overload_cast<>(&SimpleCamera::sample_pitch, nb::const_),
                  doc("sample_pitch"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<SimpleCamera>();
  }
  {
    auto c = cxx_python_rules_nb::unhashable(
        nb::bind_vector<std::vector<std::shared_ptr<Camera>>>(
            m, "Vector_Camera", nb::dynamic_attr(),
            nb::is_weak_referenceable()));
    cxx_python_rules_nb::pickle_vector(c);
  }
}

// Python bindings for ipi.h (converted from ipi.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "ipi.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_ipi(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Ipi");
    nb::class_<Ipi> c(m, "Ipi", doc(), nb::dynamic_attr(),
                      nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<Orbit>& Orb,
                      const std::shared_ptr<Camera>& Cam, int Band,
                      const Time& Tmin, const Time& Tmax,
                      const std::shared_ptr<TimeTable>& Tt,
                      const std::shared_ptr<Refraction>& Ref,
                      const std::shared_ptr<VelocityAberration>& Vabb,
                      double Local_time_window_size, double Root_min_separation,
                      double Time_tolerance, double Max_frame_extend) {
            return std::make_shared<Ipi>(Orb, Cam, Band, Tmin, Tmax, Tt, Ref,
                                         Vabb, Local_time_window_size,
                                         Root_min_separation, Time_tolerance,
                                         Max_frame_extend);
          }),
          "Orb"_a, "Cam"_a, "Band"_a, "Tmin"_a, "Tmax"_a,
          "Tt"_a.none() = std::shared_ptr<TimeTable>(),
          "Ref"_a.none() = std::shared_ptr<Refraction>(),
          "Vabb"_a.none() = std::shared_ptr<VelocityAberration>(),
          "Local_time_window_size"_a = 5.0, "Root_min_separation"_a = 30.0,
          "Time_tolerance"_a = 1e-6, "Max_frame_extend"_a = 1000);
    c.def(
        "image_coordinate",
        [](const Ipi& self, const GroundCoordinate& Gp) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate(Gp, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gp"_a, doc("image_coordinate"));
    c.def(
        "image_coordinate_extended",
        [](const Ipi& self, const GroundCoordinate& Gp) {
          ImageCoordinate out0{};
          bool out1{};
          self.image_coordinate_extended(Gp, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gp"_a, doc("image_coordinate_extended"));
    c.def(
        "image_coordinate_with_derivative",
        [](const Ipi& self, const GroundCoordinate& Gp) {
          ImageCoordinateWithDerivative out0{};
          bool out1{};
          self.image_coordinate_with_derivative(Gp, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gp"_a, doc("image_coordinate_with_derivative"));
    c.def(
        "image_coordinate_with_derivative",
        [](const Ipi& self, const GroundCoordinate& Gp,
           const std::array<AutoDerivative<double>, 3>& Gp_with_der) {
          ImageCoordinateWithDerivative out0{};
          bool out1{};
          self.image_coordinate_with_derivative(Gp, Gp_with_der, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gp"_a, "Gp_with_der"_a, doc("image_coordinate_with_derivative"));
    c.def(
        "image_coordinate_with_derivative_extended",
        [](const Ipi& self, const GroundCoordinate& Gp,
           const std::array<AutoDerivative<double>, 3>& Gp_with_der) {
          ImageCoordinateWithDerivative out0{};
          bool out1{};
          self.image_coordinate_with_derivative_extended(Gp, Gp_with_der, out0,
                                                         out1);
          return nb::make_tuple(out0, out1);
        },
        "Gp"_a, "Gp_with_der"_a,
        doc("image_coordinate_with_derivative_extended"));
    c.def(
        "image_coordinate_with_derivative_extended",
        [](const Ipi& self, const GroundCoordinate& Gp) {
          ImageCoordinateWithDerivative out0{};
          bool out1{};
          self.image_coordinate_with_derivative_extended(Gp, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Gp"_a, doc("image_coordinate_with_derivative_extended"));
    c.def(
        "time",
        [](const Ipi& self, const GroundCoordinate& Gp) {
          Time out0{};
          FrameCoordinate out1{};
          bool out2{};
          self.time(Gp, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gp"_a, doc("time"));
    c.def(
        "time_with_derivative",
        [](const Ipi& self, const GroundCoordinate& Gp) {
          TimeWithDerivative out0{};
          FrameCoordinateWithDerivative out1{};
          bool out2{};
          self.time_with_derivative(Gp, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gp"_a, doc("time_with_derivative"));
    c.def(
        "time_with_derivative",
        [](const Ipi& self, const GroundCoordinate& Gp,
           const std::array<AutoDerivative<double>, 3>& Gp_with_der) {
          TimeWithDerivative out0{};
          FrameCoordinateWithDerivative out1{};
          bool out2{};
          self.time_with_derivative(Gp, Gp_with_der, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "Gp"_a, "Gp_with_der"_a, doc("time_with_derivative"));
    c.def("footprint", &Ipi::footprint, "D"_a, doc("footprint"));
    c.def_prop_ro("resolution_meter",
                  nb::overload_cast<>(&Ipi::resolution_meter, nb::const_),
                  doc("resolution_meter"));
    c.def_prop_rw(
        "time_acquisition_adjustment",
        nb::overload_cast<>(&Ipi::time_acquisition_adjustment, nb::const_),
        [](Ipi& self, const bool& v) { self.time_acquisition_adjustment(v); },
        doc("time_acquisition_adjustment"));
    c.def_prop_rw(
        "orbit", nb::overload_cast<>(&Ipi::orbit, nb::const_),
        [](Ipi& self, const std::shared_ptr<Orbit>& v) { self.orbit(v); },
        doc("orbit"));
    c.def_prop_rw(
        "camera", nb::overload_cast<>(&Ipi::camera, nb::const_),
        [](Ipi& self, const std::shared_ptr<Camera>& v) { self.camera(v); },
        doc("camera"));
    c.def_prop_rw(
        "time_table", nb::overload_cast<>(&Ipi::time_table, nb::const_),
        [](Ipi& self, const std::shared_ptr<TimeTable>& v) {
          self.time_table(v);
        },
        doc("time_table"));
    c.def_prop_rw(
        "refraction", nb::overload_cast<>(&Ipi::refraction, nb::const_),
        [](Ipi& self, const std::shared_ptr<Refraction>& v) {
          self.refraction(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("refraction"));
    c.def_prop_rw(
        "velocity_aberration",
        nb::overload_cast<>(&Ipi::velocity_aberration, nb::const_),
        [](Ipi& self, const std::shared_ptr<VelocityAberration>& v) {
          self.velocity_aberration(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("velocity_aberration"));
    c.def_prop_rw(
        "band", nb::overload_cast<>(&Ipi::band, nb::const_),
        [](Ipi& self, const int& v) { self.band(v); }, doc("band"));
    c.def_prop_ro("min_time", nb::overload_cast<>(&Ipi::min_time, nb::const_),
                  doc("min_time"));
    c.def_prop_ro("max_time", nb::overload_cast<>(&Ipi::max_time, nb::const_),
                  doc("max_time"));
    c.def("time_range", &Ipi::time_range, "Tmin"_a, "Tmax"_a,
          doc("time_range"));
    c.def_prop_ro("local_time_window_size",
                  nb::overload_cast<>(&Ipi::local_time_window_size, nb::const_),
                  doc("local_time_window_size"));
    c.def_prop_ro("root_min_separation",
                  nb::overload_cast<>(&Ipi::root_min_separation, nb::const_),
                  doc("root_min_separation"));
    c.def_prop_ro("time_tolerance",
                  nb::overload_cast<>(&Ipi::time_tolerance, nb::const_),
                  doc("time_tolerance"));
    c.def_prop_ro("max_frame_extend",
                  nb::overload_cast<>(&Ipi::max_frame_extend, nb::const_),
                  doc("max_frame_extend"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Ipi>();
  }
}

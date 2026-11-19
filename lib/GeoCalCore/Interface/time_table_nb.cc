// Python bindings for time_table.h (converted from time_table.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "time_table.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_time_table(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::TimeTable");
    // Not nanobind bases: WithParameter (not at offset 0 in the C++ object, which
    // nanobind needs; their methods are bound here).
    nb::class_<TimeTable> c(m, "TimeTable", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
    cxx_python_rules_nb::cxx_bases(c, {"WithParameter"});
    c.def("add_identity_gradient", &WithParameter::add_identity_gradient,
          doc("add_identity_gradient"));
    c.def("image_coordinate", &TimeTable::image_coordinate, "T"_a, "F"_a,
          doc("image_coordinate"));
    c.def("image_coordinate_with_derivative",
          &TimeTable::image_coordinate_with_derivative, "T"_a, "F"_a,
          doc("image_coordinate_with_derivative"));
    c.def(
        "time",
        [](const TimeTable& self, const ImageCoordinate& Ic) {
          Time out0{};
          FrameCoordinate out1{};
          self.time(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("time"));
    c.def(
        "time_with_derivative",
        [](const TimeTable& self, const ImageCoordinateWithDerivative& Ic) {
          TimeWithDerivative out0{};
          FrameCoordinateWithDerivative out1{};
          self.time_with_derivative(Ic, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "Ic"_a, doc("time_with_derivative"));
    c.def(
        "time_acquisition",
        [](const TimeTable& self, const Time& T, const FrameCoordinate& Fc) {
          Time out0{};
          Time out1{};
          self.time_acquisition(T, Fc, out0, out1);
          return nb::make_tuple(out0, out1);
        },
        "T"_a, "Fc"_a, doc("time_acquisition"));
    c.def_prop_ro("min_line",
                  nb::overload_cast<>(&TimeTable::min_line, nb::const_),
                  doc("min_line"));
    c.def_prop_ro("max_line",
                  nb::overload_cast<>(&TimeTable::max_line, nb::const_),
                  doc("max_line"));
    c.def_prop_ro("min_time",
                  nb::overload_cast<>(&TimeTable::min_time, nb::const_),
                  doc("min_time"));
    c.def_prop_ro("max_time",
                  nb::overload_cast<>(&TimeTable::max_time, nb::const_),
                  doc("max_time"));
    c.def("_v_parameter",
          nb::overload_cast<>(&TimeTable::parameter, nb::const_));
    c.def(
        "_v_parameter",
        [](TimeTable& self, const blitz::Array<double, 1>& v) {
          self.parameter(v);
        },
        "V"_a);
    c.def_prop_rw(
        "parameter",
        [](nb::handle self) { return self.attr("_v_parameter")(); },
        [](nb::handle self, nb::handle v) { self.attr("_v_parameter")(v); },
        doc("parameter"));
    c.def(
        "_v_parameter_with_derivative",
        nb::overload_cast<>(&TimeTable::parameter_with_derivative, nb::const_));
    c.def(
        "_v_parameter_with_derivative",
        [](TimeTable& self, const ArrayAd<double, 1>& v) {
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
                  nb::overload_cast<>(&TimeTable::parameter_name, nb::const_),
                  doc("parameter_name"));
    c.def("_v_parameter_subset",
          nb::overload_cast<>(&TimeTable::parameter_subset, nb::const_));
    c.def(
        "_v_parameter_subset",
        [](TimeTable& self, const blitz::Array<double, 1>& v) {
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
          nb::overload_cast<>(&TimeTable::parameter_with_derivative_subset,
                              nb::const_));
    c.def(
        "_v_parameter_with_derivative_subset",
        [](TimeTable& self, const ArrayAd<double, 1>& v) {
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
        nb::overload_cast<>(&TimeTable::parameter_name_subset, nb::const_),
        doc("parameter_name_subset"));
    c.def_prop_ro("parameter_mask",
                  nb::overload_cast<>(&TimeTable::parameter_mask, nb::const_),
                  doc("parameter_mask"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<TimeTable>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ConstantSpacingTimeTable");
    nb::class_<ConstantSpacingTimeTable, TimeTable> c(
        m, "ConstantSpacingTimeTable", doc());
    c.def(nb::new_([](const Time& Min_time, const Time& Max_time,
                      double Time_space) {
            return std::make_shared<ConstantSpacingTimeTable>(
                Min_time, Max_time, Time_space);
          }),
          "Min_time"_a, "Max_time"_a, "Time_space"_a = 40.8e-3);
    c.def("image_coordinate", &ConstantSpacingTimeTable::image_coordinate,
          "T"_a, "F"_a, doc("image_coordinate"));
    c.def_prop_ro(
        "time_space",
        nb::overload_cast<>(&ConstantSpacingTimeTable::time_space, nb::const_),
        doc("time_space"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ConstantSpacingTimeTable>();
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::ConstantSpacingFrameletTimeTable");
    nb::class_<ConstantSpacingFrameletTimeTable, TimeTable> c(
        m, "ConstantSpacingFrameletTimeTable", doc());
    c.def(nb::new_([](const Time& Min_time, const Time& Max_time,
                      int Framelet_size, double Time_space) {
            return std::make_shared<ConstantSpacingFrameletTimeTable>(
                Min_time, Max_time, Framelet_size, Time_space);
          }),
          "Min_time"_a, "Max_time"_a, "Framelet_size"_a, "Time_space"_a);
    c.def("image_coordinate",
          &ConstantSpacingFrameletTimeTable::image_coordinate, "T"_a, "F"_a,
          doc("image_coordinate"));
    c.def_prop_ro(
        "time_space",
        nb::overload_cast<>(&ConstantSpacingFrameletTimeTable::time_space,
                            nb::const_),
        doc("time_space"));
    c.def_prop_ro(
        "framelet_size",
        nb::overload_cast<>(&ConstantSpacingFrameletTimeTable::framelet_size,
                            nb::const_),
        doc("framelet_size"));
    c.def_prop_ro(
        "number_framelet",
        nb::overload_cast<>(&ConstantSpacingFrameletTimeTable::number_framelet,
                            nb::const_),
        doc("number_framelet"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<ConstantSpacingFrameletTimeTable>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::MeasuredTimeTable");
    nb::class_<MeasuredTimeTable, TimeTable> c(m, "MeasuredTimeTable", doc());
    c.def(nb::new_([](const std::vector<Time>& Time_list, int Min_line) {
            return std::make_shared<MeasuredTimeTable>(Time_list, Min_line);
          }),
          "Time_list"_a, "Min_line"_a = 0);
    c.def("image_coordinate", &MeasuredTimeTable::image_coordinate, "T"_a,
          "F"_a, doc("image_coordinate"));
    c.def("time_list", &MeasuredTimeTable::time_list, "i"_a, doc("time_list"));
    c.def_prop_ro(
        "size_time_list",
        nb::overload_cast<>(&MeasuredTimeTable::size_time_list, nb::const_),
        doc("size_time_list"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<MeasuredTimeTable>();
  }
}

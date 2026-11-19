// Python bindings for rsm_id.h, image_ground_connection.h, coordinate_converter.h (converted from rsm_id.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rsm_id.h"
#include "image_ground_connection.h"
#include "coordinate_converter.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rsm_id(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmIdTiming");
    nb::class_<RsmIdTiming> c(m, "RsmIdTiming", doc(), nb::dynamic_attr(),
                              nb::is_weak_referenceable());
    c.def(nb::new_([](int Number_row_acquired_simulatenously,
                      int Number_col_acquired_simulatenously,
                      double Time_betweeen_adjacent_row_group,
                      double Time_betweeen_adjacent_col_group) {
            return std::make_shared<RsmIdTiming>(
                Number_row_acquired_simulatenously,
                Number_col_acquired_simulatenously,
                Time_betweeen_adjacent_row_group,
                Time_betweeen_adjacent_col_group);
          }),
          "Number_row_acquired_simulatenously"_a,
          "Number_col_acquired_simulatenously"_a,
          "Time_betweeen_adjacent_row_group"_a,
          "Time_betweeen_adjacent_col_group"_a);
    c.def_prop_rw(
        "number_row_acquired_simultaneously",
        nb::overload_cast<>(&RsmIdTiming::number_row_acquired_simultaneously,
                            nb::const_),
        [](RsmIdTiming& self, const int& v) {
          self.number_row_acquired_simultaneously(v);
        },
        doc("number_row_acquired_simultaneously"));
    c.def_prop_rw(
        "number_col_acquired_simultaneously",
        nb::overload_cast<>(&RsmIdTiming::number_col_acquired_simultaneously,
                            nb::const_),
        [](RsmIdTiming& self, const int& v) {
          self.number_col_acquired_simultaneously(v);
        },
        doc("number_col_acquired_simultaneously"));
    c.def_prop_rw(
        "time_between_adjacent_row_group",
        nb::overload_cast<>(&RsmIdTiming::time_between_adjacent_row_group,
                            nb::const_),
        [](RsmIdTiming& self, const double& v) {
          self.time_between_adjacent_row_group(v);
        },
        doc("time_between_adjacent_row_group"));
    c.def_prop_rw(
        "time_between_adjacent_col_group",
        nb::overload_cast<>(&RsmIdTiming::time_between_adjacent_col_group,
                            nb::const_),
        [](RsmIdTiming& self, const double& v) {
          self.time_between_adjacent_col_group(v);
        },
        doc("time_between_adjacent_col_group"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmIdTiming>();
  }
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RsmId");
    nb::class_<RsmId> c(m, "RsmId", doc(), nb::dynamic_attr(),
                        nb::is_weak_referenceable());
    c.def(nb::new_([](const std::shared_ptr<RsmBase>& Base,
                      const std::shared_ptr<CoordinateConverter>& Cconv) {
            return std::make_shared<RsmId>(Base, Cconv);
          }),
          "Base"_a, "Cconv"_a);
    c.def("in_ground_domain", &RsmId::in_ground_domain, "Gc"_a,
          doc("in_ground_domain"));
    c.def("tre_string", &RsmId::tre_string, doc("tre_string"));
    c.def_static("read_tre_string", &RsmId::read_tre_string, "Tre_in"_a,
                 doc("read_tre_string"));
    c.def_prop_rw(
        "coordinate_converter",
        nb::overload_cast<>(&RsmId::coordinate_converter, nb::const_),
        [](RsmId& self, const std::shared_ptr<CoordinateConverter>& v) {
          self.coordinate_converter(v);
        },
        doc("coordinate_converter"));
    c.def_prop_rw(
        "image_identifier",
        nb::overload_cast<>(&RsmId::image_identifier, nb::const_),
        [](RsmId& self, const std::string& v) { self.image_identifier(v); },
        doc("image_identifier"));
    c.def_prop_rw(
        "rsm_support_data_edition",
        nb::overload_cast<>(&RsmId::rsm_support_data_edition, nb::const_),
        [](RsmId& self, const std::string& v) {
          self.rsm_support_data_edition(v);
        },
        doc("rsm_support_data_edition"));
    c.def_prop_rw(
        "image_sequence_identifier",
        nb::overload_cast<>(&RsmId::image_sequence_identifier, nb::const_),
        [](RsmId& self, const std::string& v) {
          self.image_sequence_identifier(v);
        },
        doc("image_sequence_identifier"));
    c.def_prop_rw(
        "sensor_identifier",
        nb::overload_cast<>(&RsmId::sensor_identifier, nb::const_),
        [](RsmId& self, const std::string& v) { self.sensor_identifier(v); },
        doc("sensor_identifier"));
    c.def_prop_rw(
        "sensor_type", nb::overload_cast<>(&RsmId::sensor_type, nb::const_),
        [](RsmId& self, const std::string& v) { self.sensor_type(v); },
        doc("sensor_type"));
    c.def_prop_rw(
        "image_acquistion_time",
        nb::overload_cast<>(&RsmId::image_acquistion_time, nb::const_),
        [](RsmId& self, const std::shared_ptr<Time>& v) {
          self.image_acquistion_time(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("image_acquistion_time"));
    c.def_prop_rw(
        "timing", nb::overload_cast<>(&RsmId::timing, nb::const_),
        [](RsmId& self, const std::shared_ptr<RsmIdTiming>& v) {
          self.timing(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("timing"));
    c.def_prop_rw(
        "ground_domain_vertex",
        nb::overload_cast<>(&RsmId::ground_domain_vertex, nb::const_),
        [](RsmId& self,
           const std::vector<std::shared_ptr<GroundCoordinate>>& v) {
          self.ground_domain_vertex(v);
        },
        doc("ground_domain_vertex"));
    c.def_prop_rw(
        "ground_reference_point",
        nb::overload_cast<>(&RsmId::ground_reference_point, nb::const_),
        [](RsmId& self, const std::shared_ptr<GroundCoordinate>& v) {
          self.ground_reference_point(v);
        },
        nb::for_setter(nb::arg("value").none()), doc("ground_reference_point"));
    c.def_prop_rw(
        "full_number_line",
        nb::overload_cast<>(&RsmId::full_number_line, nb::const_),
        [](RsmId& self, const std::optional<int>& v) {
          self.full_number_line(v);
        },
        doc("full_number_line"));
    c.def_prop_rw(
        "full_number_sample",
        nb::overload_cast<>(&RsmId::full_number_sample, nb::const_),
        [](RsmId& self, const std::optional<int>& v) {
          self.full_number_sample(v);
        },
        doc("full_number_sample"));
    c.def_prop_rw(
        "min_line", nb::overload_cast<>(&RsmId::min_line, nb::const_),
        [](RsmId& self, const int& v) { self.min_line(v); }, doc("min_line"));
    c.def_prop_rw(
        "min_sample", nb::overload_cast<>(&RsmId::min_sample, nb::const_),
        [](RsmId& self, const int& v) { self.min_sample(v); },
        doc("min_sample"));
    c.def_prop_rw(
        "max_line", nb::overload_cast<>(&RsmId::max_line, nb::const_),
        [](RsmId& self, const int& v) { self.max_line(v); }, doc("max_line"));
    c.def_prop_rw(
        "max_sample", nb::overload_cast<>(&RsmId::max_sample, nb::const_),
        [](RsmId& self, const int& v) { self.max_sample(v); },
        doc("max_sample"));
    c.def_prop_rw(
        "naif_code", nb::overload_cast<>(&RsmId::naif_code, nb::const_),
        [](RsmId& self, const int& v) { self.naif_code(v); }, doc("naif_code"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<RsmId>();
  }
}

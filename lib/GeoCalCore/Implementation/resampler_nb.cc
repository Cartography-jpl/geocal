// Python bindings for resampler.h, image_ground_connection.h (converted from resampler.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "resampler.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_resampler(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Resampler");
    nb::class_<Resampler> c(m, "Resampler", doc(), nb::dynamic_attr(),
                            nb::is_weak_referenceable());
    // The constructors and resample_field run on the ThreadPool and can
    // take a while, so they release the GIL. A RasterImage argument (which
    // may be a python CalcRaster) is read in this thread before the
    // workers start, and the workers don't call python; if one did, the
    // trampoline takes the GIL itself.
    c.def(
        nb::new_([](const std::shared_ptr<RasterImage>& X_coor,
                    const std::shared_ptr<RasterImage>& Y_coor,
                    const MapInfo& Mi, int Num_sub_pixel, bool Exactly_match_mi,
                    double Fill_value_threshold, int Number_task) {
          return std::make_shared<Resampler>(X_coor, Y_coor, Mi, Num_sub_pixel,
                                             Exactly_match_mi,
                                             Fill_value_threshold, Number_task);
        }),
        "X_coor"_a, "Y_coor"_a, "Mi"_a, "Num_sub_pixel"_a = 2,
        "Exactly_match_mi"_a = false,
        "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
        "Number_task"_a = -1, nb::call_guard<nb::gil_scoped_release>());
    c.def(
        nb::new_([](const blitz::Array<double, 2>& X_coor_interpolated,
                    const blitz::Array<double, 2>& Y_coor_interpolated,
                    const MapInfo& Mi, int Num_sub_pixel, bool Exactly_match_mi,
                    double Fill_value_threshold, int Number_task) {
          return std::make_shared<Resampler>(
              X_coor_interpolated, Y_coor_interpolated, Mi, Num_sub_pixel,
              Exactly_match_mi, Fill_value_threshold, Number_task);
        }),
        "X_coor_interpolated"_a, "Y_coor_interpolated"_a, "Mi"_a,
        "Num_sub_pixel"_a = 2, "Exactly_match_mi"_a = false,
        "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
        "Number_task"_a = -1, nb::call_guard<nb::gil_scoped_release>());
    c.def_static(
        "create_from_lat_lon", &Resampler::create_from_lat_lon, "Latitude"_a,
        "Longitude"_a, "Mi"_a, "Num_sub_pixel"_a, "Boundary"_a = 1,
        "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
        "Number_task"_a = -1, nb::call_guard<nb::gil_scoped_release>(),
        doc("create_from_lat_lon"));
    c.def("clear", &Resampler::clear, doc("clear"));
    c.def_static(
        "determine_range",
        [](const blitz::Array<double, 2>& X_coor_interpolated,
           const blitz::Array<double, 2>& Y_coor_interpolated,
           const MapInfo& Mi, int Num_sub_pixel, double Fill_value_threshold) {
          int out0{};
          int out1{};
          int out2{};
          int out3{};
          {
            // Runs on the ThreadPool, so it releases the GIL (no python
            // here). The tuple below needs it back.
            nb::gil_scoped_release release;
            Resampler::determine_range(X_coor_interpolated, Y_coor_interpolated,
                                       Mi, Num_sub_pixel, out0, out1, out2,
                                       out3, Fill_value_threshold);
          }
          return nb::make_tuple(out0, out1, out2, out3);
        },
        "X_coor_interpolated"_a, "Y_coor_interpolated"_a, "Mi"_a,
        "Num_sub_pixel"_a,
        "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
        doc("determine_range"));
    c.def_static("max_step_ratio",
                 nb::overload_cast<>(&Resampler::max_step_ratio),
                 doc("max_step_ratio"));
    c.def_static("set_max_step_ratio", &Resampler::set_max_step_ratio, "V"_a,
                 doc("set_max_step_ratio"));
    c.def("empty_resample",
          nb::overload_cast<>(&Resampler::empty_resample, nb::const_),
          doc("empty_resample"));
    c.def("empty_resample",
          nb::overload_cast<const std::shared_ptr<RasterImage>&, double>(
              &Resampler::empty_resample, nb::const_),
          "Data"_a,
          "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
          doc("empty_resample"));
    c.def("empty_resample",
          nb::overload_cast<const blitz::Array<double, 2>&, double>(
              &Resampler::empty_resample, nb::const_),
          "Data"_a,
          "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
          doc("empty_resample"));
    c.def("resample_field",
          nb::overload_cast<const std::shared_ptr<RasterImage>&, double, bool,
                            double, bool, double, int>(
              &Resampler::resample_field, nb::const_),
          "Data"_a, "Scale_data"_a = 1.0, "Negative_to_zero"_a = false,
          "Fill_value"_a = 0.0, "Use_smallest_ic"_a = false,
          "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
          "Number_task"_a = -1, nb::call_guard<nb::gil_scoped_release>(),
          doc("resample_field"));
    c.def("resample_field",
          nb::overload_cast<const blitz::Array<double, 2>&, double, bool,
                            double, bool, double, int>(
              &Resampler::resample_field, nb::const_),
          "Data"_a, "Scale_data"_a = 1.0, "Negative_to_zero"_a = false,
          "Fill_value"_a = 0.0, "Use_smallest_ic"_a = false,
          "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
          "Number_task"_a = -1, nb::call_guard<nb::gil_scoped_release>(),
          doc("resample_field"));
    c.def("resample_field",
          nb::overload_cast<const std::string&,
                            const std::shared_ptr<RasterImage>&, double,
                            const std::string&, bool, double, double>(
              &Resampler::resample_field, nb::const_),
          "Fname"_a, "Data"_a, "Scale_data"_a = 1.0, "File_type"_a = "REAL",
          "Negative_to_zero"_a = false, "Fill_value"_a = 0.0,
          "Fill_value_threshold"_a = std::numeric_limits<double>::lowest(),
          nb::call_guard<nb::gil_scoped_release>(), doc("resample_field"));
    c.def(
        "map_values",
        [](const Resampler& self, const Dem& d) {
          blitz::Array<double, 2> out0{};
          blitz::Array<double, 2> out1{};
          blitz::Array<double, 2> out2{};
          self.map_values(d, out0, out1, out2);
          return nb::make_tuple(out0, out1, out2);
        },
        "d"_a, doc("map_values"));
    c.def_prop_ro("map_info",
                  nb::overload_cast<>(&Resampler::map_info, nb::const_),
                  doc("map_info"));
    c.def_prop_ro("number_sub_pixel",
                  nb::overload_cast<>(&Resampler::number_sub_pixel, nb::const_),
                  doc("number_sub_pixel"));
    c.def_prop_ro("data_index",
                  nb::overload_cast<>(&Resampler::data_index, nb::const_),
                  doc("data_index"));
    c.def_prop_ro("swath_line_start",
                  nb::overload_cast<>(&Resampler::swath_line_start, nb::const_),
                  doc("swath_line_start"));
    c.def_prop_ro(
        "swath_number_line",
        nb::overload_cast<>(&Resampler::swath_number_line, nb::const_),
        doc("swath_number_line"));
    c.def_prop_ro(
        "swath_sample_start",
        nb::overload_cast<>(&Resampler::swath_sample_start, nb::const_),
        doc("swath_sample_start"));
    c.def_prop_ro(
        "swath_number_sample",
        nb::overload_cast<>(&Resampler::swath_number_sample, nb::const_),
        doc("swath_number_sample"));
    c.def_prop_ro("has_swath_range",
                  nb::overload_cast<>(&Resampler::has_swath_range, nb::const_),
                  doc("has_swath_range"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    // line_range, sample_range (resampler.i's %pythoncode):
    // python/geocal/binding_extension.py.
    cxx_python_rules_nb::register_type<Resampler>();
  }
}

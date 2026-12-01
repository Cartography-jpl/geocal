// Python bindings for geocal_rpc.h, image_ground_connection.h (converted from geocal_rpc.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "geocal_rpc.h"
#include "image_ground_connection.h"
#include "rational_fit.h"
#include <nanobind/stl/optional.h>
#include <optional>
#include <set>

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_geocal_rpc(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::Rpc");
    nb::class_<Rpc> c(m, "Rpc", doc(), nb::dynamic_attr(),
                      nb::is_weak_referenceable());
    // SWIG's implicit default constructor (the .i declares none).
    c.def(nb::new_([]() { return std::make_shared<Rpc>(); }));
    nb::enum_<Rpc::RpcType>(c, "RpcType", nb::is_arithmetic())
        .value("RPC_A", Rpc::RPC_A)
        .value("RPC_B", Rpc::RPC_B)
        .export_values();
    c.def(nb::new_([](const Rpc& V) { return std::make_shared<Rpc>(V); }),
          "V"_a);
    c.def("resolution_meter", &Rpc::resolution_meter, "D"_a,
          doc("resolution_meter"));
    // Blunder is an output (the indexes of the points found to be
    // blunders). A std::set<int>& has no caster, so we take a python
    // set, fill it in place (as the C++ does), and return it too (so
    // it can be left out).
    c.def(
        "fit",
        [](Rpc& Self, const std::vector<std::shared_ptr<GroundCoordinate>>& Gc,
           const std::vector<ImageCoordinate>& Ic,
           const std::vector<double>& Line_sigma,
           const std::vector<double>& Sample_sigma,
           std::optional<nb::set> Blunder, double Blunder_threshold,
           double Chisq_threshold, bool Blunder_detect) -> nb::set {
          std::set<int> b;
          Self.fit(Gc, Ic, Line_sigma, Sample_sigma, b, Blunder_threshold,
                   Chisq_threshold, Blunder_detect);
          nb::set res = (Blunder ? *Blunder : nb::set());
          res.clear();
          for(int i : b)
            res.add(i);
          return res;
        },
        "Gc"_a, "Ic"_a, "Line_sigma"_a, "Sample_sigma"_a,
        "Blunder"_a = nb::none(), "Blunder_threshold"_a = 3,
        "Chisq_threshold"_a = 0.8, "Blunder_detect"_a = true, doc("fit"));
    c.def_ro_static("denominator_tolerance", &Rpc::denominator_tolerance);
    c.def("fit_all", &Rpc::fit_all, "Line"_a, "Sample"_a, "Latitude"_a,
          "Longitude"_a, "Height"_a, doc("fit_all"));
    c.def("fit_conditioning", &Rpc::fit_conditioning, "Line"_a, "Sample"_a,
          "Latitude"_a, "Longitude"_a, "Height"_a, "Regularized"_a = false,
          doc("fit_conditioning"));
    c.def_static(
        "generate_rpc",
        [](const std::shared_ptr<ImageGroundConnection>& Igc, double Min_height,
           double Max_height, int Nln, int Nsmp, int Nheight,
           bool Skip_masked_point, bool Ignore_error,
           std::optional<double> Max_error) -> decltype(auto) {
          return Rpc::generate_rpc(*Igc, Min_height, Max_height, Nln, Nsmp,
                                   Nheight, Skip_masked_point, Ignore_error,
                                   Max_error);
        },
        "Igc"_a, "Min_height"_a, "Max_height"_a, "Nln"_a = 20, "Nsmp"_a = 20,
        "Nheight"_a = 20, "Skip_masked_point"_a = false,
        "Ignore_error"_a = false, "Max_error"_a = nb::none(),
        doc("generate_rpc"));
    c.def("ground_coordinate",
          nb::overload_cast<const ImageCoordinate&, const Dem&>(
              &Rpc::ground_coordinate, nb::const_),
          "Ic"_a, "D"_a, doc("ground_coordinate"));
    c.def("ground_coordinate",
          nb::overload_cast<const ImageCoordinate&, double>(
              &Rpc::ground_coordinate, nb::const_),
          "Ic"_a, "Height"_a, doc("ground_coordinate"));
    // image_coordinate also has a member template (the blitz array
    // versions below), so nb::overload_cast can't pick these: name them
    // by type.
    ImageCoordinate (Rpc::*ic_gc)(const GroundCoordinate&) const =
        &Rpc::image_coordinate;
    ImageCoordinate (Rpc::*ic_llh)(double, double, double) const =
        &Rpc::image_coordinate;
    c.def("image_coordinate", ic_gc, "Gc"_a, doc("image_coordinate"));
    c.def("image_coordinate", ic_llh, "Latitude"_a, "Longitude"_a,
          "Height_ellipsoid"_a, doc("image_coordinate"));
    c.def("image_coordinate", &Rpc::image_coordinate<1>, "Latitude"_a,
          "Longitude"_a, "Height_ellipsoid"_a, doc("image_coordinate"));
    c.def("image_coordinate", &Rpc::image_coordinate<2>, "Latitude"_a,
          "Longitude"_a, "Height_ellipsoid"_a, doc("image_coordinate"));
    c.def("image_coordinate", &Rpc::image_coordinate<3>, "Latitude"_a,
          "Longitude"_a, "Height_ellipsoid"_a, doc("image_coordinate"));
    c.def("image_coordinate_jac_parm",
          nb::overload_cast<const GroundCoordinate&>(
              &Rpc::image_coordinate_jac_parm, nb::const_),
          "Gc"_a, doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac_parm",
          nb::overload_cast<double, double, double>(
              &Rpc::image_coordinate_jac_parm, nb::const_),
          "Latitude"_a, "Longitude"_a, "Height_ellipsoid"_a,
          doc("image_coordinate_jac_parm"));
    c.def("image_coordinate_jac", &Rpc::image_coordinate_jac, "Latitude"_a,
          "Longitude"_a, "Height_ellipsoid"_a, doc("image_coordinate_jac"));
    c.def("rpc_project", &Rpc::rpc_project, "Res"_a, "Img"_a, "D"_a,
          "Line_scale"_a = 1, "Sample_scale"_a = 1, doc("rpc_project"));
    c.def("rpc_type_a", &Rpc::rpc_type_a, doc("rpc_type_a"));
    c.def("rpc_type_b", &Rpc::rpc_type_b, doc("rpc_type_b"));
    c.def_prop_rw(
        "line_denominator",
        [](const Rpc& self) { return self.line_denominator; },
        [](Rpc& self, nb::handle v) {
          self.line_denominator =
              cxx_python_rules_nb::to_std_array<double, 20>(v);
        },
        doc("line_denominator"));
    c.def_prop_rw(
        "line_numerator", [](const Rpc& self) { return self.line_numerator; },
        [](Rpc& self, nb::handle v) {
          self.line_numerator =
              cxx_python_rules_nb::to_std_array<double, 20>(v);
        },
        doc("line_numerator"));
    c.def_prop_rw(
        "sample_denominator",
        [](const Rpc& self) { return self.sample_denominator; },
        [](Rpc& self, nb::handle v) {
          self.sample_denominator =
              cxx_python_rules_nb::to_std_array<double, 20>(v);
        },
        doc("sample_denominator"));
    c.def_prop_rw(
        "sample_numerator",
        [](const Rpc& self) { return self.sample_numerator; },
        [](Rpc& self, nb::handle v) {
          self.sample_numerator =
              cxx_python_rules_nb::to_std_array<double, 20>(v);
        },
        doc("sample_numerator"));
    c.def_prop_rw(
        "fit_line_numerator",
        [](const Rpc& self) { return self.fit_line_numerator; },
        [](Rpc& self, nb::handle v) {
          self.fit_line_numerator =
              cxx_python_rules_nb::to_std_array<bool, 20>(v);
        },
        doc("fit_line_numerator"));
    c.def_prop_rw(
        "fit_sample_numerator",
        [](const Rpc& self) { return self.fit_sample_numerator; },
        [](Rpc& self, nb::handle v) {
          self.fit_sample_numerator =
              cxx_python_rules_nb::to_std_array<bool, 20>(v);
        },
        doc("fit_sample_numerator"));
    c.def_prop_rw(
        "naif_code", nb::overload_cast<>(&Rpc::naif_code, nb::const_),
        [](Rpc& self, const int& v) { self.naif_code(v); }, doc("naif_code"));
    c.def_rw("rpc_type", &Rpc::rpc_type);
    c.def_rw("error_bias", &Rpc::error_bias);
    c.def_rw("error_random", &Rpc::error_random);
    c.def_rw("height_offset", &Rpc::height_offset);
    c.def_rw("height_scale", &Rpc::height_scale);
    c.def_rw("latitude_offset", &Rpc::latitude_offset);
    c.def_rw("latitude_scale", &Rpc::latitude_scale);
    c.def_rw("longitude_offset", &Rpc::longitude_offset);
    c.def_rw("longitude_scale", &Rpc::longitude_scale);
    c.def_rw("line_offset", &Rpc::line_offset);
    c.def_rw("line_scale", &Rpc::line_scale);
    c.def_rw("sample_offset", &Rpc::sample_offset);
    c.def_rw("sample_scale", &Rpc::sample_scale);
    c.def_rw("coordinate_converter", &Rpc::coordinate_converter);
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<Rpc>();
  }
}

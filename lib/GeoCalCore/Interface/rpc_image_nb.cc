// Python bindings for rpc_image.h, image_ground_connection.h (converted from rpc_image.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "rpc_image.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_rpc_image(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::RpcImage");
    nb::class_<RpcImage, RasterImageVariable> c(m, "RpcImage", doc());
    c.def(nb::new_([](const std::shared_ptr<RasterImage> & Raw_img, const Rpc & R, const std::shared_ptr<Dem> & D, const MapInfo & Mi, int Avg_fact) { return std::make_shared<RpcImage>(Raw_img, R, D, Mi, Avg_fact); }), "Raw_img"_a, "R"_a, "D"_a, "Mi"_a, "Avg_fact"_a = -1);
    c.def("map_info_bounding", &RpcImage::map_info_bounding, doc("map_info_bounding"));
    c.def("map_info_bounding_update", &RpcImage::map_info_bounding_update, doc("map_info_bounding_update"));
    c.def("fit", &RpcImage::fit, "Ref_img"_a, "Max_diff"_a = 1000, "M"_a = CombinedGroundMask(), "Fd"_a = ForstnerFeatureDetector(), "Coarse_im"_a = CcorrMatcher(), "Fine_im"_a = CcorrLsmMatcher(), "Match_search"_a = 15, "Feature_grid_space"_a = 15, "Blunder_threshold"_a = 3, "Chisq_threshold"_a = 0.8, "Blunder_detect"_a = true, doc("fit"));
    c.def("reference_image_ground_point", &RpcImage::reference_image_ground_point, doc("reference_image_ground_point"));
    c.def("new_image_ground_point", &RpcImage::new_image_ground_point, doc("new_image_ground_point"));
    c.def("distance_new_and_reference", &RpcImage::distance_new_and_reference, doc("distance_new_and_reference"));
    c.def("blunder", &RpcImage::blunder, doc("blunder"));
    c.def("failed_ground_point", &RpcImage::failed_ground_point, doc("failed_ground_point"));
    c.def("image_match_diagnostic", &RpcImage::image_match_diagnostic, doc("image_match_diagnostic"));
    c.def_prop_ro("dem", nb::overload_cast<>(&RpcImage::dem_ptr, nb::const_), doc("dem_ptr"));
    c.def_prop_ro("raw_image", nb::overload_cast<>(&RpcImage::raw_image_ptr, nb::const_), doc("raw_image_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::register_type<RpcImage>();
  }
}

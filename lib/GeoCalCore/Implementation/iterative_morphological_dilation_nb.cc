// Python bindings for iterative_morphological_dilation.h (converted from iterative_morphological_dilation.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "iterative_morphological_dilation.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

void init_iterative_morphological_dilation(nb::module_& m)
{
  {
    // A plain struct nested in IterativeMorphologicalDilation (not a
    // GenericObject), read only: what frontier_pixel_find returns (its
    // iterator member isn't bound). The SWIG .i gave it a constructor the
    // C++ doesn't have.
    using FrontierPixel = IterativeMorphologicalDilation::FrontierPixel;
    nb::class_<FrontierPixel> c(m, "FrontierPixel", nb::dynamic_attr(),
                                nb::is_weak_referenceable());
    c.def_ro("i", &FrontierPixel::i);
    c.def_ro("j", &FrontierPixel::j);
    c.def_ro("count", &FrontierPixel::count);
  }
  {
    const auto doc =
        cxx_python_rules_nb::docs("GeoCal::IterativeMorphologicalDilation");
    nb::class_<IterativeMorphologicalDilation> c(
        m, "IterativeMorphologicalDilation", doc(), nb::dynamic_attr(),
        nb::is_weak_referenceable());
    nb::enum_<IterativeMorphologicalDilation::FrontierFillOrder>(
        c, "FrontierFillOrder", nb::is_arithmetic())
        .value("C_ORDER", IterativeMorphologicalDilation::C_ORDER)
        .value("RANDOM_ORDER", IterativeMorphologicalDilation::RANDOM_ORDER)
        .value("MOST_NEIGHBORS_FIRST",
               IterativeMorphologicalDilation::MOST_NEIGHBORS_FIRST)
        .export_values();
    nb::enum_<IterativeMorphologicalDilation::PredictionType>(
        c, "PredictionType", nb::is_arithmetic())
        .value("FLAT_WEIGHTED_AVERAGE",
               IterativeMorphologicalDilation::FLAT_WEIGHTED_AVERAGE)
        .value("GAUSSIAN_WEIGHTED_AVERAGE",
               IterativeMorphologicalDilation::GAUSSIAN_WEIGHTED_AVERAGE)
        .value("NEIGBORHOOD_MEDIAN",
               IterativeMorphologicalDilation::NEIGBORHOOD_MEDIAN)
        .export_values();
    c.def(
        nb::new_(
            [](const blitz::Array<double, 2>& Image,
               const blitz::Array<bool, 2>& Mask, int Window_size, double Sigma,
               IterativeMorphologicalDilation::PredictionType Prediction_type,
               IterativeMorphologicalDilation::FrontierFillOrder
                   Frontier_fill_order) {
              return std::make_shared<IterativeMorphologicalDilation>(
                  Image, Mask, Window_size, Sigma, Prediction_type,
                  Frontier_fill_order);
            }),
        "Image"_a, "Mask"_a, "Window_size"_a = 3, "Sigma"_a = -1,
        "Prediction_type"_a =
            IterativeMorphologicalDilation::GAUSSIAN_WEIGHTED_AVERAGE,
        "Frontier_fill_order"_a = IterativeMorphologicalDilation::RANDOM_ORDER);
    c.def_static("set_random_seed",
                 &IterativeMorphologicalDilation::set_random_seed, "S"_a,
                 doc("set_random_seed"));
    c.def("random_seed", &IterativeMorphologicalDilation::random_seed, "S"_a,
          doc("random_seed"));
    c.def("fill_missing_data",
          &IterativeMorphologicalDilation::fill_missing_data,
          doc("fill_missing_data"));
    c.def("predicted_value", &IterativeMorphologicalDilation::predicted_value,
          "i"_a, "j"_a, doc("predicted_value"));
    c.def("frontier_pixel_find",
          &IterativeMorphologicalDilation::frontier_pixel_find, "num"_a,
          doc("frontier_pixel_find"));
    c.def_prop_ro(
        "filled_image",
        nb::overload_cast<>(&IterativeMorphologicalDilation::filled_image,
                            nb::const_),
        doc("filled_image"));
    c.def_prop_ro("filled_mask",
                  nb::overload_cast<>(
                      &IterativeMorphologicalDilation::filled_mask, nb::const_),
                  doc("filled_mask"));
    c.def_prop_ro("kernel",
                  nb::overload_cast<>(&IterativeMorphologicalDilation::kernel,
                                      nb::const_),
                  doc("kernel"));
    c.def_prop_ro(
        "frontier_fill_order",
        nb::overload_cast<>(
            &IterativeMorphologicalDilation::frontier_fill_order, nb::const_),
        doc("frontier_fill_order"));
    c.def_prop_ro(
        "iteration_count",
        nb::overload_cast<>(&IterativeMorphologicalDilation::iteration_count,
                            nb::const_),
        doc("iteration_count"));
    c.def_prop_ro("window_size",
                  nb::overload_cast<>(
                      &IterativeMorphologicalDilation::window_size, nb::const_),
                  doc("window_size"));
    c.def_prop_ro(
        "sigma",
        nb::overload_cast<>(&IterativeMorphologicalDilation::sigma, nb::const_),
        doc("sigma"));
    c.def_prop_ro(
        "prediction_type",
        nb::overload_cast<>(&IterativeMorphologicalDilation::prediction_type,
                            nb::const_),
        doc("prediction_type"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<IterativeMorphologicalDilation>();
  }
}

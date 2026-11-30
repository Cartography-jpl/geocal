// Python bindings for calc_raster_multi_band.h, image_ground_connection.h (converted from calc_raster_multi_band.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "calc_raster_multi_band.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
class PyCalcRasterMultiBand : public CalcRasterMultiBand {
public:
  NB_TRAMPOLINE(CalcRasterMultiBand);
  PyCalcRasterMultiBand() : CalcRasterMultiBand() {}
  // By hand: the protected constructors and calc (see calc_raster_nb.cc).
  PyCalcRasterMultiBand(const RasterImage& Img, int Nband,
                        int Number_tile_line = -1, int Number_tile_sample = -1,
                        int Number_tile = 4)
    : CalcRasterMultiBand(Img, Nband, Number_tile_line, Number_tile_sample,
                          Number_tile)
  {
  }
  PyCalcRasterMultiBand(int Nline, int Nsamp, int Nband,
                        int Number_tile_line = -1, int Number_tile_sample = -1,
                        int Number_tile = 4)
    : CalcRasterMultiBand(Nline, Nsamp, Nband, Number_tile_line,
                          Number_tile_sample, Number_tile)
  {
  }
  PyCalcRasterMultiBand(const MapInfo& Mi, int Nband, int Number_tile_line = -1,
                        int Number_tile_sample = -1, int Number_tile = 4)
    : CalcRasterMultiBand(Mi, Nband, Number_tile_line, Number_tile_sample,
                          Number_tile)
  {
  }
  // A python subclass keeps the old protocol: calc(lstart, sstart)
  // fills self.data, which is the array to fill during the call.
  void calc(int Lstart, int Sstart, blitz::Array<double, 3>& Res) const override
  {
    // Saved and put back on the way out, so a calc that reads its own
    // object (a nested calc) doesn't leave this one with the wrong (or
    // an empty) data.
    blitz::Array<double, 3> saved;
    saved.reference(python_data_);
    python_data_.reference(Res);
    try {
      constexpr uint64_t nb_hash = nanobind::detail::str_hash("calc");
      nanobind::detail::ticket nb_ticket(nb_trampoline, "calc", nb_hash, true);
      nb_trampoline.base().attr(nb_ticket.key)(Lstart, Sstart);
    } catch(...) {
      python_data_.reference(saved);
      throw;
    }
    python_data_.reference(saved);
  }
  std::string desc() const override { NB_OVERRIDE_NAME("desc", desc); }
  std::shared_ptr<RasterImage> raster_image_ptr(int band) const override
  {
    NB_OVERRIDE_NAME("raster_image_ptr", raster_image_ptr, band);
  }
};
}

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyCalcRasterMultiBand,
                                           CalcRasterMultiBand,
                                           CalcRasterMultiBand)

void init_calc_raster_multi_band(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CalcRasterMultiBand");
    nb::class_<CalcRasterMultiBand, RasterImageMultiBandVariable,
               PyCalcRasterMultiBand>
        c(m, "CalcRasterMultiBand", doc());
    // Abstract: only a python subclass can be constructed.
    cxx_python_rules_nb::abstract_init<>(c);
    cxx_python_rules_nb::abstract_init<const RasterImage&, int, int, int, int>(
        c, "Img"_a, "Nband"_a, "Number_tile_line"_a = -1,
        "Number_tile_sample"_a = -1, "Number_tile"_a = 4);
    cxx_python_rules_nb::abstract_init<int, int, int, int, int, int>(
        c, "Nline"_a, "Nsamp"_a, "Nband"_a, "Number_tile_line"_a = -1,
        "Number_tile_sample"_a = -1, "Number_tile"_a = 4);
    cxx_python_rules_nb::abstract_init<const MapInfo&, int, int, int, int>(
        c, "Mi"_a, "Nband"_a, "Number_tile_line"_a = -1,
        "Number_tile_sample"_a = -1, "Number_tile"_a = 4);
    c.def(
        // RasterImageMultiBand's %rename (raster_image_ptr is raster_image).
        "raster_image",
        [](const CalcRasterMultiBand& self, int band) -> decltype(auto) {
          if(dynamic_cast<const PyCalcRasterMultiBand*>(&self))
            return self.CalcRasterMultiBand::raster_image_ptr(band);
          return self.raster_image_ptr(band);
        },
        "band"_a, doc("raster_image_ptr"));
    c.def_prop_ro("data", nb::overload_cast<>(&CalcRasterMultiBand::data_ptr),
                  doc("data_ptr"));
    c.def("clear_cache", &CalcRasterMultiBand::clear_cache, doc("clear_cache"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CalcRasterMultiBand>();
    cxx_python_rules_nb::register_alias<PyCalcRasterMultiBand,
                                        CalcRasterMultiBand>();
  }
}

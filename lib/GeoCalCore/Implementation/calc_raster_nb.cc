// Python bindings for calc_raster.h, image_ground_connection.h (converted from calc_raster.i by
// cxx_python_rules/nanobind/i_to_nanobind.py).
#include "geocal_nb_opaque.h"
#include "calc_raster.h"
#include "image_ground_connection.h"

namespace nb = nanobind;
using namespace nb::literals;
using namespace GeoCal;

namespace {
// By hand: the .i declares calc and the constructors protected, which
// the converter leaves out; a python subclass needs both (as the
// skeleton's PyCalcRasterSample).
class PyCalcRaster : public CalcRaster {
public:
  NB_TRAMPOLINE(CalcRaster);
  explicit PyCalcRaster(int Number_tile = 4) : CalcRaster(Number_tile) {}
  PyCalcRaster(int Nline, int Nsamp, int Number_tile = 4)
    : CalcRaster(Nline, Nsamp, Number_tile)
  {
  }
  PyCalcRaster(int Nline, int Nsamp, int Ntileln, int Ntilesmp,
               int Number_tile = 4)
    : CalcRaster(Nline, Nsamp, Ntileln, Ntilesmp, Number_tile)
  {
  }
  explicit PyCalcRaster(const MapInfo& Mi, int Number_tile = 4)
    : CalcRaster(Mi, Number_tile)
  {
  }
  explicit PyCalcRaster(const RasterImage& Img, int Number_tile = 4)
    : CalcRaster(Img, Number_tile)
  {
  }
  // A python subclass keeps the old protocol: calc(lstart, sstart)
  // fills self.data, which is the array to fill during the call.
  void calc(int Lstart, int Sstart, blitz::Array<double, 2>& Res) const override
  {
    // Saved and put back on the way out, so a calc that reads its own
    // object (a nested calc) doesn't leave this one with the wrong (or
    // an empty) data.
    blitz::Array<double, 2> saved;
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
  void change_to_geodetic360() override
  {
    NB_OVERRIDE_NAME("change_to_geodetic360", change_to_geodetic360);
  }
  void change_to_geodetic() override
  {
    NB_OVERRIDE_NAME("change_to_geodetic", change_to_geodetic);
  }
};
}

CXX_PYTHON_RULES_NB_DIRECTOR_SERIALIZATION(PyCalcRaster, CalcRaster, CalcRaster)

void init_calc_raster(nb::module_& m)
{
  {
    const auto doc = cxx_python_rules_nb::docs("GeoCal::CalcRaster");
    nb::class_<CalcRaster, RasterImageVariable, PyCalcRaster> c(m, "CalcRaster",
                                                                doc());
    // Abstract: only a python subclass can be constructed.
    cxx_python_rules_nb::abstract_init<int>(c, "Number_tile"_a = 4);
    cxx_python_rules_nb::abstract_init<int, int, int>(c, "Nline"_a, "Nsamp"_a,
                                                      "Number_tile"_a = 4);
    cxx_python_rules_nb::abstract_init<int, int, int, int, int>(
        c, "Nline"_a, "Nsamp"_a, "Ntileln"_a, "Ntilesmp"_a,
        "Number_tile"_a = 4);
    cxx_python_rules_nb::abstract_init<const MapInfo&, int>(
        c, "Mi"_a, "Number_tile"_a = 4);
    cxx_python_rules_nb::abstract_init<const RasterImage&, int>(
        c, "Img"_a, "Number_tile"_a = 4);
    c.def_prop_ro("number_tile", &CalcRaster::number_tile, doc("number_tile"));
    c.def("clear_cache", &CalcRaster::clear_cache, doc("clear_cache"));
    c.def_prop_ro("data", nb::overload_cast<>(&CalcRaster::data_ptr),
                  doc("data_ptr"));
    cxx_python_rules_nb::printable(c);
    cxx_python_rules_nb::pickle_serialization(c);
    cxx_python_rules_nb::register_type<CalcRaster>();
    cxx_python_rules_nb::register_alias<PyCalcRaster, CalcRaster>();
  }
}

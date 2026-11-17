// Python methods the SWIG .i files added (%pythoncode) to a class that is a
// virtual base of others. nanobind can't make a virtual base the nanobind
// base of a derived class, so python doesn't inherit them: each derived
// class's binding calls the function too (geocal's binding files).
#pragma once
#include "geocal_nb_opaque.h"
#include "image_ground_connection.h"
#include "igc_collection.h"
#include <nanobind/stl/pair.h>

namespace geocal_nb {
namespace nb = nanobind;
using namespace nb::literals;

//-----------------------------------------------------------------------
/// image_ground_connection.i's %pythoncode: cf_look_vector and
/// footprint_resolution return both values. (The settable dem property is
/// in each binding.)
//-----------------------------------------------------------------------

template<class C> void igc_extras(C& c)
{
  using T = typename C::Type;
  c.def(
      "cf_look_vector",
      [](const T& self, const GeoCal::ImageCoordinate& Ic) {
        return std::make_pair(self.cf_look_vector_lv(Ic),
                              self.cf_look_vector_pos(Ic));
      },
      "Ic"_a);
  c.def(
      "footprint_resolution",
      [](const T& self, int Line, int Sample) {
        return std::make_pair(self.footprint_resolution_line(Line, Sample),
                              self.footprint_resolution_sample(Line, Sample));
      },
      "Line"_a, "Sample"_a);
}

//-----------------------------------------------------------------------
/// igc_collection.i's %pythoncode: ground_coordinate with an optional Dem
/// (the collection's own when None).
//-----------------------------------------------------------------------

template<class C> void igc_collection_extras(C& c)
{
  using T = typename C::Type;
  c.def(
      "ground_coordinate",
      [](const T& self, int Image_index, const GeoCal::ImageCoordinate& Ic,
         const std::shared_ptr<GeoCal::Dem>& D) {
        if(D)
          return self.ground_coordinate_dem(Image_index, Ic, *D);
        return self.ground_coordinate(Image_index, Ic);
      },
      "image_index"_a, "ic"_a, "dem"_a.none() = nb::none());
}
}

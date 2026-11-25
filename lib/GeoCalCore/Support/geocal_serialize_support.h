#pragma once
// This contains various support routines for *implementing* the boost
// serialization (as opposed to *using*  the serialization
#include "geocal_external_config.h"
#include "weak_ptr_serialize_support.h"
#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
#include <boost/serialization/access.hpp>
#include <boost/serialization/nvp.hpp>
#include "serialize_shared_ptr.h"
#include <boost/serialization/optional.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/vector.hpp>
#include <boost/serialization/map.hpp>
// std::array
#include <boost/serialization/array.hpp>
#include <boost/archive/polymorphic_iarchive.hpp>
#include <boost/archive/polymorphic_oarchive.hpp>

// Do this a lot, so give a shortcut for this
#define GEOCAL_NVP(x) BOOST_SERIALIZATION_NVP(x)
#define GEOCAL_NVP_(x)                                                         \
  boost::serialization::make_nvp(BOOST_PP_STRINGIZE(x), x##_)
#define GEOCAL_NVP2(x, y) boost::serialization::make_nvp(x, y)
// Write or read the base class BASE (by name, as the XML element).
#define GEOCAL_BASE_OBJECT_NVP(BASE) BOOST_SERIALIZATION_BASE_OBJECT_NVP(BASE)
// The base class BASE without a name of its own (as TiledFile writes it).
#define GEOCAL_BASE_OBJECT(BASE) boost::serialization::base_object<BASE>(*this)
// In serialize(): go on to save() and load() (class declared with
// GEOCAL_SERIALIZABLE_WITH_SPLIT).
#define GEOCAL_SPLIT_SAVE_LOAD(ar, version)                                    \
  boost::serialization::split_member(ar, *this, version)
#define GEOCAL_IMPLEMENT(NAME)                                                 \
  BOOST_CLASS_EXPORT_IMPLEMENT(GeoCal::NAME);                                  \
  template void NAME::serialize(boost::archive::polymorphic_oarchive& ar,      \
                                const unsigned int version);                   \
  template void NAME::serialize(boost::archive::polymorphic_iarchive& ar,      \
                                const unsigned int version);
// The export part of GEOCAL_IMPLEMENT alone, for classes that
// instantiate their serialize (or save and load) themselves.
#define GEOCAL_EXPORT_IMPLEMENT(NAME) BOOST_CLASS_EXPORT_IMPLEMENT(GeoCal::NAME)
// Instantiate save() and load() of a class, which may be a template
// (variadic, because a template's name can contain commas).
#define GEOCAL_SPLIT_INSTANTIATE(...)                                          \
  template void __VA_ARGS__::save(boost::archive::polymorphic_oarchive& ar,    \
                                  const unsigned int version) const;           \
  template void __VA_ARGS__::load(boost::archive::polymorphic_iarchive& ar,    \
                                  const unsigned int version);
#define GEOCAL_SPLIT_IMPLEMENT(NAME)                                           \
  BOOST_CLASS_EXPORT_IMPLEMENT(GeoCal::NAME);                                  \
  GEOCAL_SPLIT_INSTANTIATE(NAME)

#define GEOCAL_BASE(NAME, BASE)                                                \
  boost::serialization::void_cast_register<GeoCal::NAME, GeoCal::BASE>();
// In the serialize function of a class: registers NAME as derived from
// GenericObject, and records the object for SerializeObjectRecord (a
// unit test check, see generic_object.h).
#define GEOCAL_GENERIC_BASE(NAME)                                              \
  GEOCAL_BASE(NAME, GenericObject);                                            \
  ::GeoCal::SerializeObjectRecord::record(this);

#endif

#include "blitz_array_serialize_support.h"

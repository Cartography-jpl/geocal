#pragma once
#include "geocal_external_config.h"
#include <string>

namespace boost::serialization {
class access;
}

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
#include <boost/serialization/export.hpp>
#include <boost/serialization/tracking.hpp>
#include <boost/serialization/split_member.hpp>
#include <boost/serialization/version.hpp>
#define GEOCAL_EXPORT_KEY(NAME) BOOST_CLASS_EXPORT_KEY(GeoCal::NAME)
#define GEOCAL_EXPORT_KEY2(NAME, KEY) BOOST_CLASS_EXPORT_KEY2(GeoCal::NAME, KEY)
#define GEOCAL_SPLIT_MEMBER() BOOST_SERIALIZATION_SPLIT_MEMBER()
// In the declaration of a class that is serialized, in the private part
// (class code doesn't name Boost; these macros are the one place that
// does). Use as GEOCAL_SERIALIZABLE(); The three shapes:
// - plain: one serialize() for saving and loading;
// - SPLIT: separate save() (const) and load(), no serialize();
// - WITH_SPLIT: a serialize() that writes something and then calls
//   GEOCAL_SPLIT_SAVE_LOAD(ar, version) to go on to save() and load().
// Without Boost.Serialization they expand to nothing. (From
// cxx-python-skeleton's generic_object.h.)
#define GEOCAL_SERIALIZABLE()                                                  \
  friend class boost::serialization::access;                                   \
  template<class Archive>                                                      \
  void serialize(Archive& ar, const unsigned int version)
#define GEOCAL_SERIALIZABLE_SPLIT()                                            \
  friend class boost::serialization::access;                                   \
  template<class Archive>                                                      \
  void save(Archive& ar, const unsigned int version) const;                    \
  template<class Archive> void load(Archive& ar, const unsigned int version);  \
  GEOCAL_SPLIT_MEMBER()
#define GEOCAL_SERIALIZABLE_WITH_SPLIT()                                       \
  friend class boost::serialization::access;                                   \
  template<class Archive>                                                      \
  void serialize(Archive& ar, const unsigned int version);                     \
  template<class Archive>                                                      \
  void save(Archive& ar, const unsigned int version) const;                    \
  template<class Archive> void load(Archive& ar, const unsigned int version)
#define GEOCAL_DONT_TRACK(NAME)                                                \
  BOOST_CLASS_TRACKING(GeoCal::NAME, boost::serialization::track_never)
#define GEOCAL_CLASS_VERSION(NAME, N) BOOST_CLASS_VERSION(GeoCal::NAME, N)
#else
#define GEOCAL_EXPORT_KEY(NAME)          /* Noop */
#define GEOCAL_EXPORT_KEY2(NAME, KEY)    /* Noop */
#define GEOCAL_SPLIT_MEMBER()            /* Noop */
#define GEOCAL_SERIALIZABLE()            /* Noop */
#define GEOCAL_SERIALIZABLE_SPLIT()      /* Noop */
#define GEOCAL_SERIALIZABLE_WITH_SPLIT() /* Noop */
#define GEOCAL_DONT_TRACK(NAME)          /* Noop */
#define GEOCAL_CLASS_VERSION(NAME, N)    /* Noop */
#endif

// Mark a function or variable as unused. This isn't usually all that
// important, but it can be useful to silence these warnings so we get
// messages about variables that are unused that we don't expect.
#ifdef __GNUC__
#define UNUSED(x) UNUSED_##x __attribute__((__unused__))
#else
#define UNUSED(x) UNUSED_##x
#endif

#ifdef __GNUC__
#define UNUSED_FUNCTION(x) __attribute__((__unused__)) UNUSED_##x
#else
#define UNUSED_FUNCTION(x) UNUSED_##x
#endif

namespace GeoCal {
std::string geocal_version();

/****************************************************************/ /**
  For use with SWIG, it is useful to have a base class that 
  everything can be cast to. This class doesn't provide any
  functionality, other than allowing casts.
*******************************************************************/
// Copy without move on purpose (see the protected members).
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class GenericObject {
public:
  GenericObject() = default;
  // Have a virtual member function, which forces RTTI information to
  // be available.
  virtual ~GenericObject() = default;
protected:
  // Copying only as part of a derived class, so a derived object can't
  // be sliced through a GenericObject& (C++ Core Guidelines C.67). No
  // move operations: this is a virtual base, where a move assignment can
  // run more than once (gcc's -Wvirtual-move-assign), so a move copies,
  // as it always has here.
  GenericObject(const GenericObject&) = default;
  GenericObject& operator=(const GenericObject&) = default;
private:
  GEOCAL_SERIALIZABLE();
};

}

GEOCAL_EXPORT_KEY(GenericObject);

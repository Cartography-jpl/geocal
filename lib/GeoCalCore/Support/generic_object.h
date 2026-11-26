#pragma once
#include "geocal_external_config.h"
#include <memory>
#include <string>
#include <typeinfo>
#include <vector>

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

//-----------------------------------------------------------------------
/// Whether an object can be used from several threads at once, see
/// GenericObject::thread_safety.
//-----------------------------------------------------------------------

enum class ThreadSafety {
  /// Only one thread may use the object at a time.
  NOT_THREAD_SAFE,
  /// Only one thread may use the object at a time, but each thread can
  /// use its own copy made by per_thread_copy (parallel_row_blocks_copied
  /// does that): the copies share nothing that isn't thread safe.
  COPYABLE,
  /// The const functions can be called from several threads at once
  /// (apart from any the class documents as needing exclusive use).
  THREAD_SAFE
};

/****************************************************************/ /**
  A base class that everything exposed to python can be cast to.

  It derives from std::enable_shared_from_this, so the python bindings
  can find the shared_ptr that already owns an object: without that,
  nanobind makes a new control block for every python to C++
  conversion, and a weak_ptr to an object passed in from python expires
  at once. It is a virtual
  base of most classes, so use std::dynamic_pointer_cast on the result
  of shared_from_this().

  Non-owning pointers to a GenericObject must be made with to_ptr /
  const_pointer (null_deleter.h), which leave weak_this alone.

  Thread safety: as for a standard library type: const member functions
  can be called from several threads at once; anything else needs
  exclusive access. That is the rule for geocal's own classes, but a
  threaded algorithm only relies on it for objects that say so, see
  thread_safety.

  Marking a class thread safe (opt-in, by exact class):

  - GEOCAL_THREAD_SAFE(Class) in the public part of the class makes
    thread_safety_self() THREAD_SAFE for objects whose dynamic type is
    exactly Class. A subclass (C++, or a python subclass, whose C++
    type is the nanobind trampoline) isn't marked until it says so
    itself, since nobody has checked it. A class with two marked bases
    must say which it is (the compiler reports no unique final
    overrider).
  - GEOCAL_COPYABLE(Class) instead marks a class that isn't thread
    safe (a cache or scratch space in its const functions), but whose
    copies made by per_thread_copy can be used by one thread each: it
    serializes everything it needs, and keeps no state outside the
    object that two copies would share (a file opened again by each copy
    is fine; a library that is serial, such as the VICAR RTL, isn't).
    Check before marking a class:
    - Results kept in the object: a copy is discarded after the loop,
      so anything a const function records in mutable members (match
      diagnostics, counters) is lost. A class whose callers read such
      members afterwards isn't COPYABLE.
    - Equal starting state: every copy starts the same, so a random
      generator or sequence counter in the object gives each copy the
      same stream.
    - Owned files: an object that deletes a file in its destructor
      (GeoCalTempFile) and serializes its name would have the first
      copy destroyed delete it for the others.
    - Files opened for update: a copy would open the file for update
      again, so the class (or the run-time check of an open file
      class) must report NOT_THREAD_SAFE for them.
    An object graph is as safe as its least safe object: THREAD_SAFE
    only if every object is, else COPYABLE if no object is
    NOT_THREAD_SAFE. COPYABLE counts as NOT_THREAD_SAFE in a library
    built without boost serialization.
  - A class that holds other geocal objects overrides
    thread_safety_members to list them: it calls its base classes'
    version, then appends its own members (shared_ptr members with
    thread_safety_add, by-value members such as a MapInfo by address,
    and the elements of containers of them). Adding a member to a
    marked class means adding it there: one left out is never checked,
    so the object could be used in threads when it isn't safe. The
    unit tests check this against what serialization saves
    (check_thread_safety_members in unit_test_support.h).
  - Not listed: anything that isn't a GenericObject (a GDAL dataset,
    an HDF or VICAR file, the OGR objects); the class's own mark stands
    for those, so a class isn't safe just because its members are.
    Also not listed: weak_ptr and raw pointers and observer lists,
    unless const functions use them, and members that const functions
    fill in lazily (the walk reads the members while other threads may
    be using the object, so it only reads what const functions never
    change; the class's mark stands for those too).
*******************************************************************/
// Copy without move on purpose (see the protected members).
// NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
class GenericObject : public std::enable_shared_from_this<GenericObject> {
public:
  GenericObject() = default;
  // Have a virtual member function, which forces RTTI information to
  // be available.
  virtual ~GenericObject() = default;

  //-----------------------------------------------------------------------
  /// This object's own thread safety, not counting the objects it holds.
  /// NOT_THREAD_SAFE unless the class is marked with
  /// GEOCAL_THREAD_SAFE.
  //-----------------------------------------------------------------------

  virtual ThreadSafety thread_safety_self() const
  {
    return ThreadSafety::NOT_THREAD_SAFE;
  }

  //-----------------------------------------------------------------------
  /// Append the geocal objects this object holds to Res (see the class
  /// comment for what to list). The default lists nothing.
  //-----------------------------------------------------------------------

  virtual void
  thread_safety_members(std::vector<const GenericObject*>& /* Res */) const
  {
  }

  ThreadSafety thread_safety() const;
  std::string thread_unsafe_reason() const;
protected:
  // Copying only as part of a derived class, so a derived object can't
  // be sliced through a GenericObject& (C++ Core Guidelines C.67).
  // Copying doesn't copy the shared_from_this owner (the copy is a new
  // object). No move operations: this is a virtual base, where a move
  // assignment can run more than once (gcc's -Wvirtual-move-assign), so a
  // move copies, as it always has here.
  GenericObject(const GenericObject&) = default;
  GenericObject& operator=(const GenericObject&) = default;
private:
  GEOCAL_SERIALIZABLE();
};

//-----------------------------------------------------------------------
/// Append P to Res if it isn't null, for thread_safety_members.
//-----------------------------------------------------------------------

template<class T>
inline void thread_safety_add(std::vector<const GenericObject*>& Res,
                              const std::shared_ptr<T>& P)
{
  if(P)
    Res.push_back(P.get());
}

std::vector<const GenericObject*>
thread_safety_reachable(const GenericObject& Obj);

/****************************************************************/ /**
  While one of these exists, GEOCAL_GENERIC_BASE records each object
  serialized in this thread, with its class (found then, so the record
  never needs the object again: one serialization made and destroyed
  is recorded correctly too). Only for the unit test that a marked
  class lists all its members (check_thread_safety_members in
  unit_test_support.h); this records nothing otherwise.
*******************************************************************/

class SerializeObjectRecord {
public:
  struct Entry {
    const GenericObject* obj;
    const std::type_info* type;
  };
  SerializeObjectRecord();
  ~SerializeObjectRecord();
  SerializeObjectRecord(const SerializeObjectRecord&) = delete;
  SerializeObjectRecord& operator=(const SerializeObjectRecord&) = delete;
  const std::vector<Entry>& objects() const { return objs; }
  static void record(const GenericObject* Obj)
  {
    if(current)
      current->objs.push_back(Entry{.obj = Obj, .type = &typeid(*Obj)});
  }
private:
  std::vector<Entry> objs;
  SerializeObjectRecord* prev;
  static thread_local SerializeObjectRecord* current;
};
}

//-----------------------------------------------------------------------
/// Mark class C as thread safe (see GenericObject), in the public part
/// of its declaration.
//-----------------------------------------------------------------------

#define GEOCAL_THREAD_SAFE(C)                                                  \
  ::GeoCal::ThreadSafety thread_safety_self() const override                   \
  {                                                                            \
    return typeid(*this) == typeid(C)                                          \
               ? ::GeoCal::ThreadSafety::THREAD_SAFE                           \
               : ::GeoCal::ThreadSafety::NOT_THREAD_SAFE;                      \
  }

//-----------------------------------------------------------------------
/// Mark class C as copyable (see GenericObject and
/// ThreadSafety::COPYABLE), in the public part of its declaration.
//-----------------------------------------------------------------------

#define GEOCAL_COPYABLE(C)                                                     \
  ::GeoCal::ThreadSafety thread_safety_self() const override                   \
  {                                                                            \
    return typeid(*this) == typeid(C)                                          \
               ? ::GeoCal::ThreadSafety::COPYABLE                              \
               : ::GeoCal::ThreadSafety::NOT_THREAD_SAFE;                      \
  }

GEOCAL_EXPORT_KEY(GenericObject);

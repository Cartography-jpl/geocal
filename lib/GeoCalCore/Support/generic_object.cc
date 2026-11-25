#include "generic_object.h"
#include "geocal_serialize_support.h"
#include "geocal_build_config.h"
#include <blitz/blitz.h>
#include <boost/core/demangle.hpp>
#include <unordered_map>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void GenericObject::serialize(Archive& UNUSED(ar),
                              const unsigned int UNUSED(version))
{
  // Nothing to do
}

GEOCAL_IMPLEMENT(GenericObject);
#endif

//-----------------------------------------------------------------------
/// Geocal library version number.
//-----------------------------------------------------------------------

std::string GeoCal::geocal_version()
{
  // Note this doesn't really have anything to do with GenericObject,
  // but we need to stick the version *somewhere* and this is as good
  // a place as any.
  return VERSION;
}

thread_local SerializeObjectRecord* SerializeObjectRecord::current = nullptr;

SerializeObjectRecord::SerializeObjectRecord() : prev(current)
{
  current = this;
}

SerializeObjectRecord::~SerializeObjectRecord()
{
  current = prev;
}

namespace {
// Visit the objects reachable from Root through thread_safety_members,
// each once (an object several others hold, such as one orbit under many
// image ground connections, is visited once, and a cycle ends). Parent
// gets each visited object, mapped to the object we reached it from
// (null for Root). If Order isn't null, it gets the objects in the
// order found, Root first. Returns the first object found that isn't
// THREAD_SAFE, or null. If Stop_at_unsafe, we stop there.
const GenericObject* thread_safety_walk(
    const GenericObject& Root, bool Stop_at_unsafe,
    std::unordered_map<const GenericObject*, const GenericObject*>& Parent,
    std::vector<const GenericObject*>* Order = nullptr)
{
  std::vector<const GenericObject*> to_visit{&Root};
  std::vector<const GenericObject*> members;
  Parent.emplace(&Root, nullptr);
  if(Order)
    Order->push_back(&Root);
  const GenericObject* first_unsafe = nullptr;
  while(!to_visit.empty()) {
    const GenericObject* obj = to_visit.back();
    to_visit.pop_back();
    if(!first_unsafe &&
       obj->thread_safety_self() != ThreadSafety::THREAD_SAFE) {
      first_unsafe = obj;
      if(Stop_at_unsafe)
        break;
    }
    members.clear();
    obj->thread_safety_members(members);
    for(const GenericObject* m : members)
      if(m && Parent.emplace(m, obj).second) {
        to_visit.push_back(m);
        if(Order)
          Order->push_back(m);
      }
  }
  return first_unsafe;
}

std::string type_name(const GenericObject& Obj)
{
  return boost::core::demangle(typeid(Obj).name());
}

// Blitz arrays share memory blocks with a reference count, which is
// only safe to change from several threads at once when Blitz was built
// thread safe (configure only warns). The marked classes copy and slice
// arrays in their const functions, so without it nothing is safe.
#ifdef BZ_THREADSAFE
constexpr bool blitz_thread_safe = true;
#else
constexpr bool blitz_thread_safe = false;
#endif
}

//-----------------------------------------------------------------------
/// Whether this object can be used from several threads at once: its
/// const functions can be called from several threads at once (apart
/// from any its class documents as needing exclusive use), as long as
/// nothing changes it meanwhile.
///
/// THREAD_SAFE if this object and every object it holds (through
/// thread_safety_members, recursively) is marked thread safe for its
/// exact class (see the GenericObject comment), else NOT_THREAD_SAFE.
/// Threaded algorithms run serially for an object that isn't
/// (parallel_row_blocks_if_safe). thread_unsafe_reason says why.
/// Always NOT_THREAD_SAFE if Blitz++ wasn't built thread safe.
///
/// This can be called while other threads use the object's const
/// functions.
//-----------------------------------------------------------------------

ThreadSafety GenericObject::thread_safety() const
{
  if(!blitz_thread_safe)
    return ThreadSafety::NOT_THREAD_SAFE;
  std::unordered_map<const GenericObject*, const GenericObject*> parent;
  return thread_safety_walk(*this, true, parent) ? ThreadSafety::NOT_THREAD_SAFE
                                                 : ThreadSafety::THREAD_SAFE;
}

//-----------------------------------------------------------------------
/// Why thread_safety() is NOT_THREAD_SAFE: the class of the first
/// object found that isn't marked thread safe, with the path to it from
/// this object. Empty if thread_safety() is THREAD_SAFE.
//-----------------------------------------------------------------------

std::string GenericObject::thread_unsafe_reason() const
{
  if(!blitz_thread_safe)
    return "Blitz++ was built without thread safety (--enable-threadsafe), so "
           "nothing is thread safe";
  std::unordered_map<const GenericObject*, const GenericObject*> parent;
  const GenericObject* obj = thread_safety_walk(*this, true, parent);
  if(!obj)
    return "";
  std::string res = type_name(*obj);
  res += " isn't marked thread safe";
  if(obj != this) {
    // Parent gives the path backwards, from obj up to this.
    std::vector<const GenericObject*> path;
    for(const GenericObject* p = obj; p; p = parent.at(p))
      path.push_back(p);
    res += " (reached through ";
    for(auto i = path.rbegin(); i != path.rend(); ++i) {
      if(i != path.rbegin())
        res += " -> ";
      res += type_name(**i);
    }
    res += ")";
  }
  return res;
}

//-----------------------------------------------------------------------
/// All the objects reachable from Obj through thread_safety_members,
/// Obj included, each once, in the order the walk finds them (Obj
/// first). For tests.
//-----------------------------------------------------------------------

std::vector<const GenericObject*>
GeoCal::thread_safety_reachable(const GenericObject& Obj)
{
  std::unordered_map<const GenericObject*, const GenericObject*> parent;
  std::vector<const GenericObject*> res;
  thread_safety_walk(Obj, false, parent, &res);
  return res;
}

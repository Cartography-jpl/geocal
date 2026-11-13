#include "weak_ptr_serialize_support.h"
#include <set>
#include <mutex>
#include <iostream>
#include <vector>

using namespace SWIG_MAPPER_NAMESPACE;

// PtrSerializeLock is kept for compatibility (nothing in GeoCal uses it
// any more, see PtrSerializeScope).
static std::recursive_mutex ptr_referenced_mutex;
static thread_local int ptr_serialize_depth = 0;

namespace {
// The mark sets of this thread, one per PtrSerializeScope, innermost
// last. The first one is used outside any scope and is never removed.
// (These used to be one process wide set, so a write nested in another
// one, e.g. pickling a python object that holds a C++ object, cleared the
// enclosing write's marks, and weak_ptrs written after it came back
// empty.)
std::vector<std::set<const GenericObject*> >& mark_stack()
{
  thread_local std::vector<std::set<const GenericObject*> > s(1);
  return s;
}

std::set<const GenericObject*>& marks()
{
  return mark_stack().back();
}
}

void SWIG_MAPPER_NAMESPACE::clear_ptr_serialized_reference()
{
  marks().clear();
}

void SWIG_MAPPER_NAMESPACE::add_ptr_serialized_reference(const GenericObject* P)
{
  marks().insert(P);
}

bool SWIG_MAPPER_NAMESPACE::is_ptr_serialized(const GenericObject* P)
{
  return marks().count(P) > 0;
}

SWIG_MAPPER_NAMESPACE::PtrSerializeScope::PtrSerializeScope()
{
  mark_stack().emplace_back();
}

SWIG_MAPPER_NAMESPACE::PtrSerializeScope::~PtrSerializeScope()
{
  mark_stack().pop_back();
}

SWIG_MAPPER_NAMESPACE::PtrSerializeLock::PtrSerializeLock()
{
  ptr_referenced_mutex.lock();
  ++ptr_serialize_depth;
}

SWIG_MAPPER_NAMESPACE::PtrSerializeLock::~PtrSerializeLock()
{
  --ptr_serialize_depth;
  ptr_referenced_mutex.unlock();
}

#include "unit_test_support.h"
#include "generic_object.h"
#include "printable.h"
#include "geocal_thread_pool.h"
#include "geocal_serialize_support.h"
#include "per_thread_copy.h"
#include "serialize_function.h"
#include <atomic>
#include <chrono>
#include <mutex>
#include <set>
#include <thread>

using namespace GeoCal;

// Small classes for testing the thread safety marking (Phase 8 step 8.6).
// Serializable, so check_thread_safety_members can be tested on them.
namespace GeoCal {
class TsLeaf : public Printable<TsLeaf> {
public:
  GEOCAL_THREAD_SAFE(TsLeaf)
  virtual void print(std::ostream& Os) const { Os << "TsLeaf"; }
private:
  GEOCAL_SERIALIZABLE();
};

// A C++ subclass of a marked class, not marked itself.
class TsLeafSub : public TsLeaf {
public:
  void print(std::ostream& Os) const override { Os << "TsLeafSub"; }
private:
  GEOCAL_SERIALIZABLE();
};

// Never marked.
class TsUnsafe : public Printable<TsUnsafe> {
public:
  virtual void print(std::ostream& Os) const { Os << "TsUnsafe"; }
private:
  GEOCAL_SERIALIZABLE();
};

// Not thread safe, but a copy per thread is (a counter standing in for
// a cache or scratch space).
class TsCopyable : public Printable<TsCopyable> {
public:
  GEOCAL_COPYABLE(TsCopyable)
  mutable int scratch = 0;
  virtual void print(std::ostream& Os) const { Os << "TsCopyable"; }
private:
  GEOCAL_SERIALIZABLE();
};

// A composite. List_b false leaves member b out of thread_safety_members,
// the mistake check_thread_safety_members finds.
class TsHolder : public Printable<TsHolder> {
public:
  GEOCAL_THREAD_SAFE(TsHolder)
  std::shared_ptr<GenericObject> a, b;
  bool list_b = true;
  void
  thread_safety_members(std::vector<const GenericObject*>& Res) const override
  {
    thread_safety_add(Res, a);
    if(list_b)
      thread_safety_add(Res, b);
  }
  virtual void print(std::ostream& Os) const { Os << "TsHolder"; }
private:
  GEOCAL_SERIALIZABLE();
};

// A marked subclass whose members are all in its base.
class TsHolderSub : public TsHolder {
public:
  GEOCAL_THREAD_SAFE(TsHolderSub)
  void print(std::ostream& Os) const override { Os << "TsHolderSub"; }
private:
  GEOCAL_SERIALIZABLE();
};
}

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void TsLeaf::serialize([[maybe_unused]] Archive& ar,
                       const unsigned int /* version */)
{
  GEOCAL_GENERIC_BASE(TsLeaf);
}

template<class Archive>
void TsLeafSub::serialize(Archive& ar, const unsigned int /* version */)
{
  GEOCAL_BASE(TsLeafSub, TsLeaf);
  ar& GEOCAL_BASE_OBJECT_NVP(TsLeaf);
}

template<class Archive>
void TsUnsafe::serialize([[maybe_unused]] Archive& ar,
                         const unsigned int /* version */)
{
  GEOCAL_GENERIC_BASE(TsUnsafe);
}

template<class Archive>
void TsCopyable::serialize([[maybe_unused]] Archive& ar,
                           const unsigned int /* version */)
{
  GEOCAL_GENERIC_BASE(TsCopyable);
}

template<class Archive>
void TsHolder::serialize(Archive& ar, const unsigned int /* version */)
{
  GEOCAL_GENERIC_BASE(TsHolder);
  ar& GEOCAL_NVP(a) & GEOCAL_NVP(b);
}

template<class Archive>
void TsHolderSub::serialize(Archive& ar, const unsigned int /* version */)
{
  GEOCAL_BASE(TsHolderSub, TsHolder);
  ar& GEOCAL_BASE_OBJECT_NVP(TsHolder);
}

GEOCAL_EXPORT_KEY(TsLeaf);
GEOCAL_EXPORT_KEY(TsLeafSub);
GEOCAL_EXPORT_KEY(TsUnsafe);
GEOCAL_EXPORT_KEY(TsCopyable);
GEOCAL_EXPORT_KEY(TsHolder);
GEOCAL_EXPORT_KEY(TsHolderSub);
GEOCAL_IMPLEMENT(TsLeaf);
GEOCAL_IMPLEMENT(TsLeafSub);
GEOCAL_IMPLEMENT(TsUnsafe);
GEOCAL_IMPLEMENT(TsCopyable);
GEOCAL_IMPLEMENT(TsHolder);
GEOCAL_IMPLEMENT(TsHolderSub);
#endif

BOOST_FIXTURE_TEST_SUITE(generic_object, GlobalFixture)

BOOST_AUTO_TEST_CASE(mark)
{
  BOOST_CHECK(TsLeaf().thread_safety() == ThreadSafety::THREAD_SAFE);
  BOOST_CHECK(TsLeaf().thread_unsafe_reason().empty());
  // The mark isn't inherited.
  TsLeafSub sub;
  BOOST_CHECK(sub.thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK_EQUAL(sub.thread_unsafe_reason(),
                    "GeoCal::TsLeafSub isn't marked thread safe");
  BOOST_CHECK(TsUnsafe().thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(composite)
{
  TsHolder h;
  // Null members count as safe.
  BOOST_CHECK(h.thread_safety() == ThreadSafety::THREAD_SAFE);
  h.a = std::make_shared<TsLeaf>();
  h.b = std::make_shared<TsLeaf>();
  BOOST_CHECK(h.thread_safety() == ThreadSafety::THREAD_SAFE);
  auto inner = std::make_shared<TsHolder>();
  inner->a = std::make_shared<TsUnsafe>();
  h.b = inner;
  BOOST_CHECK(h.thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  BOOST_CHECK_EQUAL(h.thread_unsafe_reason(),
                    "GeoCal::TsUnsafe isn't marked thread safe (reached "
                    "through GeoCal::TsHolder -> GeoCal::TsHolder -> "
                    "GeoCal::TsUnsafe)");
  // An unsafe member held by a marked subclass's base.
  TsHolderSub hs;
  hs.a = std::make_shared<TsLeaf>();
  BOOST_CHECK(hs.thread_safety() == ThreadSafety::THREAD_SAFE);
  hs.b = std::make_shared<TsLeafSub>();
  BOOST_CHECK(hs.thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(shared_and_cycle)
{
  // One object held twice is visited once, and a cycle ends.
  auto leaf = std::make_shared<TsLeaf>();
  auto h1 = std::make_shared<TsHolder>();
  auto h2 = std::make_shared<TsHolder>();
  h1->a = leaf;
  h1->b = h2;
  h2->a = leaf;
  h2->b = h1;
  BOOST_CHECK(h1->thread_safety() == ThreadSafety::THREAD_SAFE);
  std::vector<const GenericObject*> r = thread_safety_reachable(*h1);
  BOOST_CHECK_EQUAL(r.size(), 3U);
  std::set<const GenericObject*> rs(r.begin(), r.end());
  BOOST_CHECK(rs.contains(h1.get()) && rs.contains(h2.get()) &&
              rs.contains(leaf.get()));
  h2->a = std::make_shared<TsUnsafe>();
  BOOST_CHECK(h1->thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  // Break the cycle, so the objects are freed.
  h2->b.reset();
}

BOOST_AUTO_TEST_CASE(check_members)
{
  if(!have_serialize_supported())
    return;
  auto h = std::make_shared<TsHolder>();
  h->a = std::make_shared<TsLeaf>();
  auto inner = std::make_shared<TsHolderSub>();
  inner->a = std::make_shared<TsLeaf>();
  h->b = inner;
  check_thread_safety_members(h);
  // Leave b out, the mistake the check is for. Then serialization saves
  // inner and its leaf, which the walk doesn't reach. They are thread
  // safe in this test, but the listing has to hold for any member.
  h->list_b = false;
  std::vector<SerializeObjectRecord::Entry> saved;
  {
    SerializeObjectRecord rec;
    (void)serialize_write_string(h);
    saved = rec.objects();
  }
  std::vector<const GenericObject*> r = thread_safety_reachable(*h);
  std::set<const GenericObject*> rs(r.begin(), r.end());
  BOOST_CHECK(rs.contains(h->a.get()));
  BOOST_CHECK(!rs.contains(inner.get()));
  auto rec_find = [&](const GenericObject* Obj) {
    return std::ranges::find(saved, Obj, &SerializeObjectRecord::Entry::obj);
  };
  BOOST_REQUIRE(rec_find(inner.get()) != saved.end());
  BOOST_CHECK(*rec_find(inner.get())->type == typeid(TsHolderSub));
  BOOST_CHECK(rec_find(inner->a.get()) != saved.end());
  // The check reports them although they are thread safe: in use, b
  // could hold anything.
  std::vector<std::string> unlisted = thread_safety_unlisted(h);
  BOOST_CHECK_EQUAL(unlisted.size(), 2U);
  BOOST_CHECK(std::ranges::find(unlisted, "GeoCal::TsHolderSub") !=
              unlisted.end());
  BOOST_CHECK(std::ranges::find(unlisted, "GeoCal::TsLeaf") != unlisted.end());
  // Allowed when the class says it doesn't list them.
  check_thread_safety_members(h, {"TsHolderSub", "TsLeaf"});
  // Not_listed names whole classes.
  BOOST_CHECK(thread_safety_name_is("GeoCal::TsHolder", "TsHolder"));
  BOOST_CHECK(thread_safety_name_is("GeoCal::TsHolder", "GeoCal::TsHolder"));
  BOOST_CHECK(!thread_safety_name_is("GeoCal::TsHolderSub", "TsHolder"));
  BOOST_CHECK(!thread_safety_name_is("GeoCal::OrbitDataImageGroundConnection",
                                     "OrbitData"));
  BOOST_CHECK(thread_safety_name_is("GeoCal::AutoDerivative<double>",
                                    "AutoDerivative"));
  BOOST_CHECK(!thread_safety_name_is("GeoCal::AutoDerivativeRef<double>",
                                     "AutoDerivative"));
  // Recording is off outside a SerializeObjectRecord.
  SerializeObjectRecord rec;
  BOOST_CHECK(rec.objects().empty());
}

BOOST_AUTO_TEST_CASE(parallel_if_safe)
{
  ThreadPool& tp = ThreadPool::thread_pool();
  int nthread_save = tp.number_thread();
  tp.number_thread(4);
  auto run = [&](const GenericObject* Obj) {
    std::mutex m;
    int ntask_used = 0;
    parallel_row_blocks_if_safe({Obj, nullptr}, 100, 8, [&](int, int, int) {
      std::scoped_lock lk(m);
      ++ntask_used;
    });
    return ntask_used;
  };
  auto safe = std::make_shared<TsLeaf>();
  auto unsafe = std::make_shared<TsLeafSub>();
  std::uint64_t count = ThreadPool::serial_run_count();
  BOOST_CHECK_EQUAL(run(safe.get()), 8);
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), count);
  BOOST_CHECK_EQUAL(run(unsafe.get()), 1);
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), count + 1);
  tp.number_thread(nthread_save);
}

BOOST_AUTO_TEST_CASE(copyable_level)
{
  // Without boost serialization, a copyable object counts as unsafe.
  const ThreadSafety copyable = have_serialize_supported()
                                    ? ThreadSafety::COPYABLE
                                    : ThreadSafety::NOT_THREAD_SAFE;
  BOOST_CHECK(TsCopyable().thread_safety() == copyable);
  TsHolder h;
  h.a = std::make_shared<TsLeaf>();
  h.b = std::make_shared<TsCopyable>();
  BOOST_CHECK(h.thread_safety() == copyable);
  BOOST_CHECK_EQUAL(
      h.thread_unsafe_reason(),
      have_serialize_supported()
          ? "GeoCal::TsCopyable is only copyable, not thread safe (reached "
            "through GeoCal::TsHolder -> GeoCal::TsCopyable)"
          : "GeoCal::TsCopyable is copyable, but this library was built "
            "without boost serialization, which copying needs (reached "
            "through GeoCal::TsHolder -> GeoCal::TsCopyable)");
  // One unsafe object makes it all unsafe, whatever order the walk
  // finds them in, and is the reason given.
  h.a = std::make_shared<TsUnsafe>();
  BOOST_CHECK(h.thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
  if(have_serialize_supported())
    BOOST_CHECK_EQUAL(h.thread_unsafe_reason(),
                      "GeoCal::TsUnsafe isn't marked thread safe (reached "
                      "through GeoCal::TsHolder -> GeoCal::TsUnsafe)");
  // The mark isn't inherited, as for GEOCAL_THREAD_SAFE.
  class TsCopyableSub : public TsCopyable {};
  BOOST_CHECK(TsCopyableSub().thread_safety() == ThreadSafety::NOT_THREAD_SAFE);
}

BOOST_AUTO_TEST_CASE(parallel_copied)
{
  ThreadPool& tp = ThreadPool::thread_pool();
  int nthread_save = tp.number_thread();
  tp.number_thread(4);
  // The objects each task got, and the number of tasks. Also checks that
  // no two tasks running at once get the same object, unless it is
  // thread safe.
  bool overlap = false;
  auto run = [&](const auto& Obj, int Number_task = 8) {
    std::mutex m;
    std::vector<const GenericObject*> used;
    std::multiset<const GenericObject*> in_use;
    parallel_row_blocks_copied(
        Obj, 100, Number_task, [&](const auto& O, int, int, int) {
          {
            std::scoped_lock lk(m);
            used.push_back(&O);
            if(in_use.contains(&O))
              overlap = true;
            in_use.insert(&O);
          }
          std::this_thread::sleep_for(std::chrono::milliseconds(2));
          std::scoped_lock lk(m);
          in_use.erase(in_use.find(&O));
        });
    return used;
  };
  auto distinct = [](const std::vector<const GenericObject*>& V) {
    return std::set<const GenericObject*>(V.begin(), V.end()).size();
  };
  std::uint64_t count = ThreadPool::serial_run_count();
  // Thread safe: the object itself, in every task.
  auto safe = std::make_shared<TsLeaf>();
  std::vector<const GenericObject*> u = run(safe);
  BOOST_CHECK_EQUAL(u.size(), 8U);
  BOOST_CHECK_EQUAL(distinct(u), 1U);
  BOOST_CHECK(u[0] == safe.get());
  overlap = false;
  // Copyable: at most one copy per pool thread (4 for 8 tasks), none of
  // them the original, and a copy used by one task at a time.
  auto h = std::make_shared<TsHolder>();
  h->a = std::make_shared<TsLeaf>();
  h->b = std::make_shared<TsCopyable>();
  u = run(h);
  BOOST_CHECK(!overlap);
  if(have_serialize_supported()) {
    BOOST_CHECK_EQUAL(u.size(), 8U);
    BOOST_CHECK(distinct(u) >= 1U && distinct(u) <= 4U);
    BOOST_CHECK(
        !std::set<const GenericObject*>(u.begin(), u.end()).contains(h.get()));
    BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), count);
  } else {
    BOOST_CHECK_EQUAL(u.size(), 1U);
    BOOST_CHECK(u[0] == h.get());
    BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), ++count);
  }
  // No threads anyway: the object itself, not checked or counted.
  u = run(h, 1);
  BOOST_CHECK_EQUAL(u.size(), 1U);
  BOOST_CHECK(u[0] == h.get());
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), count);
  // Not thread safe: serially, with the object itself, counted.
  auto unsafe = std::make_shared<TsUnsafe>();
  u = run(unsafe);
  BOOST_CHECK_EQUAL(u.size(), 1U);
  BOOST_CHECK(u[0] == unsafe.get());
  BOOST_CHECK_EQUAL(ThreadPool::serial_run_count(), count + 1);
  std::shared_ptr<TsLeaf> null;
  BOOST_CHECK_THROW(run(null), Exception);
  // A task that throws gives its copy back, so the other tasks still
  // run, and the exception reaches us.
  if(have_serialize_supported()) {
    std::atomic<int> nrun = 0;
    BOOST_CHECK_THROW(
        parallel_row_blocks_copied(h, 100, 8,
                                   [&](const TsHolder&, int Task, int, int) {
                                     ++nrun;
                                     if(Task < 4)
                                       throw Exception("Test");
                                   }),
        Exception);
    BOOST_CHECK_EQUAL(nrun.load(), 8);
  }
  tp.number_thread(nthread_save);
}

BOOST_AUTO_TEST_SUITE_END()

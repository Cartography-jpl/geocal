#include "raster_multifile.h"
#include "geocal_serialize_support.h"

#include <algorithm>
#include <optional>

using namespace GeoCal;

#ifdef GEOCAL_HAVE_BOOST_SERIALIZATION
template<class Archive>
void RasterMultifile::save(Archive& ar,
                           const unsigned int UNUSED(version)) const
{
  int number_tile = number_tile_;
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) &
      GEOCAL_NVP_(no_coverage_is_error) & GEOCAL_NVP_(no_coverage_fill_value) &
      GEOCAL_NVP(number_tile);
}

template<class Archive>
void RasterMultifile::load(Archive& ar, const unsigned int UNUSED(version))
{
  int number_tile;
  ar& GEOCAL_BASE_OBJECT_NVP(RasterImageVariable) &
      GEOCAL_NVP_(no_coverage_is_error) & GEOCAL_NVP_(no_coverage_fill_value) &
      GEOCAL_NVP(number_tile);
  init(number_tile, no_coverage_is_error_, no_coverage_fill_value_);
}

GEOCAL_SPLIT_IMPLEMENT(RasterMultifile);
#endif

std::recursive_mutex& GeoCal::serial_io_mutex()
{
  // Never destroyed: files can be closed during static destruction.
  static auto* m = new std::recursive_mutex;
  return *m;
}

//-----------------------------------------------------------------------
/// Set up (or reset) the files and the threads' fronts.
//-----------------------------------------------------------------------

void RasterMultifile::init(int Number_tile, bool No_coverage_is_error,
                           int No_coverage_fill_value)
{
  no_coverage_is_error_ = No_coverage_is_error;
  no_coverage_fill_value_ = No_coverage_fill_value;
  number_tile_ = std::max(Number_tile, 1);
  number_file_read_.store(0, std::memory_order_relaxed);
  store_ = std::make_unique<Store>();
  fronts_ = std::make_unique<ThreadFronts<Front>>(
      [N = static_cast<std::size_t>(number_tile_)] {
        return std::make_unique<Front>(N);
      });
}

std::size_t RasterMultifile::number_file_in_store() const
{
  const std::scoped_lock lk(store_->m);
  return static_cast<std::size_t>(std::ranges::count_if(
      store_->slot, [](const Slot& S) { return S.entry.data != nullptr; }));
}

//-----------------------------------------------------------------------
/// Open the file for Line and Sample (get_file), under
/// serial_io_mutex(), and note whether it can be read without it.
/// Without a file, the entry's data is null.
//-----------------------------------------------------------------------

RasterMultifile::Entry RasterMultifile::open(int Line, int Sample) const
{
  RasterMultifileTile t;
  {
    const std::scoped_lock lk(serial_io_mutex());
    const RunSerially serial;
    t = get_file(Line, Sample);
  }
  number_file_read_.fetch_add(1, std::memory_order_relaxed);
  Entry e;
  if(!t.data)
    return e;
  e.line_offset = t.line_offset;
  e.sample_offset = t.sample_offset;
  e.number_line = t.data->number_line();
  e.number_sample = t.data->number_sample();
  e.serial = t.data->thread_safety() != ThreadSafety::THREAD_SAFE;
  e.data = std::move(t.data);
  return e;
}

//-----------------------------------------------------------------------
/// Put E in front F at K (a copy: the front keeps the file open).
//-----------------------------------------------------------------------

const RasterMultifile::Entry*
RasterMultifile::put_in_front(Front& F, std::size_t K, const Entry& E) const
{
  F.entry[K] = E;
  return &F.entry[K];
}

void RasterMultifile::put_empty_in_front(Front& F, const Empty& E) const
{
  F.empty[F.next_empty] = E;
  F.next_empty = (F.next_empty + 1) % F.empty.size();
}

//-----------------------------------------------------------------------
/// Not in this thread's front: find the file in the store, or open it.
//-----------------------------------------------------------------------

const RasterMultifile::Entry* RasterMultifile::miss(Front& F, int Line,
                                                    int Sample) const
{
  range_check(Line, 0, number_line());
  range_check(Sample, 0, number_sample());
  RasterMultifileCell c;
  if(!file_cell(Line, Sample, c))
    return miss_unkeyed(F, Line, Sample);
  Store& st = *store_;
  if(!c.has_file) {
    const Empty e{.line_offset = c.line_offset,
                  .sample_offset = c.sample_offset,
                  .number_line = c.number_line,
                  .number_sample = c.number_sample};
    {
      const std::scoped_lock lk(st.m);
      if(std::ranges::none_of(st.empty, [&](const Empty& X) {
           return X.line_offset == e.line_offset &&
                  X.sample_offset == e.sample_offset;
         })) {
        if(st.empty.size() >= number_empty_store)
          st.empty.erase(st.empty.begin());
        st.empty.push_back(e);
      }
    }
    put_empty_in_front(F, e);
    return nullptr;
  }
  auto find = [&] {
    return std::ranges::find_if(st.slot,
                                [&](const Slot& S) { return S.key == c.key; });
  };
  std::unique_lock lk(st.m);
  fronts_->note_owner(F);
  for(;;) {
    auto it = find();
    if(it == st.slot.end())
      break;
    if(it->entry.data) {
      const Entry e = it->entry;
      lk.unlock();
      // The file's own bounds should match its cell; if not, find it
      // by its bounds.
      if(!e.contains(Line, Sample))
        return miss_unkeyed(F, Line, Sample);
      return put_in_front(F, F.free_slot(), e);
    }
    // Another thread is opening it. If its open throws, the entry is
    // gone when we wake, and we open it ourselves.
    ++st.nwait;
    st.cv.wait(lk);
    --st.nwait;
  }
  // Drop the files opened longest ago, until there is room.
  const std::size_t capacity =
      static_cast<std::size_t>(number_tile_) +
      std::max<std::size_t>(fronts_->number_front_locked(), 1) - 1;
  std::shared_ptr<RasterImage> evicted;
  while(st.slot.size() >= capacity) {
    auto old = st.slot.end();
    for(auto it = st.slot.begin(); it != st.slot.end(); ++it)
      if(it->entry.data && (old == st.slot.end() || it->seq < old->seq))
        old = it;
    if(old == st.slot.end())
      break; // Only entries being opened left.
    evicted = std::move(old->entry.data);
    st.slot.erase(old);
  }
  st.slot.push_back(Slot{.key = c.key, .entry = Entry(), .seq = ++st.seq});
  lk.unlock();
  // Where the dropped file was, if this front has it (one thread's
  // front then matches the store), else a free entry.
  std::size_t k = F.entry.size();
  if(evicted)
    for(std::size_t j = 0; j < F.entry.size(); ++j)
      if(F.entry[j].data == evicted) {
        k = j;
        F.entry[j] = Entry();
        break;
      }
  if(k == F.entry.size())
    k = F.free_slot();
  evicted.reset(); // Close it (outside the store's lock).
  Entry e;
  try {
    e = open(Line, Sample);
    if(!e.data)
      throw Exception("RasterMultifile: file_cell says there is a file, but "
                      "get_file found none");
  } catch(...) {
    lk.lock();
    std::erase_if(st.slot, [&](const Slot& S) {
      return S.key == c.key && !S.entry.data;
    });
    const bool notify = st.nwait > 0;
    lk.unlock();
    if(notify)
      st.cv.notify_all();
    throw;
  }
  lk.lock();
  // Only this thread removes or fills its opening entry, and the store
  // never drops one, so it is still there.
  find()->entry = e;
  const bool notify = st.nwait > 0;
  lk.unlock();
  if(notify)
    st.cv.notify_all();
  if(!e.contains(Line, Sample))
    return miss_unkeyed(F, Line, Sample);
  return put_in_front(F, k, e);
}

//-----------------------------------------------------------------------
/// A miss when file_cell can't say which file it is: look in the store
/// by the files' bounds, else open it, one open at a time.
//-----------------------------------------------------------------------

const RasterMultifile::Entry* RasterMultifile::miss_unkeyed(Front& F, int Line,
                                                            int Sample) const
{
  Store& st = *store_;
  auto in_store = [&]() -> std::optional<Entry> {
    const std::scoped_lock lk(st.m);
    fronts_->note_owner(F);
    for(const Slot& s : st.slot)
      if(s.entry.data && s.entry.contains(Line, Sample))
        return s.entry;
    return std::nullopt;
  };
  if(auto e = in_store())
    return put_in_front(F, F.free_slot(), *e);
  const std::scoped_lock open_lk(st.open_m);
  // Another thread may have opened it while we waited.
  if(auto e = in_store())
    return put_in_front(F, F.free_slot(), *e);
  Entry e = open(Line, Sample);
  if(!e.data)
    return nullptr; // No file: not remembered without a cell to key it.
  std::shared_ptr<RasterImage> evicted;
  {
    const std::scoped_lock lk(st.m);
    const std::size_t capacity =
        static_cast<std::size_t>(number_tile_) +
        std::max<std::size_t>(fronts_->number_front_locked(), 1) - 1;
    while(!st.slot.empty() && st.slot.size() >= capacity) {
      auto old = std::ranges::min_element(
          st.slot, [](const Slot& A, const Slot& B) { return A.seq < B.seq; });
      evicted = std::move(old->entry.data);
      st.slot.erase(old);
    }
    st.slot.push_back(Slot{.key = 0, .entry = e, .seq = ++st.seq});
  }
  std::size_t k = F.entry.size();
  if(evicted)
    for(std::size_t j = 0; j < F.entry.size(); ++j)
      if(F.entry[j].data == evicted) {
        k = j;
        F.entry[j] = Entry();
        break;
      }
  if(k == F.entry.size())
    k = F.free_slot();
  return put_in_front(F, k, e);
}

//-----------------------------------------------------------------------
/// A read where there is no file: the fill value, or NoCoverage.
//-----------------------------------------------------------------------

int RasterMultifile::no_coverage(int Line, int Sample, const char* What) const
{
  if(no_coverage_is_error_) {
    NoCoverage e(std::string("Attempt to ") + What +
                 " data where we don't have a file in RasterMultifile.");
    e << " Location: " << *ground_coordinate(ImageCoordinate(Line, Sample));
    throw e;
  }
  return no_coverage_fill_value_;
}

void RasterMultifile::no_coverage_write(int Line, int Sample) const
{
  NoCoverage e("Attempt to write data where we don't have a file in "
               "RasterMultifile.");
  e << " Location: " << *ground_coordinate(ImageCoordinate(Line, Sample));
  throw e;
}

//-----------------------------------------------------------------------
/// Read a subset of the data.
//-----------------------------------------------------------------------

void RasterMultifile::read_into(int Lstart, int Sstart,
                                const RasterView& Res) const
{
  auto Number_line = static_cast<int>(Res.extent(0));
  auto Number_sample = static_cast<int>(Res.extent(1));
  // See if data is all in one file. If it is, then get the data from
  // that file.
  // (The entry is used before any other lookup in this thread, which
  // could replace it.)
  const Entry* e = lookup(Lstart, Sstart);
  if(e && e->contains(Lstart + Number_line - 1, Sstart + Number_sample - 1)) {
    std::unique_lock<std::recursive_mutex> lk;
    if(e->serial)
      lk = std::unique_lock(serial_io_mutex());
    e->data->read_into(Lstart - e->line_offset, Sstart - e->sample_offset, Res);
    return;
  }
  // Otherwise just read each line and sample
  for(int i = 0; i < Number_line; ++i)
    for(int j = 0; j < Number_sample; ++j)
      Res[i, j] = (*this)(Lstart + i, Sstart + j);
}

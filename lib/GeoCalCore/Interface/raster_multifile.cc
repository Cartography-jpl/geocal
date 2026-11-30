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

RasterMultifile::Entry RasterMultifile::open(int Line, int Sample,
                                             const long* Key) const
{
  RasterMultifileTile t;
  {
    const std::scoped_lock lk(serial_io_mutex());
    const RunSerially serial;
    t = Key ? get_cell_file(*Key, Line, Sample) : get_file(Line, Sample);
  }
  number_file_read_.fetch_add(1, std::memory_order_relaxed);
  Entry e;
  if(!t.data)
    return e;
  e.line_offset = t.line_offset;
  e.sample_offset = t.sample_offset;
  e.number_line = t.data->number_line();
  e.number_sample = t.data->number_sample();
  // Only a multifile marked thread safe is read from several threads;
  // an unmarked one makes a parallel call serial, so it needn't lock.
  e.serial = thread_safety_self() == ThreadSafety::THREAD_SAFE &&
             t.data->thread_safety() != ThreadSafety::THREAD_SAFE;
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
/// A pixel can be in the cells of several files (overlapping files, or a
/// file smaller than its cell); they are tried in file_cell's order, and
/// the first whose file really contains the pixel is used.
//-----------------------------------------------------------------------

const RasterMultifile::Entry* RasterMultifile::miss(Front& F, int Line,
                                                    int Sample) const
{
  range_check(Line, 0, number_line());
  range_check(Sample, 0, number_sample());
  RasterMultifileCell c;
  if(!file_cell(Line, Sample, c))
    return miss_unkeyed(F, Line, Sample);
  if(!c.has_file) {
    put_empty_in_front(F, Empty{.line_offset = c.line_offset,
                                .sample_offset = c.sample_offset,
                                .number_line = c.number_line,
                                .number_sample = c.number_sample});
    return nullptr;
  }
  // No file contains the pixel: the largest rectangle around it in the
  // first cell that misses the files tried and any other file.
  int l0 = c.line_offset, s0 = c.sample_offset;
  int l1 = l0 + c.number_line, s1 = s0 + c.number_sample;
  bool first = true;
  for(;;) {
    std::size_t k = 0;
    const Entry e = keyed_entry(F, c, Line, Sample, k);
    if(e.data && e.contains(Line, Sample))
      return put_in_front(F, k, e);
    if(e.data) {
      if(first)
        put_in_front(F, k, e); // For its own pixels.
      cut_around(Line, Sample, l0, s0, l1, s1, e.line_offset, e.sample_offset,
                 e.line_offset + e.number_line,
                 e.sample_offset + e.number_sample);
    }
    first = false;
    if(!other_file_cell(Line, Sample, c.key, c))
      break;
  }
  clip_no_file(Line, Sample, l0, s0, l1, s1);
  put_empty_in_front(F, Empty{.line_offset = l0,
                              .sample_offset = s0,
                              .number_line = l1 - l0,
                              .number_sample = s1 - s0});
  return nullptr;
}

//-----------------------------------------------------------------------
/// The file of cell C, from the store or opened (once, while other
/// threads asking for it wait). K is set to the front entry to put it
/// in (where a file the store dropped was, if this front has it).
/// The entry's data is null if the cell has no file after all.
//-----------------------------------------------------------------------

RasterMultifile::Entry
RasterMultifile::keyed_entry(Front& F, const RasterMultifileCell& C, int Line,
                             int Sample, std::size_t& K) const
{
  Store& st = *store_;
  auto find = [&] {
    return std::ranges::find_if(
        st.slot, [&](const Slot& S) { return S.keyed && S.key == C.key; });
  };
  std::unique_lock lk(st.m);
  fronts_->note_owner(F);
  for(;;) {
    auto it = find();
    if(it == st.slot.end())
      break;
    if(it->entry.data) {
      Entry e = it->entry;
      lk.unlock();
      K = F.free_slot();
      return e;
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
  st.slot.push_back(
      Slot{.keyed = true, .key = C.key, .entry = Entry(), .seq = ++st.seq});
  lk.unlock();
  // Where the dropped file was, if this front has it (one thread's
  // front then matches the store), else a free entry.
  K = F.entry.size();
  if(evicted)
    for(std::size_t j = 0; j < F.entry.size(); ++j)
      if(F.entry[j].data == evicted) {
        K = j;
        F.entry[j] = Entry();
        break;
      }
  if(K == F.entry.size())
    K = F.free_slot();
  evicted.reset(); // Close it (outside the store's lock).
  Entry e;
  try {
    e = open(Line, Sample, &C.key);
  } catch(...) {
    lk.lock();
    std::erase_if(st.slot, [&](const Slot& S) {
      return S.keyed && S.key == C.key && !S.entry.data;
    });
    const bool notify = st.nwait > 0;
    lk.unlock();
    if(notify)
      st.cv.notify_all();
    throw;
  }
  lk.lock();
  if(e.data)
    find()->entry = e;
  else
    std::erase_if(st.slot, [&](const Slot& S) {
      return S.keyed && S.key == C.key && !S.entry.data;
    });
  const bool notify = st.nwait > 0;
  lk.unlock();
  if(notify)
    st.cv.notify_all();
  return e;
}

void RasterMultifile::cut_around(int Line, int Sample, int& L0, int& S0,
                                 int& L1, int& S1, int X1, int Y1, int X2,
                                 int Y2)
{
  if(X1 >= L1 || X2 <= L0 || Y1 >= S1 || Y2 <= S0)
    return;
  std::array<std::array<int, 4>, 4> cand{};
  std::array<long, 4> area{};
  area.fill(-1);
  if(Line < X1) {
    cand[0] = {L0, S0, X1, S1};
    area[0] = static_cast<long>(X1 - L0) * (S1 - S0);
  }
  if(Line >= X2) {
    cand[1] = {X2, S0, L1, S1};
    area[1] = static_cast<long>(L1 - X2) * (S1 - S0);
  }
  if(Sample < Y1) {
    cand[2] = {L0, S0, L1, Y1};
    area[2] = static_cast<long>(L1 - L0) * (Y1 - S0);
  }
  if(Sample >= Y2) {
    cand[3] = {L0, Y2, L1, S1};
    area[3] = static_cast<long>(L1 - L0) * (S1 - Y2);
  }
  const auto best =
      static_cast<std::size_t>(std::ranges::max_element(area) - area.begin());
  if(area[best] < 0)
    return; // The range contains the pixel: nothing to cut.
  L0 = cand[best][0];
  S0 = cand[best][1];
  L1 = cand[best][2];
  S1 = cand[best][3];
}

//-----------------------------------------------------------------------
/// Add E to the store as an unkeyed entry (found by its bounds), if
/// it isn't there already, dropping the files opened longest ago until
/// there is room.
//-----------------------------------------------------------------------

void RasterMultifile::add_unkeyed(const Entry& E) const
{
  Store& st = *store_;
  std::shared_ptr<RasterImage> evicted;
  const std::scoped_lock lk(st.m);
  if(std::ranges::any_of(st.slot, [&](const Slot& S) {
       return S.entry.data && S.entry.line_offset == E.line_offset &&
              S.entry.sample_offset == E.sample_offset &&
              S.entry.number_line == E.number_line &&
              S.entry.number_sample == E.number_sample;
     }))
    return;
  const std::size_t capacity =
      static_cast<std::size_t>(number_tile_) +
      std::max<std::size_t>(fronts_->number_front_locked(), 1) - 1;
  // Loaded ones only: a keyed lookup in another thread may have an
  // entry being opened.
  while(st.slot.size() >= capacity) {
    auto old = st.slot.end();
    for(auto it = st.slot.begin(); it != st.slot.end(); ++it)
      if(it->entry.data && (old == st.slot.end() || it->seq < old->seq))
        old = it;
    if(old == st.slot.end())
      break;
    evicted = std::move(old->entry.data);
    st.slot.erase(old);
  }
  st.slot.push_back(
      Slot{.keyed = false, .key = 0, .entry = E, .seq = ++st.seq});
  // evicted closes after the lock is released (declared before it).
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
  add_unkeyed(e);
  return put_in_front(F, F.free_slot(), e);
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
  if(!e) {
    // All in one cell with no file: fill it (or throw) at once.
    const Front& f = fronts_->get();
    for(const Empty& x : f.empty)
      if(x.contains(Lstart, Sstart) &&
         x.contains(Lstart + Number_line - 1, Sstart + Number_sample - 1)) {
        const int v = no_coverage(Lstart, Sstart, "read");
        for(int i = 0; i < Number_line; ++i)
          for(int j = 0; j < Number_sample; ++j)
            Res[i, j] = v;
        return;
      }
  }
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

//-----------------------------------------------------------------------
/// Return a subset of the image as doubles, the files' real values.
//-----------------------------------------------------------------------

blitz::Array<double, 2> RasterMultifile::read_double(int Lstart, int Sstart,
                                                     int Number_line,
                                                     int Number_sample) const
{
  check_read_size(Number_line, Number_sample);
  range_check(Lstart, 0, number_line() - (Number_line - 1));
  range_check(Sstart, 0, number_sample() - (Number_sample - 1));
  blitz::Array<double, 2> res(Number_line, Number_sample);
  if(Number_line == 0 || Number_sample == 0)
    return res;
  // All in one file: read it from that file (the entry is used before
  // any other lookup in this thread, which could replace it).
  const Entry* e = lookup(Lstart, Sstart);
  if(e && e->contains(Lstart + Number_line - 1, Sstart + Number_sample - 1)) {
    std::unique_lock<std::recursive_mutex> lk;
    if(e->serial)
      lk = std::unique_lock(serial_io_mutex());
    res =
        e->data->read_double(Lstart - e->line_offset, Sstart - e->sample_offset,
                             Number_line, Number_sample);
    return res;
  }
  // Otherwise each line and sample (a cell with no file gives the fill
  // value, or throws).
  for(int i = 0; i < Number_line; ++i)
    for(int j = 0; j < Number_sample; ++j)
      res(i, j) = unchecked_read_double(Lstart + i, Sstart + j);
  return res;
}

#pragma once
#include "raster_image_variable.h"
#include "thread_fronts.h"
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace GeoCal {
/****************************************************************/ /**
  This is a single file used by RasterMultifile
*******************************************************************/

struct RasterMultifileTile {
  //-----------------------------------------------------------------------
  /// Default constructor
  //-----------------------------------------------------------------------

  RasterMultifileTile()
    : data(static_cast<RasterImage*>(nullptr)), line_offset(-1),
      sample_offset(-1)
  {
  }

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  RasterMultifileTile(const std::shared_ptr<RasterImage>& d, int loff, int soff)
    : data(d), line_offset(loff), sample_offset(soff)
  {
  }

  //-----------------------------------------------------------------------
  /// Underlying data.
  //-----------------------------------------------------------------------

  std::shared_ptr<RasterImage> data;

  //-----------------------------------------------------------------------
  /// Offset from the start of the whole image to the data in this file
  //-----------------------------------------------------------------------

  int line_offset;

  //-----------------------------------------------------------------------
  /// Offset from the start of the whole image to the data in this file
  //-----------------------------------------------------------------------

  int sample_offset;

  //-----------------------------------------------------------------------
  /// Return true if Line and Sample is in this file, false otherwise.
  //-----------------------------------------------------------------------

  bool in_tile(int Line, int Sample) const
  {
    if(!data)
      return false;
    if(Line < line_offset || Sample < sample_offset)
      return false;
    if(Line - line_offset < data->number_line() &&
       Sample - sample_offset < data->number_sample())
      return true;
    return false;
  }

  //-----------------------------------------------------------------------
  /// Read data.
  //-----------------------------------------------------------------------

  int unchecked_read(int Line, int Sample) const
  {
    return data->unchecked_read(Line - line_offset, Sample - sample_offset);
  }

  double unchecked_read_double(int Line, int Sample) const
  {
    return data->unchecked_read_double(Line - line_offset,
                                       Sample - sample_offset);
  }

  //-----------------------------------------------------------------------
  /// Write data.
  //-----------------------------------------------------------------------

  void unchecked_write(int Line, int Sample, int Val) const
  {
    data->unchecked_write(Line - line_offset, Sample - sample_offset, Val);
  }
  void unchecked_write(int Line, int Sample, double Val) const
  {
    data->unchecked_write(Line - line_offset, Sample - sample_offset, Val);
  }
};

//-----------------------------------------------------------------------
/// Where a file of a RasterMultifile is (or would be): the cell that
/// covers a pixel, found without opening the file (see
/// RasterMultifile::file_cell). Key identifies the file (or the empty
/// cell); Has_file is false where there is no file.
//-----------------------------------------------------------------------

struct RasterMultifileCell {
  long key = 0;
  int line_offset = 0;
  int sample_offset = 0;
  int number_line = 0;
  int number_sample = 0;
  bool has_file = false;
};

//-----------------------------------------------------------------------
/// One process wide recursive mutex for I/O through libraries that are
/// serial (the VICAR RTL, and GDAL drivers on the deny list of
/// GdalBase::driver_thread_safe). A RasterMultifile takes it to open a
/// file, and to read a file that turned out not to be thread safe.
/// Lock order: this, then a GDAL dataset's lock (gdal_dataset_mutex)
/// inside the read; never the reverse.
//-----------------------------------------------------------------------

std::recursive_mutex& serial_io_mutex();

/****************************************************************/ /**
  There are certain larger data sets that are made up of a number of
  separate files all in the same map projection that cover a large
  area. For example, the SRTM data available through AFIDS. This class
  captures the common functionality needed to deal with those files.
  The data is stitched together by either reading one file or the
  other, there is no smoothing done by this class between 
  neighboring files.

  Note that if you are creating a derived class, LocationToFile may be
  a useful class to use.

  In general, the area covered by this RasterMultifile will not
  be fully covered by the separate files (e.g., there are tiles
  missing in the SRTM). Depending on the application, trying to read
  data where we don't have a file will either be an error, or
  acceptable and we want to return a fill value instead. To handle
  this, derived classes return a RasterMultifileTile with data =
  0. Then, depending on the value of No_coverage_is_error we either
  let the exception be thrown or we catch it and substitute a fill
  value for the attempted read.

  The open files are kept in a store shared by the threads reading the
  object, and each thread keeps its last Number_tile files (and a few
  cells with no file) in its own front (ThreadFronts), so a pixel in
  one of them is read without a lock. A derived class that can say
  which file covers a pixel without opening it (file_cell) lets each
  file be opened once, by one thread, while the others go on with
  other files; one that can't has its opens made one at a time. The
  store holds Number_tile files plus one per other thread using the
  object, and drops the one opened longest ago. A cell with no file is
  remembered too (a few per front), so a pixel there doesn't look for
  the file again.

  Every open holds serial_io_mutex() (an open may go through the VICAR
  RTL, and the driver or fallback is only known after it), and in a
  multifile marked thread safe so does every read of a file that isn't
  (a VicarRasterImage fallback, or a GDAL driver on the deny list), so
  those are read one at a time across the process. Opens are rare
  next to reads; a store too small for the access pattern, so threads
  reopen files all the time, is a Number_tile problem.

  Limits: at most the store plus (threads x Number_tile) files are
  open, and each open GdalRasterImage has its own tile store and
  fronts, so memory scales the same way. With a large Number_tile and
  many threads, GDAL files can approach the process's file descriptor
  limit (often 1024).

  Thread safety: the class itself is marked by each derived class
  (exactly that class, see thread_safety_self in CartLabMultifile's
  derived classes), since whether the files are safe depends on how it
  opens them. The writes need exclusive use.
*******************************************************************/

class RasterMultifile : public RasterImageVariable {
public:
  //-----------------------------------------------------------------------
  /// Return pixel value at given line and sample.
  //-----------------------------------------------------------------------

  int unchecked_read(int Line, int Sample) const override
  {
    const Entry* e = lookup(Line, Sample);
    if(!e)
      return no_coverage(Line, Sample, "read");
    if(e->serial) {
      const std::scoped_lock lk(serial_io_mutex());
      return e->data->unchecked_read(Line - e->line_offset,
                                     Sample - e->sample_offset);
    }
    return e->data->unchecked_read(Line - e->line_offset,
                                   Sample - e->sample_offset);
  }

  double unchecked_read_double(int Line, int Sample) const override
  {
    const Entry* e = lookup(Line, Sample);
    if(!e)
      return no_coverage(Line, Sample, "read");
    if(e->serial) {
      const std::scoped_lock lk(serial_io_mutex());
      return e->data->unchecked_read_double(Line - e->line_offset,
                                            Sample - e->sample_offset);
    }
    return e->data->unchecked_read_double(Line - e->line_offset,
                                          Sample - e->sample_offset);
  }

  //-----------------------------------------------------------------------
  /// Return a subset of the image.
  //-----------------------------------------------------------------------

  void read_into(int Lstart, int Sstart, const RasterView& Res) const override;
  blitz::Array<double, 2> read_double(int Lstart, int Sstart, int Number_line,
                                      int Number_sample) const override;

  //-----------------------------------------------------------------------
  /// True: the files may hold real values (a Float32 DEM tile), and
  /// which they hold is only known once one is open. read_double reads
  /// each file's own read_double, so for files of integers the values
  /// are the same as the int read (Phase 11 decision D6).
  //-----------------------------------------------------------------------

  bool copy_needs_double() const override { return true; }

  //-----------------------------------------------------------------------
  /// Write the pixel value to the given location. Needs exclusive use.
  //-----------------------------------------------------------------------

  void unchecked_write(int Line, int Sample, int Val) override
  {
    const Entry* e = lookup(Line, Sample);
    if(!e)
      no_coverage_write(Line, Sample);
    const std::scoped_lock lk(serial_io_mutex());
    e->data->unchecked_write(Line - e->line_offset, Sample - e->sample_offset,
                             Val);
  }
  void unchecked_write(int Line, int Sample, double Val) override
  {
    const Entry* e = lookup(Line, Sample);
    if(!e)
      no_coverage_write(Line, Sample);
    const std::scoped_lock lk(serial_io_mutex());
    e->data->unchecked_write(Line - e->line_offset, Sample - e->sample_offset,
                             Val);
  }

  //-----------------------------------------------------------------------
  /// Write to a stream.
  //-----------------------------------------------------------------------

  void print(std::ostream& Os) const override
  {
    Os << "RasterMultifile " << number_line() << " x " << number_sample()
       << "\n"
       << "  Map info: " << map_info() << "\n";
  }

  //-----------------------------------------------------------------------
  /// If true, we throw an error if we try to read an area with no data.
  //-----------------------------------------------------------------------

  bool no_coverage_is_error() const { return no_coverage_is_error_; }

  //-----------------------------------------------------------------------
  /// Fill value to return for areas with no coverage.
  //-----------------------------------------------------------------------

  int no_coverage_fill_value() const { return no_coverage_fill_value_; }

  //-----------------------------------------------------------------------
  /// Number of files each thread keeps open.
  //-----------------------------------------------------------------------

  int number_tile() const { return number_tile_; }

  //-----------------------------------------------------------------------
  /// Number of files we have opened.
  //-----------------------------------------------------------------------

  int number_file_read() const
  {
    return number_file_read_.load(std::memory_order_relaxed);
  }

  //-----------------------------------------------------------------------
  /// Set number of files we have read back to zero.
  //-----------------------------------------------------------------------

  void reset_number_file_read()
  {
    number_file_read_.store(0, std::memory_order_relaxed);
  }

  //-----------------------------------------------------------------------
  /// Number of files in the store (for tests).
  //-----------------------------------------------------------------------

  std::size_t number_file_in_store() const;

protected:
  //-----------------------------------------------------------------------
  /// Close the open files and forget the cached lookups, so the next
  /// read opens the file get_file gives then. For a derived class that
  /// changes which file covers a pixel (CartLabMultifile's
  /// change_to_geodetic360). Not thread safe.
  //-----------------------------------------------------------------------

  void reset_file_cache()
  {
    store_ = std::make_unique<Store>();
    fronts_ = std::make_unique<ThreadFronts<Front>>(
        [N = static_cast<std::size_t>(number_tile_)] {
          return std::make_unique<Front>(N);
        });
  }

  //-----------------------------------------------------------------------
  /// Default constructor. Make sure to update map_info_ yourself if you
  /// use this.
  //-----------------------------------------------------------------------

  explicit RasterMultifile(int Number_tile, bool No_coverage_is_error = true,
                           int No_coverage_fill_value = -1)
  {
    init(Number_tile, No_coverage_is_error, No_coverage_fill_value);
  }

  RasterMultifile() { init(); }

  void init(int Number_tile = 4, bool No_coverage_is_error = true,
            int No_coverage_fill_value = -1);

  //-----------------------------------------------------------------------
  /// Constructor.
  //-----------------------------------------------------------------------

  explicit RasterMultifile(const MapInfo& M, int Number_tile = 4,
                           bool No_coverage_is_error = true,
                           int No_coverage_fill_value = -1)
    : RasterImageVariable(M)
  {
    init(Number_tile, No_coverage_is_error, No_coverage_fill_value);
  }

  //-----------------------------------------------------------------------
  /// Return file for given line and sample. Called from several threads
  /// at once (for different files), with serial_io_mutex() held. A class
  /// marked thread safe that doesn't give file_cell must not return a
  /// tile that overlaps another file's pixels (a fill tile, say): its
  /// tiles are found by their bounds, so which one serves a pixel would
  /// depend on the order threads read in.
  //-----------------------------------------------------------------------

  virtual RasterMultifileTile get_file(int Line, int Sample) const = 0;

  //-----------------------------------------------------------------------
  /// The cell (file, or empty cell) that covers Line and Sample, without
  /// opening anything; false if the derived class can't say (then the
  /// opens are made one at a time). get_file for a pixel in a cell with
  /// a file must return that file. Called from several threads at once.
  //-----------------------------------------------------------------------

  virtual bool file_cell(int UNUSED(Line), int UNUSED(Sample),
                         RasterMultifileCell& UNUSED(C)) const
  {
    return false;
  }

  //-----------------------------------------------------------------------
  /// The next cell with a file that covers Line and Sample after cell
  /// After_key (in file_cell's order), for a pixel in several cells
  /// (overlapping files, or a file smaller than its cell); false if
  /// there are no more. The default has none.
  //-----------------------------------------------------------------------

  virtual bool other_file_cell(int UNUSED(Line), int UNUSED(Sample),
                               long UNUSED(After_key),
                               RasterMultifileCell& UNUSED(C)) const
  {
    return false;
  }

  //-----------------------------------------------------------------------
  /// Open the file of the cell Key (from file_cell; Line and Sample are
  /// a pixel in the cell), even if the pixel turns out to be outside the
  /// file (a file smaller than its cell): no fill tiles. The default is
  /// get_file. Called like get_file.
  //-----------------------------------------------------------------------

  virtual RasterMultifileTile get_cell_file(long UNUSED(Key), int Line,
                                            int Sample) const
  {
    return get_file(Line, Sample);
  }

  //-----------------------------------------------------------------------
  /// Cut the rectangle [L0, L1) x [S0, S1), which contains Line and
  /// Sample, so no file overlaps it other than ones that contain the
  /// pixel (for a cell with no file around the pixel). The default does
  /// nothing.
  //-----------------------------------------------------------------------

  virtual void clip_no_file(int UNUSED(Line), int UNUSED(Sample),
                            int& UNUSED(L0), int& UNUSED(S0), int& UNUSED(L1),
                            int& UNUSED(S1)) const
  {
  }

  //-----------------------------------------------------------------------
  /// Cut the rectangle [L0, L1) x [S0, S1) around the pixel so it misses
  /// the range [X1, X2) x [Y1, Y2) (lines, samples), which doesn't
  /// contain the pixel: on a side where the pixel is outside it, the
  /// side keeping the most area. Nothing if they don't overlap.
  //-----------------------------------------------------------------------

  static void cut_around(int Line, int Sample, int& L0, int& S0, int& L1,
                         int& S1, int X1, int Y1, int X2, int Y2);

  //-----------------------------------------------------------------------
  /// If true, we throw an error if we try to read an area with no data.
  //-----------------------------------------------------------------------

  bool no_coverage_is_error_{};

  //-----------------------------------------------------------------------
  /// Fill value to return for areas with no coverage.
  //-----------------------------------------------------------------------

  int no_coverage_fill_value_{};

private:
  // An open file, as a front holds it (its bounds, and the file).
  struct Entry {
    int line_offset = 0;
    int sample_offset = 0;
    int number_line = 0; // 0: empty
    int number_sample = 0;
    bool serial = false; // Read it under serial_io_mutex().
    std::shared_ptr<RasterImage> data;
    bool contains(int Line, int Sample) const
    {
      return static_cast<unsigned>(Line - line_offset) <
                 static_cast<unsigned>(number_line) &&
             static_cast<unsigned>(Sample - sample_offset) <
                 static_cast<unsigned>(number_sample);
    }
  };
  // A cell with no file.
  struct Empty {
    int line_offset = 0;
    int sample_offset = 0;
    int number_line = 0;
    int number_sample = 0;
    bool contains(int Line, int Sample) const
    {
      return static_cast<unsigned>(Line - line_offset) <
                 static_cast<unsigned>(number_line) &&
             static_cast<unsigned>(Sample - sample_offset) <
                 static_cast<unsigned>(number_sample);
    }
  };
  static constexpr std::size_t number_empty_front = 4;
  struct Front {
    explicit Front(std::size_t N) : entry(N) {}
    std::vector<Entry> entry;
    std::size_t next = 0;
    std::array<Empty, number_empty_front> empty{};
    std::size_t next_empty = 0;
    std::size_t free_slot()
    {
      for(std::size_t j = 0; j < entry.size(); ++j)
        if(!entry[j].data)
          return j;
      const std::size_t k = next;
      next = (next + 1) % entry.size();
      return k;
    }
  };
  struct Slot {
    bool keyed = true; ///< False: found by its bounds (no file_cell key).
    long key = 0;
    Entry entry; // entry.data null while it is being opened.
    std::uint64_t seq = 0;
  };
  // A pixel's entry in the calling thread's front, or null for no file.
  const Entry* lookup(int Line, int Sample) const
  {
    Front& f = fronts_->get();
    for(const Entry& e : f.entry)
      if(e.contains(Line, Sample))
        return &e;
    for(const Empty& e : f.empty)
      if(e.contains(Line, Sample))
        return nullptr;
    return miss(f, Line, Sample);
  }
  const Entry* miss(Front& F, int Line, int Sample) const;
  const Entry* miss_unkeyed(Front& F, int Line, int Sample) const;
  const Entry* put_in_front(Front& F, std::size_t K, const Entry& E) const;
  void put_empty_in_front(Front& F, const Empty& E) const;
  Entry open(int Line, int Sample, const long* Key = nullptr) const;
  Entry keyed_entry(Front& F, const RasterMultifileCell& C, int Line,
                    int Sample, std::size_t& K) const;
  void add_unkeyed(const Entry& E) const;
  int no_coverage(int Line, int Sample, const char* What) const;
  [[noreturn]] void no_coverage_write(int Line, int Sample) const;

  int number_tile_ = 4;
  mutable std::atomic<int> number_file_read_{0};
  // The store; a unique_ptr so the object stays movable for
  // serialization's construction.
  struct Store {
    std::mutex m;
    std::condition_variable cv;
    std::size_t nwait = 0;
    std::vector<Slot> slot;
    std::uint64_t seq = 0;
    std::mutex open_m; // Opens one at a time when file_cell can't say.
  };
  std::unique_ptr<Store> store_;
  std::unique_ptr<ThreadFronts<Front>> fronts_;
  GEOCAL_SERIALIZABLE_SPLIT();
};

}

GEOCAL_EXPORT_KEY(RasterMultifile);

#pragma once
#include "tiled_file.h"
#include "archive_path.h"
#include "string_to_number.h"
#include "map_info.h"
#include "geocal_rpc.h"
#include <gdal_priv.h>
#include <ogr_spatialref.h>
#include <iostream>
#include <memory>
#include <atomic>
#include <mutex>
#include <typeinfo>
#include <optional>
#include <string>

namespace GeoCal {
namespace GdalRegister {
void gdal_register();
}

namespace GdalType {
template<class T> int gdal_data_type();
template<> inline int gdal_data_type<GByte>()
{
  return GDT_Byte;
}
template<> inline int gdal_data_type<GUInt16>()
{
  return GDT_UInt16;
}
template<> inline int gdal_data_type<GInt16>()
{
  return GDT_Int16;
}
template<> inline int gdal_data_type<GUInt32>()
{
  return GDT_UInt32;
}
template<> inline int gdal_data_type<GInt32>()
{
  return GDT_Int32;
}
template<> inline int gdal_data_type<float>()
{
  return GDT_Float32;
}
template<> inline int gdal_data_type<double>()
{
  return GDT_Float64;
}

// Not sure how to handle complex data. For now, we don't actually
// need this, so I'll just leave this commented out.

//     template<> inline int gdal_data_type<GDT_CInt16>() {return GDT_CInt16;}
//     template<> inline int gdal_data_type<GDT_CInt32>() {return GDT_CInt32;}
//     template<> inline int gdal_data_type<GDT_CFloat32>() {return GDT_CFloat32;}
//     template<> inline int gdal_data_type<GDT_CFloat64>() {return GDT_CFloat64;}

template<class T> struct Conv {};
template<> struct Conv<int> {
  static int conv(const char* M)
  {
    if(M[0] == '(') // Skip leading "("
      return parse_int(M + 1);
    return parse_int(M);
  }
};
template<> struct Conv<double> {
  static double conv(const char* M)
  {
    if(M[0] == '(') // Skip leading "("
      return parse_double(M + 1);
    return parse_double(M);
  }
};
template<> struct Conv<std::string> {
  static std::string conv(const char* M) { return M; }
};
template<class T, std::size_t D> struct Conv<std::array<T, D>> {
  static std::array<T, D> conv(const char* M)
  {
    std::istringstream is(M);
    std::array<T, D> res{};
    for(std::size_t i = 0; i < D; ++i)
      is >> res[i];
    return res;
  }
};
}

//-----------------------------------------------------------------------
/// The lock for GDAL dataset D. A GDAL dataset (and its bands) can't be
/// used from two threads at once, and several geocal objects can share
/// one dataset (the bands of a GdalMultiBand, or anything given
/// data_set()), so every call into GDAL on a dataset that may be shared
/// holds this lock: geocal's own (reading and writing tiles, metadata,
/// map info, RPC) do, and code calling GDAL itself through data_set()
/// or raster_band() must too, if other threads may use the dataset:
///
///     const std::scoped_lock lk(gdal_dataset_mutex(*img.data_set()));
///
/// It is recursive, so a function holding it can call another that
/// takes it. One mutex per dataset, kept in a table: an entry is made
/// on first use, and removed when a dataset made by gdal_dataset_ptr is
/// closed (a dataset made elsewhere keeps its entry; a later dataset at
/// the same address then shares the mutex, which only adds waiting).
/// Rules, which the recursion makes easy to break:
/// - Hold it only around the GDAL calls, never while waiting for other
///   threads.
/// - Never drop the last reference to the dataset while holding its
///   lock: closing the dataset destroys the mutex.
/// - Never hold one dataset's lock while taking another's (two threads
///   doing that in opposite orders deadlock). A function that reads one
///   dataset to make another (gdal_create_copy) locks only the source;
///   the new one isn't shared yet.
//-----------------------------------------------------------------------

std::recursive_mutex& gdal_dataset_mutex(const GDALDataset& D);

namespace GdalDatasetMutexDetail {
void erase(const GDALDataset* D);
}

//-----------------------------------------------------------------------
/// Take ownership of a dataset GDAL returned (GDALOpen, Create,
/// CreateCopy, ...), closing it with GDALClose rather than delete (and
/// removing its gdal_dataset_mutex). Null gives an empty pointer.
//-----------------------------------------------------------------------

inline std::shared_ptr<GDALDataset> gdal_dataset_ptr(GDALDataset* D)
{
  if(!D)
    return {};
  return {D, [](GDALDataset* P) {
            GdalDatasetMutexDetail::erase(P);
            GDALClose(GDALDataset::ToHandle(P));
          }};
}

void gdal_check_write(CPLErr Status, const std::string& What,
                      const std::string& Fname);
void gdal_flush_dataset(GDALDataset& D);
void gdal_close_dataset(std::shared_ptr<GDALDataset>& D);

std::shared_ptr<GDALDataset>
gdal_openex(const std::string& Fname, bool Update = false,
            const std::string& Allowed_drivers = "",
            const std::string& Open_options = "",
            const std::string& Sibling_files = "");
GDALDataType gdal_band_type(const std::string& Fname, int Band_id = 1);
std::string gdal_driver_name(const std::string& Fname);
bool gdal_has_map_info(const std::string& Fname);
std::optional<double> gdal_length_unit_scale(const std::string& Unit);
bool gdal_has_rpc(const GDALDataset& D);
Rpc gdal_rpc(const std::string& Fname);
Rpc gdal_rpc(const GDALDataset& D);
void gdal_rpc(GDALDataset& D, const Rpc& R);
// No RSM support yet
void gdal_map_info(GDALDataset& D, const MapInfo& M);
std::shared_ptr<GDALDataset>
gdal_create_dataset(const std::string& Fname, const std::string& Driver_name,
                    int Number_line, int Number_sample, int Number_band,
                    GDALDataType Dt, const std::string& Options);
std::shared_ptr<GDALDataset> gdal_create_copy(const std::string& Fname,
                                              const std::string& Driver_name,
                                              const GDALDataset& Source_dataset,
                                              const std::string& Options,
                                              bool Log_progress = false);
std::shared_ptr<GDALDataset>
gdal_create_erdas(const std::string& Fname, const GDALDataset& Source_dataset,
                  bool Log_progress = false);

/****************************************************************/ /**
  Base class of Gdal<T>. This contains the portion that doesn't depend
  on T.

  Thread safety: every GDAL call holds a recursive mutex for the
  dataset (gdal_dataset_mutex, one per GDALDataset, so objects sharing a
  dataset, GdalMultiBand or ArgusOrbitData, share it too; lock()). A
  Gdal<T> opened read only through a driver that isn't on the deny list
  (driver_thread_safe: VRT, DERIVED, VICAR, HDF4, HDF4Image, HDF5,
  HDF5Image, netCDF, KEA, BAG) reports THREAD_SAFE and shares its tiles
  between threads. Opened for update, or through a denied driver, it
  is NOT_THREAD_SAFE: one thread at a time. Rules for the lock: never
  drop the last reference to a dataset while holding its lock, and
  never hold two datasets' locks.
*******************************************************************/

class GdalBase : public Printable<GdalBase> {
public:
  using index = TiledFileBase<2>::index; ///<< Index type

  //-----------------------------------------------------------------------
  // Close a file. Normally you don't need to directly call this since
  // this is automatically done by the destructor. But this is useful to
  // have for use by Ruby.
  //
  // Note that this delete the reference to the pointer to the
  // GDALDataset. If this is the only reference, that closes the file.
  // If there are other copies around the file isn't actually closed.
  // The way this is used from Ruby this doesn't matter - we only have
  // one copy of a GDALDataset at a time.
  //
  // Needs exclusive use of the object (no other thread may use it).
  //-----------------------------------------------------------------------

  void close()
  {
    if(!is_closed()) {
      // Not holding the dataset's lock: if this is the last reference,
      // closing removes the lock.
      mutex_.store(nullptr, std::memory_order_relaxed);
      raster_band_ = nullptr;
      // Throws if this was the last reference and GDAL failed to write
      // the file (we are closed either way).
      gdal_close_dataset(data_set_);
    }
  }

  //-----------------------------------------------------------------------
  // True if we are already closed.
  //-----------------------------------------------------------------------

  bool is_closed() const { return data_set_ == nullptr; }

  //-----------------------------------------------------------------------
  /// The underlying dataset object. Throws if the file was closed.
  //-----------------------------------------------------------------------

  const std::shared_ptr<GDALDataset>& data_set() const
  {
    check_open();
    return data_set_;
  }

  //-----------------------------------------------------------------------
  /// Throw if the file was closed (close()).
  //-----------------------------------------------------------------------

  void check_open() const
  {
    if(is_closed())
      throw Exception("File has already been closed");
  }

  //-----------------------------------------------------------------------
  /// Lock the dataset (gdal_dataset_mutex) for calls into GDAL. Throws
  /// if the file was closed.
  //-----------------------------------------------------------------------

  [[nodiscard]] std::unique_lock<std::recursive_mutex> lock() const
  {
    check_open();
    // Looked up in gdal_dataset_mutex's table once, then kept: it lives
    // as long as the dataset, which we hold until close().
    std::recursive_mutex* m = mutex_.load(std::memory_order_acquire);
    if(!m) {
      m = &gdal_dataset_mutex(*data_set_);
      mutex_.store(m, std::memory_order_release);
    }
    return std::unique_lock(*m);
  }

  //-----------------------------------------------------------------------
  /// Flush data to disk
  //-----------------------------------------------------------------------

  void flush() const
  {
    if(!is_closed()) {
      const auto lk = lock();
      // Nothing to write for a read only dataset, and FlushCache would
      // drop GDAL's block cache for everything reading it.
      if(data_set_->GetAccess() == GA_ReadOnly)
        return;
      gdal_flush_dataset(*data_set_);
    }
  }

  std::vector<std::string> file_names() const;
  std::vector<std::string> resolved_file_names() const;
  //-----------------------------------------------------------------------
  //-----------------------------------------------------------------------
  /// True if the dataset's driver can be read from several threads
  /// under gdal_dataset_mutex. Not for the drivers that share a library
  /// or other datasets beyond this one (the list is in the .cc):
  /// VRT (its sources can be shared with other datasets), the VICAR
  /// plugin (the VICAR RTL is serial), HDF4, HDF5 and netCDF (geocal's
  /// own HDF code calls those libraries without GDAL's locks). False for
  /// a closed file.
  //-----------------------------------------------------------------------

  bool driver_thread_safe() const;

  /// The file names, as written and resolved (see ArchivePath).
  //-----------------------------------------------------------------------
  const std::vector<ArchivePath>& archive_paths() const { return fpaths_; }
  virtual bool has_map_info() const;
  virtual bool has_rpc() const { return gdal_has_rpc(*data_set()); }
  virtual MapInfo map_info() const;
  virtual void map_info(const MapInfo& M)
  {
    check_not_reduced("map_info");
    gdal_map_info(*data_set(), M);
  }
  std::string linear_unit_name() const;
  double linear_unit_scale() const;
  std::optional<double> vertical_linear_unit_scale() const;
  //-----------------------------------------------------------------------
  /// The unit type of the band (GDALRasterBand::GetUnitType()), e.g.
  /// "m" or "ft", or an empty string if the file doesn't give one.
  //-----------------------------------------------------------------------
  std::string unit_type() const
  {
    const auto lk = lock();
    check_open();
    const char* u = raster_band_->GetUnitType();
    return u ? u : "";
  }
  double no_data_value() const
  {
    const auto lk = lock();
    return raster_band_->GetNoDataValue();
  }

  //-----------------------------------------------------------------------
  /// The underlying GDALRasterBand object.
  //-----------------------------------------------------------------------

  GDALRasterBand& raster_band()
  {
    check_open();
    return *raster_band_;
  }
  GDALRasterBand* raster_band_ptr() { return raster_band_; }

  //-----------------------------------------------------------------------
  /// The underlying GDALRasterBand object.
  //-----------------------------------------------------------------------

  const GDALRasterBand& raster_band() const
  {
    check_open();
    return *raster_band_;
  }

  //-----------------------------------------------------------------------
  /// Get a list of metadata keys for a given domain.
  //-----------------------------------------------------------------------

  std::vector<std::string> metadata_list(const std::string& Domain = "") const;

  //-----------------------------------------------------------------------
  /// This is a thin wrapper around GDALGetMetadataItem(). We determine if
  /// requested metadata can be read.
  //-----------------------------------------------------------------------

  bool has_metadata(const std::string& M, const std::string& Domain = "") const
  {
    const auto lk = lock();
    const char* v = data_set_->GetMetadataItem(M.c_str(), Domain.c_str());
    return (!v ? false : true);
  }

  //-----------------------------------------------------------------------
  /// This is a thin wrapper around GDALGetMetadataItem(). We read the
  /// requested metadata, and cast to the desired type. A
  /// MetadataMissing is thrown if we don't find the requested metadata.
  //-----------------------------------------------------------------------

  template<class S>
  S metadata(const std::string& M, const std::string& Domain = "") const
  {
    const auto lk = lock();
    const char* v = data_set_->GetMetadataItem(M.c_str(), Domain.c_str());
    if(!v)
      throw MetadataMissing("Metadata " + M + " isn't found in the file.");
    return GdalType::Conv<S>::conv(v);
  }

  //-----------------------------------------------------------------------
  /// This is a thin wrapper around GDALSetMetadataItem(). We write
  /// the requested metadata.
  //-----------------------------------------------------------------------

  void set_metadata(const std::string& M, const std::string& Val,
                    const std::string& Domain = "")
  {
    const auto lk = lock();
    data_set_->SetMetadataItem(M.c_str(), Val.c_str(), Domain.c_str());
  }

  //-----------------------------------------------------------------------
  /// Read metadata to determine Rpc. For a band of another size than
  /// the dataset (an overview), the Rpc is scaled to the band's pixels.
  //-----------------------------------------------------------------------

  Rpc rpc() const;
  void rpc(const Rpc& R)
  {
    if(is_closed())
      throw Exception("File has already been closed");
    check_not_reduced("rpc");
    // A file opened read only can't keep it (F5's question, P16: GDAL
    // kept it only in a PAM .aux.xml side file, when PAM is on, and
    // otherwise dropped it with no error).
    if(data_set()->GetAccess() != GA_Update) {
      Exception e;
      e << "Can't set the RPC of a file opened read only: open it for update";
      throw e;
    }
    gdal_rpc(*data_set(), R);
  }

  //-----------------------------------------------------------------------
  /// Throw if the band is an overview (a reduced size band) of the
  /// dataset: the dataset's metadata is for the full size, and the
  /// readers scale it to the band, so a set through an overview would
  /// write the overview's values as the full size's (P16 S16).
  //-----------------------------------------------------------------------

  void check_not_reduced(const std::string& What) const
  {
    if(!raster_band_)
      return;
    if(raster_band_->GetXSize() != data_set_->GetRasterXSize() ||
       raster_band_->GetYSize() != data_set_->GetRasterYSize()) {
      Exception e;
      e << "Can't set the " << What << " through an overview (a band of "
        << raster_band_->GetYSize() << " x " << raster_band_->GetXSize()
        << " in a dataset of " << data_set_->GetRasterYSize() << " x "
        << data_set_->GetRasterXSize()
        << "): set it on the full resolution image";
      throw e;
    }
  }
  virtual void print(std::ostream& Os) const;
protected:
  // The files we opened, as written and resolved (ArchivePath).
  std::vector<ArchivePath> fpaths_;
  //-----------------------------------------------------------------------
  /// Underlying dataset.
  //-----------------------------------------------------------------------

  std::shared_ptr<GDALDataset> data_set_;

  //-----------------------------------------------------------------------
  /// Underlying raster band. Note that although we have a pointer, the
  /// GDALDataset "owns" this - we don't do anything to handle the
  /// cleanup.
  //-----------------------------------------------------------------------

  mutable GDALRasterBand* raster_band_{};
  /// data_set_'s gdal_dataset_mutex, once lock() has looked it up.
  mutable std::atomic<std::recursive_mutex*> mutex_{nullptr};

  //-----------------------------------------------------------------------
  /// Size of file.
  //-----------------------------------------------------------------------
};

/****************************************************************/ /**
  Read and write files supported by GDAL library.

  The GDAL library is a library that supports a number of raster
  formats. It is the library used by GRASS, although it is separate
  and you don't need to use GRASS or even have it installed to use
  GDAL. There is a large number of formats supported, including ERDAS
  imagine, Arc/Info, TIFF and GeoTIFF, NITF, HDF, netCDF, and many
  others. Documentation can be found at http://www.gdal.org.

  This class provides a generic TiledFile interface. Other classes can
  read additional metadata to support additional features (e.g.,
  create a Dem or RasterImage).

  Note that the GDAL library reads each band separate. So if you have
  multiple bands, you'll need to create multiple Gdals.

  Note when using MapInfo, we have X (e.g., longitude) going in the
  sample direction, and Y (e.g., latitude) going in the line
  direction. This means that when reading data which is in line,
  sample order you need to swap these - e.g., we have (Y_index,
  X_index).
*******************************************************************/

template<class T> class Gdal : public TiledFile<T, 2>, public GdalBase {
public:
  using index = GdalBase::index;

  //-----------------------------------------------------------------------
  /// Constructor to read and/or write a new file (or an existing file where
  /// you want to share the GDALDataset with some other object). This
  /// constructor doesn't try to actually create the file, that is done
  /// outside of this class. Normally, you just call GDALDriver::Create for
  /// whatever driver you are using (see the GDAL documentation at the web
  /// site listed above for details)
  //-----------------------------------------------------------------------

  explicit Gdal(const std::shared_ptr<GDALDataset>& Data_set, int Band_id = 1,
                int Number_tile = 4, int Tile_number_line = -1,
                int Tile_number_sample = -1)
  {
    data_set_ = Data_set;
    initialize(Band_id, Number_tile, Tile_number_line, Tile_number_sample);
  }

  //-----------------------------------------------------------------------
  /// A band of Data_set, such as an overview band. Data_set must be the
  /// dataset the caller opened (the parent), never Rb->GetDataset(): an
  /// overview band's own dataset is GDAL's internal one, which shares
  /// the file with the parent, and the lock (gdal_dataset_mutex) has to
  /// be the parent's.
  //-----------------------------------------------------------------------

  Gdal(const std::shared_ptr<GDALDataset>& Data_set, GDALRasterBand* Rb,
       int Number_tile = 4, int Tile_number_line = -1,
       int Tile_number_sample = -1)
  {
    data_set_ = Data_set;
    initialize(Rb, Number_tile, Tile_number_line, Tile_number_sample);
  }

  //-----------------------------------------------------------------------
  /// Constructor to create a new file. This is a thin wrapper around
  /// the GDAL library that gets the requested driver and creates the
  /// file with the given options.
  ///
  /// Because the option interface of GDAL is a bit awkward to use, we
  /// supply an interface that takes a single string, with the options
  /// separated by " ", so for example for a TIFF file we might have
  /// "TILED=YES BLOCKXSIZE=1024 BLOCKYSIZE=1024"
  //-----------------------------------------------------------------------

  Gdal(const std::string& Fname, const std::string& Driver_name,
       int Number_line, int Number_sample, int Number_band,
       const std::string& Options, int Number_tile = 4,
       int Tile_number_line = -1, int Tile_number_sample = -1)
  {
    data_set_ = gdal_create_dataset(
        Fname, Driver_name, Number_line, Number_sample, Number_band,
        static_cast<GDALDataType>(GdalType::gdal_data_type<T>()), Options);
    initialize(1, Number_tile, Tile_number_line, Tile_number_sample);
  }

  //-----------------------------------------------------------------------
  /// Constructor to read and/or update an existing file.
  ///
  /// Opening a `*.img` file for update can fail with GDAL 3.13 and
  /// later even when the file is fine: GDAL's MiraMonRaster driver,
  /// tried before ENVI, claims `.img` names and refuses update access,
  /// and GDAL doesn't go on to ENVI. This is a GDAL problem. Name the
  /// driver with the constructor that takes Allowed_drivers (e.g.
  /// "ENVI"), or set GDAL_SKIP=MiraMonRaster. See
  /// claude_notes/gdal_miramon_img_update.md.
  //-----------------------------------------------------------------------

  explicit Gdal(const std::string& Fname, int Band_id = 1, int Number_tile = 4,
                bool Update = false, int Tile_number_line = -1,
                int Tile_number_sample = -1)
    : Gdal(ArchivePath(Fname), Band_id, Number_tile, Update, Tile_number_line,
           Tile_number_sample)
  {
  }

  //-----------------------------------------------------------------------
  /// The same, for a name as written and resolved (e.g. read from an
  /// archive). Opens the resolved name.
  //-----------------------------------------------------------------------

  Gdal(const ArchivePath& Fname, int Band_id, int Number_tile, bool Update,
       int Tile_number_line, int Tile_number_sample)
  {
    fpaths_.push_back(Fname);
    GdalRegister::gdal_register();
    data_set_ = gdal_dataset_ptr(GDALDataset::FromHandle(GDALOpen(
        Fname.resolved().c_str(), (Update ? GA_Update : GA_ReadOnly))));
    // With Update, a `*.img` file can fail here because of GDAL's
    // MiraMonRaster driver (see the comment above).
    if(!data_set_.get())
      throw Exception("Trouble opening file " + Fname.description());
    initialize(Band_id, Number_tile, Tile_number_line, Tile_number_sample);
  }

  //-----------------------------------------------------------------------
  /// Variation of constructor where we specify more options, using
  /// GDALOpenEx instead of GDALOpen.
  //-----------------------------------------------------------------------

  Gdal(const std::string& Fname, int Band_id,
       const std::string& Allowed_drivers, const std::string& Open_options = "",
       const std::string& Sibling_files = "", int Number_tile = 4,
       bool Update = false, int Tile_number_line = -1,
       int Tile_number_sample = -1)
  {
    fpaths_.emplace_back(Fname);
    GdalRegister::gdal_register();
    data_set_ = gdal_openex(fpaths_.back().resolved(), Update, Allowed_drivers,
                            Open_options, Sibling_files);
    initialize(Band_id, Number_tile, Tile_number_line, Tile_number_sample);
  }
  Gdal(const Gdal&) = delete;
  Gdal& operator=(const Gdal&) = delete;

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  ~Gdal() override
  {
    // A destructor can't throw (that aborts), so report a failed flush.
    try {
      flush();
    } catch(const std::exception& e) {
      std::cerr << "Error flushing GDAL file in destructor: " << e.what()
                << "\n";
    }
  }

  //-----------------------------------------------------------------------
  /// Thread safe (read from several threads at once) when checked at
  /// run time: only exactly a Gdal<T> (a subclass says for itself), open
  /// read only (its tiles are shared; tested on the band, so a dataset
  /// another object opened for update counts as update), and through a
  /// driver that allows it (driver_thread_safe).
  //-----------------------------------------------------------------------

  ThreadSafety thread_safety_self() const override
  {
    if(typeid(*this) != typeid(Gdal<T>) || is_closed() ||
       !this->shared_tiles() || !driver_thread_safe())
      return ThreadSafety::NOT_THREAD_SAFE;
    return ThreadSafety::THREAD_SAFE;
  }

  //-----------------------------------------------------------------------
  /// Flush data to disk
  //-----------------------------------------------------------------------

  void flush() const override
  {
    if(!is_closed()) {
      // A read only object has nothing to write, and FlushCache would
      // drop GDAL's block cache for the other objects reading the same
      // dataset (in particular when one of them is destroyed).
      if(this->shared_tiles())
        return;
      const auto lk = lock();
      TiledFile<T, 2>::flush();
      gdal_flush_dataset(*data_set_);
    }
  }

  //-----------------------------------------------------------------------
  /// True if we have map info.
  //-----------------------------------------------------------------------

  bool has_map_info() const override { return GdalBase::has_map_info(); }

  //-----------------------------------------------------------------------
  /// True if we have RPC.
  //-----------------------------------------------------------------------

  bool has_rpc() const override { return GdalBase::has_rpc(); }

  //-----------------------------------------------------------------------
  /// We can set MapInfo for this kind of file.
  //-----------------------------------------------------------------------

  bool can_set_map_info() const override { return true; }

  //-----------------------------------------------------------------------
  /// Return MapInfo.
  //-----------------------------------------------------------------------

  MapInfo map_info() const override { return GdalBase::map_info(); }

  //-----------------------------------------------------------------------
  /// Set MapInfo.
  //-----------------------------------------------------------------------

  void map_info(const MapInfo& M) override { GdalBase::map_info(M); }
protected:
  //-----------------------------------------------------------------------
  /// Constructor that defers initialization. Derived classes should fill in
  /// data_set_ and call initialize before exiting.
  //-----------------------------------------------------------------------

  Gdal() = default;

  //-----------------------------------------------------------------------
  /// Initialize object. This should only be called after data_set_ has been
  /// filled in.
  //-----------------------------------------------------------------------

  void initialize(int Band_id, int Number_tile, int Tile_number_line,
                  int Tile_number_sample)
  {
    // The dataset may already be in use by another object.
    const auto lk = lock();
    range_check(Band_id, 1, data_set_->GetRasterCount() + 1);
    raster_band_ = data_set_->GetRasterBand(Band_id);
    if(raster_band_->GetRasterDataType() !=
       static_cast<GDALDataType>(GdalType::gdal_data_type<T>()))
      throw Exception("GetRasterDataType doesn't match type T");
    int block_x, block_y;
    raster_band().GetBlockSize(&block_x, &block_y);
    std::array<index, 2> size = {
        {raster_band().GetYSize(), raster_band().GetXSize()}};
    std::array<index, 2> tile_size = {{block_y, block_x}};
    if(Tile_number_line > 0)
      tile_size[0] = Tile_number_line;
    if(Tile_number_sample > 0)
      tile_size[1] = Tile_number_sample;
    // A read only band shares its tiles between threads (the file
    // can't change under them). Tested on the band, not on how we
    // opened it: a dataset can come from elsewhere.
    TiledFile<T, 2>::initialize(size, tile_size,
                                static_cast<unsigned int>(Number_tile),
                                raster_band_->GetAccess() == GA_ReadOnly);
  }

  void initialize(GDALRasterBand* Rb, int Number_tile, int Tile_number_line,
                  int Tile_number_sample)
  {
    // The dataset may already be in use by another object.
    const auto lk = lock();
    raster_band_ = Rb;
    if(raster_band_->GetRasterDataType() !=
       static_cast<GDALDataType>(GdalType::gdal_data_type<T>()))
      throw Exception("GetRasterDataType doesn't match type T");
    int block_x, block_y;
    raster_band().GetBlockSize(&block_x, &block_y);
    std::array<index, 2> size = {
        {raster_band().GetYSize(), raster_band().GetXSize()}};
    std::array<index, 2> tile_size = {{block_y, block_x}};
    if(Tile_number_line > 0)
      tile_size[0] = Tile_number_line;
    if(Tile_number_sample > 0)
      tile_size[1] = Tile_number_sample;
    // A read only band shares its tiles between threads (the file
    // can't change under them). Tested on the band, not on how we
    // opened it: a dataset can come from elsewhere.
    TiledFile<T, 2>::initialize(size, tile_size,
                                static_cast<unsigned int>(Number_tile),
                                raster_band_->GetAccess() == GA_ReadOnly);
  }

  //-----------------------------------------------------------------------
  /// Read a tile of data.
  //-----------------------------------------------------------------------

  void read_tile(const std::array<index, 2>& Min_index,
                 const std::array<index, 2>& Max_index, T* Res) const override
  {
    const auto lk = lock();
    // GDAL takes int offsets and sizes.
    int x = static_cast<int>(Min_index[1]);
    int y = static_cast<int>(Min_index[0]);
    int nx = static_cast<int>(Max_index[1] - Min_index[1]);
    int ny = static_cast<int>(Max_index[0] - Min_index[0]);
    CPLErr status = raster_band_->RasterIO(
        GF_Read, x, y, nx, ny, static_cast<void*>(Res), nx, ny,
        static_cast<GDALDataType>(GdalType::gdal_data_type<T>()), 0, 0);
    if(status == CE_Failure)
      throw Exception("Read failed for GDAL");
  }

  //-----------------------------------------------------------------------
  /// Write a tile of data.
  //-----------------------------------------------------------------------

  void write_tile(const std::array<index, 2>& Min_index,
                  const std::array<index, 2>& Max_index,
                  const T* V) const override
  {
    const auto lk = lock();
    // GDAL takes int offsets and sizes.
    int x = static_cast<int>(Min_index[1]);
    int y = static_cast<int>(Min_index[0]);
    int nx = static_cast<int>(Max_index[1] - Min_index[1]);
    int ny = static_cast<int>(Max_index[0] - Min_index[0]);
    CPLErr status = raster_band_->RasterIO(
        GF_Write, x, y, nx, ny, const_cast<T*>(V), nx, ny,
        static_cast<GDALDataType>(GdalType::gdal_data_type<T>()), 0, 0);
    gdal_check_write(status, "Write", data_set_->GetDescription());
  }
};

//-----------------------------------------------------------------------
/// \ingroup Gdal
/// This is a thin wrapper around GDALGetMetadataItem(). We read the
/// requested metadata, and cast to the desired type. A
/// MetadataMissing is thrown if we don't find the requested metadata.
//-----------------------------------------------------------------------

template<class S>
S gdal_metadata(const GDALDataset& D, const std::string& M,
                const std::string& Domain = "")
{
  const std::scoped_lock lk(gdal_dataset_mutex(D));
  const char* v =
      const_cast<GDALDataset&>(D).GetMetadataItem(M.c_str(), Domain.c_str());
  if(!v)
    throw MetadataMissing("Metadata " + M + " isn't found in the file.");
  return GdalType::Conv<S>::conv(v);
}

}

#pragma once
#include "geocal_exception.h"
#include <sys/types.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <blitz/array.h>
#include <string>

namespace GeoCal {

/****************************************************************/ /**
  Access a binary file as an array. This memory maps a file and
  supplies a blitz::Array interface to the file (the array doesn't own
  the memory, it is unmapped by the destructor). Note
  that in general binary files aren't portable across different machines
  because the endian and/or size of types aren't portable. Never the 
  less, these binary files can be useful.
*******************************************************************/

template<class T, std::size_t D> class MemoryMapArray {
public:
  using offset_type = off_t; ///< Offset type.
  enum Mode {
    READ,   ///< Read only file
    UPDATE, ///< Update existing file
    CREATE  ///< Create a file
  };
  static constexpr int rank = static_cast<int>(D); ///< Rank, as blitz wants it

  //-----------------------------------------------------------------------
  /// Open an existing file for reading or update, or if the mode is
  /// CREATE then create a new file. The extents to use for the data is
  /// passed in. An offset to the first byte to read/write can be given,
  /// in bytes (e.g., there is a header that should be skipped).
  //-----------------------------------------------------------------------

  MemoryMapArray(const std::string& Fname,
                 const blitz::TinyVector<int, rank>& Extents, Mode M = READ,
                 offset_type Offset = 0,
                 const blitz::GeneralArrayStorage<rank>& So =
                     blitz::GeneralArrayStorage<rank>())
    : offset_(Offset), fname(Fname)
  {
    num_elements_ = 1;
    for(unsigned i = 0; i < D; ++i) {
      range_min_check(Extents(i), 0);
      num_elements_ *= static_cast<std::size_t>(Extents(i));
    }
    range_min_check(Offset, static_cast<offset_type>(0));

    //-----------------------------------------------------------------------
    // Open file.
    //-----------------------------------------------------------------------

    int flags = (M == UPDATE || M == CREATE ? O_RDWR : O_RDONLY);
    if(M == CREATE)
      flags |= O_CREAT | O_TRUNC;
    fd_ = open(Fname.c_str(), flags, 0666);
    if(fd_ == -1)
      throw Exception("Open failed for file " + Fname);
    try {
      map_file(Fname, Extents, M, Offset, So);
    } catch(...) {
      // Don't leave the file open when we throw (the destructor isn't
      // called for an object whose constructor throws).
      close(fd_);
      throw;
    }
  }
  MemoryMapArray(const MemoryMapArray&) = delete;
  MemoryMapArray& operator=(const MemoryMapArray&) = delete;

  //-----------------------------------------------------------------------
  /// Destructor.
  //-----------------------------------------------------------------------

  virtual ~MemoryMapArray()
  {
    munmap(data_void_,
           num_elements_ * sizeof(T) + static_cast<std::size_t>(offset_));
    close(fd_);
  }

private:
  //-----------------------------------------------------------------------
  /// The part of the constructor after the file is opened.
  //-----------------------------------------------------------------------

  void map_file(const std::string& Fname,
                const blitz::TinyVector<int, rank>& Extents, Mode M,
                offset_type Offset, const blitz::GeneralArrayStorage<rank>& So)
  {
    //-----------------------------------------------------------------------
    // If we are creating file, then fill file.
    //-----------------------------------------------------------------------
    if(M == CREATE) {
      lseek(fd_,
            static_cast<off_t>(num_elements_ * sizeof(T) +
                               static_cast<std::size_t>(Offset) - 1),
            SEEK_SET);
      char zero = 0;
      if(write(fd_, &zero, 1) != 1)
        throw Exception("Trouble creating file");
    } else {

      //-----------------------------------------------------------------------
      // Otherwise, find length of file and make sure file is large enough.
      //-----------------------------------------------------------------------

      off_t file_size = lseek(fd_, 0, SEEK_END);
      if(num_elements_ * sizeof(T) + static_cast<std::size_t>(Offset) >
         static_cast<size_t>(file_size)) {
        Exception e("File too small to fit requested size\n");
        e << "  File:        " << Fname << "\n"
          << "  Size:        " << file_size << "\n"
          << "  Offset:      " << Offset << "\n"
          << "  Sizeof(T):   " << sizeof(T) << "\n"
          << "  Request #Ts: " << num_elements_ << "\n";
        throw e;
      }
    }

    //-----------------------------------------------------------------------
    // Memory map file.
    //-----------------------------------------------------------------------

    int prot = PROT_READ;
    if(M == UPDATE || M == CREATE)
      prot |= PROT_WRITE;
    data_void_ = mmap(
        nullptr, sizeof(T) * num_elements_ + static_cast<std::size_t>(offset_),
        prot, MAP_SHARED, fd_, 0);
    if(data_void_ == MAP_FAILED) {
      Exception e("Mmap call failed.");
      e << " Error number: " << errno << "\n";
      throw e;
    }
    data_.reference(blitz::Array<T, rank>(
        reinterpret_cast<T*>(reinterpret_cast<char*>(data_void_) + offset_),
        Extents, blitz::neverDeleteData, So));
  }

public:
  //-----------------------------------------------------------------------
  /// Synchronize the file with the memory map.
  //-----------------------------------------------------------------------

  void flush() const
  {
    int status = msync(
        data_void_,
        num_elements_ * sizeof(T) + static_cast<std::size_t>(offset_), MS_SYNC);
    if(status)
      throw Exception("Msync call failed");
  }

  //-----------------------------------------------------------------------
  /// File data that is memory mapped to binary file.
  //-----------------------------------------------------------------------

  const blitz::Array<T, rank>& data() const { return data_; }

  //-----------------------------------------------------------------------
  /// File data that is memory mapped to binary file.
  //-----------------------------------------------------------------------

  blitz::Array<T, rank>& data() { return data_; }

  const std::string& file_name() const { return fname; }
private:
  int fd_ = -1;                ///< File descriptor of opened file.
  blitz::Array<T, rank> data_; ///< Data.
  std::size_t num_elements_;   ///< Number of elements in data_.
  offset_type offset_;         // Offset from data_void_ to data_.
  void* data_void_ = nullptr;  // Underlying data.
  std::string fname;
};
}

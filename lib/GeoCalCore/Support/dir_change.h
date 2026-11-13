#ifndef DIR_CHANGE_H
#define DIR_CHANGE_H
#include <string>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include <iostream>
#include "geocal_exception.h"

namespace GeoCal {

//-----------------------------------------------------------------------
/// Utility class. This changes to a new directory, and on destruction
/// changes back.
//-----------------------------------------------------------------------

class DirChange {
public:
  DirChange(const std::string& newdir)
  {
    dirhandle = open(".", O_RDONLY);
    if(dirhandle == -1) {
      Exception e;
      e << "Open failed, error: " << strerror(errno) << "\n";
      throw e;
    }
    int status = chdir(newdir.c_str());
    if(status != 0) {
      // Don't leak the handle (this used to be left open)
      close(dirhandle);
      Exception e;
      e << "Could not change to directory: " << newdir;
      throw e;
    }
  }
  ~DirChange() 
  {
    // We can't throw an exception from a destructor (this calls
    // std::terminate, which is what this used to do), so just report a
    // failure to change back.
    int status = fchdir(dirhandle);
    if(status != 0)
      std::cerr << "DirChange: failed to change back to the original directory: "
		<< strerror(errno) << "\n";
    close(dirhandle);
  }
private:
  // A copy would close the handle twice
  DirChange(const DirChange&);
  DirChange& operator=(const DirChange&);
  int dirhandle;
};
}
#endif

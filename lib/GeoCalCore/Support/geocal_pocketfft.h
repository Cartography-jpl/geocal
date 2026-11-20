#pragma once
// pocketfft (thirdparty/pocketfft, vendored; BSD-3). Include it only
// through this header, so every file sees the same configuration, and
// only from .cc files: it isn't installed.
//
// * No threads of its own: geocal runs FFTs from its own threads (Phase 8
//   of the modernization plan), one transform per call.
// * A small cache of plans, so repeated transforms of the same sizes (the
//   phase correlation matcher's windows) don't make a plan each time.
//   pocketfft guards the cache with a mutex, so calls from several threads
//   are safe.
#define POCKETFFT_NO_MULTITHREADING
#define POCKETFFT_CACHE_SIZE 16
#include <pocketfft_hdronly.h>

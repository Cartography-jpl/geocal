#include "image_point_display.h"

using namespace GeoCal;

void ImagePointDisplay::initialize()
{
  RASTER_FOREACH(*this, i, j)
  write(i, j, 0);

  //-----------------------------------------------------------------------
  // Create color table for image point.
  //-----------------------------------------------------------------------

  GDALColorTable ct;
  GDALColorEntry transparent = {.c1 = 0, .c2 = 0, .c3 = 0, .c4 = 0};
  ct.SetColorEntry(0, &transparent);
  int nstep = 10;
  GDALColorEntry startc = {.c1 = 0, .c2 = 0, .c3 = 255, .c4 = 255};
  GDALColorEntry endc = {.c1 = 255, .c2 = 0, .c3 = 0, .c4 = 255};
  for(int i = 0; i < nstep; ++i) {
    GDALColorEntry ce = {
        .c1 = static_cast<short int>((endc.c1 - startc.c1) * i / (nstep - 1) +
                                     startc.c1),
        .c2 = static_cast<short int>((endc.c2 - startc.c2) * i / (nstep - 1) +
                                     startc.c2),
        .c3 = static_cast<short int>((endc.c3 - startc.c3) * i / (nstep - 1) +
                                     startc.c3),
        .c4 = static_cast<short int>((endc.c4 - startc.c4) * i / (nstep - 1) +
                                     startc.c4)};
    ct.SetColorEntry(i + 1, &ce);
  }
  {
    GDALColorEntry ce = {.c1 = 0xFF, .c2 = 0xCC, .c3 = 0x00, .c4 = 255};
    ct.SetColorEntry(11, &ce);
  }
  {
    GDALColorEntry ce = {.c1 = 0x99, .c2 = 0xCC, .c3 = 0x00, .c4 = 255};
    ct.SetColorEntry(12, &ce);
  }
  {
    GDALColorEntry ce = {.c1 = 0x33, .c2 = 0x99, .c3 = 0x00, .c4 = 255};
    ct.SetColorEntry(13, &ce);
  }
  {
    GDALColorEntry ce = {.c1 = 0x33, .c2 = 0xff, .c3 = 0xff, .c4 = 255};
    ct.SetColorEntry(14, &ce);
  }
  {
    GDALColorEntry ce = {.c1 = 0xff, .c2 = 0x66, .c3 = 0x00, .c4 = 255};
    ct.SetColorEntry(15, &ce);
  }
  {
    GDALColorEntry ce = {.c1 = 0x99, .c2 = 0x33, .c3 = 0x99, .c4 = 255};
    ct.SetColorEntry(16, &ce);
  }
  {
    GDALColorEntry ce = {.c1 = 0xff, .c2 = 0x99, .c3 = 0x33, .c4 = 255};
    ct.SetColorEntry(17, &ce);
  }
  raster_band().SetColorTable(&ct);
}

//-----------------------------------------------------------------------
/// Display Point with the given color index.
//-----------------------------------------------------------------------

void ImagePointDisplay::image_point(const ImageCoordinate& Ic, int Cindex)
{
  const int cross_size = 5; // Should be odd.
  int l = static_cast<int>(rint(Ic.line));
  int s = static_cast<int>(rint(Ic.sample));
  for(int i = l - cross_size / 2; i <= l + cross_size / 2; ++i)
    if(i >= 0 && i < number_line() && s >= 0 && s < number_sample())
      write(i, s, Cindex);
  for(int j = s - cross_size / 2; j <= s + cross_size / 2; ++j)
    if(l >= 0 && l < number_line() && j >= 0 && j < number_sample())
      write(l, j, Cindex);
}

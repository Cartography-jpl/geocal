/* Makes unit_test_data/airmspi_synth_hdf4.hdf, a small synthetic AirMSPI like HDF 4 (HDF-EOS 2) grid.
   Build (pixi env): gcc -w make_airmspi_synth_hdf4.c -I$CONDA_PREFIX/include -L$CONDA_PREFIX/lib \
     -lhdfeos -lGctp -lmfhdf -ldf -ljpeg -lz -lm -o mk && ./mk airmspi_synth_hdf4.hdf */
#include "mfhdf.h"
#include "HdfEosDef.h"
#include <stdio.h>
#define NL 40
#define NS 50
int main(int argc, char** argv) {
  static float I[NL][NS], vz[NL][NS], va[NL][NS];
  static unsigned char m[NL][NS];
  for (int l = 0; l < NL; l++) for (int s = 0; s < NS; s++) {
    I[l][s] = (float)((l * 7 + s * 3) % 100) / 100.0f;
    vz[l][s] = 30.0f; va[l][s] = 326.0f;
    m[l][s] = (l < 5 || s < 3) ? 0 : 1;
  }
  float al[4] = {350, 355, 5, 10};
  for (int l = 20; l < 24; l++) for (int s = 0; s < NS; s++) va[l][s] = al[l - 20];
  int32 fid = GDopen(argv[1], DFACC_CREATE);
  if (fid < 0) return 1;
  double ul[2] = {-120000000.0, 37000000.0}, lr[2] = {-119000000.0, 36000000.0}; /* DMS-ish packed degrees: lon -120 -> -120000000.0 */
  int32 gid = GDcreate(fid, "555nm_band", NS, NL, ul, lr);
  GDdefproj(gid, GCTP_GEO, 0, 0, NULL);
  GDdeforigin(gid, HDFE_GD_UL);
  GDdefdim(gid, "XDim", NS); GDdefdim(gid, "YDim", NL);
  GDdeffield(gid, "I", "YDim,XDim", DFNT_FLOAT32, HDFE_NOMERGE);
  GDdeffield(gid, "I.mask", "YDim,XDim", DFNT_UINT8, HDFE_NOMERGE);
  GDdeffield(gid, "View_zenith", "YDim,XDim", DFNT_FLOAT32, HDFE_NOMERGE);
  GDdeffield(gid, "View_azimuth", "YDim,XDim", DFNT_FLOAT32, HDFE_NOMERGE);
  GDwritefield(gid, "I", NULL, NULL, NULL, I);
  GDwritefield(gid, "I.mask", NULL, NULL, NULL, m);
  GDwritefield(gid, "View_zenith", NULL, NULL, NULL, vz);
  GDwritefield(gid, "View_azimuth", NULL, NULL, NULL, va);
  GDdetach(gid); GDclose(fid);
  return 0;
}

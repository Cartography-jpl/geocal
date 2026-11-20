# pocketfft (vendored)

`pocketfft_hdronly.h` and `LICENSE.md` are copied unchanged from the `cpp` branch of
https://github.com/mreineck/pocketfft, commit `4d865cba24359b05b37da4e75aee24498c3b78e7` (2026-10-18).
BSD-3-Clause license (`LICENSE.md`). There is no conda-forge package for it (checked 2026-11-20).

geocal includes it only through `lib/GeoCalCore/Support/geocal_pocketfft.h`, which sets the configuration
macros (so every file sees the same ones), and with `-isystem`, so geocal's warning flags don't apply to it.
It is not installed and not formatted or linted.

To update: copy the two files from a newer commit, note the commit here, and run the FFT and phase
correlation tests (`geocal_fft`, `phase_correlation_matcher`).

# Pixel conventions of RPCs and of the NITF corners (IGEOLO, `NITF_CORNERLAT/LON`)

Written 2026-11-30 for bug hunt finding 122 (Phase 11), from a check of afids-repo, the VICAR GDAL plugin, GDAL
3.13.3 and the maintainer's notes. Two separate questions that are easy to mix up.

## 1. RPC line and sample: where is (0, 0)?

**geocal: (0, 0) is the centre of the upper left pixel** (geocal's `ImageCoordinate` convention). This has been
geocal's reading since at least 2009.

History (maintainer's email of March 2009, with Al Zobrist and Frank Warmerdam): no spec anyone could find said
it plainly. The maintainer read the QuickBird documentation as (0, 0) at the pixel centre, "like GeoTIFF point";
Al Zobrist set up the afids RPC programs assuming RPCs are always "area" coordinates, (0, 0) at the corner, so
afids' `rpcfwd` used (0.5, 0.5) for the centre; Frank Warmerdam (who wrote GDAL's RPC code) didn't know, and
thought he had assumed the corner. A question to DigitalGlobe got no answer.

Where things stand now:
* **GDAL 3.13.3 agrees with geocal**: its RPC transformer maps the ground point where the RPC formula gives line =
  sample = 0 to GDAL pixel (0.5, 0.5), the centre of the upper left pixel (GDAL's pixel corners are at integers).
  Checked 2026-11-30 with a synthetic RPC and `gdal.Transformer(ds, None, ["METHOD=RPC"])`.
* **afids is not consistent with itself**: `rpcfwd.c:198` still adds 0.5 to the RPC result to get a VICAR
  coordinate (Zobrist: "to convert area to vicar, you add 0.5"), so it reads RPC (0, 0) as the pixel corner; but
  `amtrpc2g.pdf` (2008 to 2010) fits its RPCs in "vicar coordinate minus 1.0", i.e. (0, 0) at the centre of the
  first pixel, the geocal and GDAL reading. Not geocal's to fix; noted for afids.

## 2. The NITF corners: which point of the corner pixel?

IGEOLO (in the NITF image subheader) and the VICAR labels `NITF_CORNERLAT1..4` / `NITF_CORNERLON1..4` (property
GEOTIFF) give one latitude and longitude per image corner. They are approximate (one point per corner, at one
height).

* **afids: the outer corners of the image.** `amtrpc2g.pdf` (with `rpccctr.pdf`) computes them at image
  coordinates -0.5 and N - 0.5 in "vicar coordinate minus 1.0" (0-based pixel centres), i.e. the outer edges
  ("Improve IGEOLO Accuracy", 2010). `rpcrescl.pdf` reads them back as the image extent, lines 0 to nl.
  `vextract2.pdf` maps pixels (0, 0) to (nl, ns) to get them (looks like the outer edges too). `areg3.pdf` uses them
  only for a bounding box padded by about 0.2°.
* **GDAL: the centres of the corner pixels.** `NITFDataset::CreateCopy` writes IGEOLO at the geotransform origin
  plus half a pixel and size - 1 pixels from it, and when it opens a NITF it puts the corner GCPs at pixel 0.5 and
  size - 0.5 (the corner pixels' centres in GDAL's convention).
* **The VICAR GDAL plugin** copies GDAL's corner GCPs (ids UpperLeft, ...) to the `NITF_CORNERLAT/LON` labels value
  for value, so it doesn't change the numbers, only where they are taken to be.
* **So a NITF whose corners came from afids opens in GDAL with its corner GCPs half a pixel inside where afids
  meant them.** Small in practice (the corners are approximate; afids uses them for bounding boxes and RPC
  normalization), but a real disagreement.

**geocal follows afids (maintainer, 2026-11-30): the outer corners**, in `gdal_rpc` (`geocal_gdal.cc`),
`VicarFile`'s RPC setter (`vicar_file.cc`) and `GdalRasterImage::map_info_from_nitf_corner`. History: until 2.0's
Phase 11, `gdal_rpc` wrote the outer corners (-0.5, N - 0.5) and `VicarFile` the pixel centres (0, N - 1, since
2014), and `map_info_from_nitf_corner` read centres; P4 (finding 122) first moved `gdal_rpc` to centres to match
GDAL, which was then reversed to match afids.

MIL-STD-2500C's wording on IGEOLO was not found during the bug hunt.

## Still to do: MSP as another vote (rifle)

MSP (the NGA library, rifle only: `--with-msp`, `IgcMsp`) is an independent implementation of both. On rifle, check
where MSP puts RPC line/sample (0, 0) and which point of the corner pixels it takes IGEOLO to be, minding CSM's own
image coordinate convention and what `IgcMsp` converts. Listed in `bug_hunt_fix_plan_2.md` §16.

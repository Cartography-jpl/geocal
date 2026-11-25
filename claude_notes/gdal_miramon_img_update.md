# GDAL 3.13's MiraMonRaster driver breaks update-mode opens of `*.img` files

Found in emit (its `claude_notes/gdal_miramon_img_update.md`, commit `8d04e04` on its `main`, 2026-11-25). It is a
GDAL problem, not a geocal one. **We don't fix it in geocal**: the workaround is to name the driver. This file and
the comments it points to are so the next person who sees "Trouble opening file" on a `.img` file finds the reason.

## Symptom

With GDAL 3.13 (3.13.3 in the pixi env), opening an ENVI file named `*.img` **for update** fails:

```python
geocal.GdalRasterImage("x_l1b_loc_v02.img", 1, 4, True)   # Update = True
# RuntimeError: Trouble opening file x_l1b_loc_v02.img
```

Read-only opens of the same file work. "Trouble opening file" is geocal's message when GDAL returns no dataset.
With `CPL_DEBUG=ON`, GDAL says the file "succeeds as ENVI" when it is probed read only, which hides the problem.

## Cause

GDAL 3.13 added the **MiraMonRaster** driver, whose extensions are `rel img`. With no driver list, GDAL tries
the drivers in registration order, and MiraMonRaster comes before ENVI. For an update-mode open, MiraMonRaster
claims the `.img` name and then fails:

    ERROR 6: The MiraMonRaster driver does not support update access to existing datasets.

GDAL doesn't go on to try ENVI, so the open fails. Evidence (from emit):

- Plain C, no geocal: `GDALOpenEx(f, GA_Update, ...)` with no driver list fails with the error above.
- The same file copied to `.bin` (with its `.hdr`) opens for update.
- `GDAL_SKIP=MiraMonRaster` makes the open succeed.
- Naming the driver (`ENVI`) makes it succeed.

## Workarounds

1. **Name the driver** (what emit does). Use the `GdalRasterImage` constructor that takes `Allowed_drivers`:
   `GdalRasterImage(fname, band, "ENVI", "", "", number_tile, update)`, or `gdal_openex(fname, update, "ENVI")`.
2. Set `GDAL_SKIP=MiraMonRaster` in the environment. This affects every GDAL user in that environment.

## Where geocal documents it

In geocal 2.0, the constructor without a driver (`GdalRasterImage(Fname, Band_id, Number_tile, Update, ...)`)
opens the file through `Gdal<T>`'s constructor (`GDALOpen`), not `gdal_openex` as in 1.x. Comments are at:

- `Gdal<T>`'s constructor that opens an existing file (`geocal_gdal.h`), at its "Trouble opening file" throw;
- `gdal_openex` (`geocal_gdal.cc`), for a call with `Update` and no `Allowed_drivers`;
- the two `GdalRasterImage` open constructors (`gdal_raster_image.cc`; the doxygen comments are also the python
  docstrings): the one without a driver points at the one with `Allowed_drivers`.

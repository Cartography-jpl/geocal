# Phase 11 P16: what to do with each "seen, not fixed" item

Date 2026-12-01, tree `dfe9c39bf`. Written by the session geocal-repo-cd (Fable) for the maintainer and the session
geocal-repo-8a, which does the work as a P16 batch. The items are the rows S1 to S65 of
`bug_hunt_p16_seen_not_fixed.md`. I read the current source for the rows that file marks "not re-read" or "can't
tell"; nothing was built or run. The maintainer answered the open questions on 2026-12-01; his answers are marked
**(maintainer)**.

Old code fixes also go to `maintain_1.28` **(maintainer)**, with the usual exceptions (binding fixes, 2.0 only code).

## 1. Close, no change

| # | Why |
|---|---|
| S2 | **(maintainer)** Stays closed, as candidate K28 of Phase 10: the fit grid is one z step wider, no point is lost. |
| S10 | Not a bug. `RpcImageGroundConnection::parameter` is the full set in getter and setter (`rpc_image_ground_connection.cc:21`, `:83`); the `fit_*` flags are in `parameter_mask` (`:47`), so `parameter_subset` honours them. |
| S13 | The check is right for bilinear interpolation, which reads row `li + 1` (`lsm_matcher.cc:147`). It refuses only a point exactly on the last row of a window that has a border. |
| S14 | **(maintainer)** Leave: the time table's half-open range. |
| S41 | Fixed already (`be1f6fce9`). |
| S44 | The `using Orbit::sc_look_vector;` is there (`orbit_quaternion_list.h:151`) and the library builds. Add one call through the defaulted overload to a test, then close. |
| S57 | Explained in Phase 10's F9 record: `without_builds.sh` runs through `py.sh`, which sets `GDAL_PAM_ENABLED=NO`, and NITF keeps its RPC in the side file. Unset it in `without_builds.sh`. |
| S58 | The only `os._exit` is in a test (`bug_hunt_p11_test.py:148`). Leave. |
| S22, S24, S53 | Documented or deliberate already. |

## 2. Fix

| # | Fix |
|---|---|
| S1 | **(maintainer)** `MemoryMultiBand` takes its storage from the source, as D6 did for one band: an integer source stays `int`, a real one is `double`. `data()` changes type for real sources: a release note. Users: `raster_averaged.cc:284`, `igc_map_projected.cc:104`. |
| S5 | Drop the `int` cast in `Time::unix_time()` (`geocal_time.h:245`). |
| S7 | `image_coordinate_jac_parm_fd` saves and restores the parameters with their gradients. |
| S8 | The subset constructor of `OffsetImageGroundConnection` stores the size it is given, for a connection with no image. |
| S15 | **(maintainer)** `region_masked` of a region partly outside the mask image counts as masked. Say so in the comment of `GroundMask::region_masked`; check `GroundMaskImage` does it, and the other `GroundMask` classes. |
| S16 | `set_map_info` and `set_rpc` raise on an overview object. |
| S19 | `RsmGrid::clone` copies, as `RsmRationalPolynomial::clone` does (`rsm_grid.h:64`). This is also the first F5 question. |
| S23 | `MapInfo::subset` (both overloads, `map_info.cc:401`, `:420`) normalizes the longitude range. |
| S25 | The pickles of `MapInfoImageGroundConnection` (`pickle_init`, `_nb.cc:55`) and the python `GdalImageGroundConnection` and `VicarImageGroundConnection` keep `platform_id`, `payload_id`, `sensor_id`. |
| S26 | **(maintainer)** `dynamic_range` and `glas_gfm_covariance` become C++ members of the connection, as the ids did (`glas_gfm.py:96`, `:173`). |
| S27 | Only `Vector_Time` calls `pickle_vector` (`geocal_time_include_nb.cc`). Add it to the other 15 `bind_vector` classes. |
| S30, S31 | Release the VICAR unit and the IBIS handle when a later step throws. |
| S33 | `vicar_ogr.cc:101`, `:116`, `:131`: check `npos`, name the file. |
| S37 | `OrbitArray` checks in its constructor that the position and attitude ranges overlap. |
| S38 | `.copy()` for `ccd_off_` and `ccd_cen_` (`camera_radial_distortion_and_transform.h:27`); the other four arrays copy already. |
| S39, S43, S46 | The keyword in the message; delete the two prints; escape the comment. |
| S42 | `tp_collect --add-tp`: test that the output exists, then let a read error of an existing file through (`tp_collect:369`). |
| S45 | `QuickBirdOrbit` raises when the name has no `.EPH` and no attitude file is given (`quickbird_orbit.cc:107`). |
| S49, S51, S52 | **(maintainer)** All three are in use, so they are fixed, not refused: HRSC through `HrscIsisToIgc` (its own clock and camera, not CTX's), binned HiRISE images (`hirise_camera(ccd, bin_mode, tdi_mode)` from the label, `isis_to_igc.py:941`), Q and U rows through `AirMspiL1b1File::read_tile` (`air_mspi_l1b1.cc:230`). S49 and S52 need HRSC and MSPI data: rifle, or `build-mspi-shared` here for S52. I read "yes to all 3" as "yes, each is used"; if it meant "yes, make them raise", tell the session. |
| S50 | `LroWacIsisToIgc` applies the sample subset, as findings 71 and 157 did for the other handlers. |
| S56, S59 | Test fixes. |
| S60 | The change is in the code; `set_ref_img` is not in `RELEASE_NOTES_2.0.md`. Add the line. |
| F5's two questions | **(maintainer)** `rpc` set on a `GdalRasterImage` opened read only raises; an `IbisFile` open for write flushes before it pickles. Neither is in the release notes yet. |

## 3. Document, no code change

| # | What the comment says |
|---|---|
| S9, S47, S48 | **(maintainer)** One rule, no more observers: a wrapper connection takes the DEM when it is built, so set the DEM on the wrapper (finding 31 kept the wrapper's own DEM); `IgcRayCaster` and `GeometricModelImage` don't follow later changes (`clear_cache`, or a new object). |
| S12 | **(maintainer)** `ImageGroundConnection::cover` uses the corner pixel centres; `Boundary` is for the rest. |
| S21 | **(maintainer)** `tre_string` trims a plane to its valued nodes; the values round trip, the plane's size may not. |
| S3, S4, S6, S11 | Precision or a looser domain, not wrong geometry. |
| S17, S18, S20 | Open the band objects after setting the map; `VicarRasterImage` keeps the map it read; the plane accessors describe the padded box. |
| S28, S29 | **(maintainer)** Noted only, not reported: GDAL's ENVI driver reads `units=Feet` as international feet, its PDS driver ignores `UNIT`. |
| S32, S54 | An RTL message after a failed close; unused RSMECB fields. |

## 4. Leave

S34, S35, S36, S40 (test code, performance), S63, S64, S65 (rifle; look again on the next visit).

## 5. Downstream, noted for later **(maintainer: not now)**

* **ECOSTRESS** (`ecostress-level1`, branch `geocal_2.0`): `EcostressOrbitOffsetCorrection` doesn't observe the
  `OrbitOffsetCorrection` it holds, and the connection setters don't notify (S61); its copies of `rotated_map` and
  `GaussianStretch` have the old patterns of findings 166 and 70 (S62). The S1 change of `MemoryMultiBand.data()`
  and the S15 rule are to check there too.
* **EMIT**: the same two copies (S62). The batch should list the files in both repositories when it gets there.

# D5: regularized rational polynomial fits (experiment, 2026-11-30)

For decision D5 of `bug_hunt_fix_plan_2.md` (the pole check refuses ordinary RPC and RSM fits). The maintainer asked
for a regularized fit (ridge / Tikhonov) and a conditioning check, and for the experiment to include the "hard
cases" `igc_staring` and `igc_staring2` (python fixtures, `python/tests/fixtures/igc_fixture.py`).

Scripts (not in the repository): `regfit.py`, `crosscheck.py`, `dense.py`, `dense2.py` in the session scratchpad
`/tmp/claude-1000/-data2-smythdata-geocal-repo/67a75a0a-c176-4d9a-b256-c2e4957fefe7/scratchpad/regfit/`, with the
full output in `run1.log` there.

## References

* Tao, C. V. and Hu, Y., 2001, "A comprehensive study of the rational function model for photogrammetric
  processing", *Photogrammetric Engineering & Remote Sensing* 67(12), 1347-1357. Tikhonov regularization of the
  RPC fit; the regularization parameter chosen by trying values (they say the choice is non-trivial).
* Hansen, P. C. and O'Leary, D. P., 1993, "The use of the L-curve in the regularization of discrete ill-posed
  problems", *SIAM J. Sci. Comput.* 14(6), 1487-1503. The L-curve criterion for the parameter.
* Later RPC work choosing the parameter: the L-curve (ISPRS Archives XLII-3, 2511, 2018, "Solving the rational
  polynomial coefficients based on L curve"), and automatic choices (Springer LNCS chapter
  10.1007/978-3-642-33218-0_10; J. Korean Soc. Surveying JAKO201307954514056).

The implementation's code comments cite Tao and Hu 2001 (and Hansen and O'Leary if the L-curve is used), so it is
clear where the method comes from.

## Method

The scripts reproduce geocal's linearized fit (`Rpc::fit_all`, `RsmRationalPolynomial::fit_data`: v·D = N, D's
constant 1, columns scaled, SVD) in numpy, with a ridge term on the denominator coefficients only:

  minimize mean((A c - v)²) + λ² |c_den|²

in normalized units (image and ground coordinates scaled to [-1, 1]). **Cross check:** with geocal's own
normalization, the numpy fit at λ = 0 and `Rpc::fit_all` agree exactly on the 2 m push broom (same errors, line
denominator -0.696 to 1.001 in both). The RSM term set (i ≤ nx, j ≤ ny, k ≤ nz, i + j + k ≤ max order, constant
of D fixed at 1) is the same as `RsmPolynomial`'s. **But the RSM rows below are not geocal's whole RSM fit:**
`RsmRationalPolynomial::fit` adds a second pass (by default up to 20³ more points spread over the ground box, through
`image_coordinate`), which the scripts leave out. For push brooms the extra points lie on the same smooth surface,
so the conclusions should carry over (judgement, not checked); the C++ tests must check it on the real `fit` path,
single and multi-section.

Each fit is measured on generate_rpc's grid (21 x 21 nodes, 20 heights) and on **3000 random validation points that
are not fit points** (true image coordinates from the image ground connection). Reported: fit and validation
errors in pixels, the denominators' range, geocal's pole check (sign change, or |D| below 0.05 max|D|), and at λ = 0
the singular values of the scaled matrix in pixels (RMS change of the fit for a unit move along each direction;
"flat" = below 0.01 px, i.e. many solutions fit equally well; the counts are summed over the line and sample fits,
so 18 is 9 of each fit's 39 unknowns). The script's pole check takes D's range over the fit and validation points;
geocal's uses a grid 4 times finer than the fit's (close, not identical).

Cases: RPC (degree 3 / 3) on the 2 m and 0.5 m push brooms, a 100 x 100 chip of the 2 m one, `igc_staring`,
`igc_staring2`, the frame camera of `problem_rsm_test.py` (`igc_test`), and the fixture RPC's own connection (a real
RPC, where a denominator is needed); RSM 3/3 in geodetic radians and local rc for the frame camera and the RPC;
RSM (4,4,3,4) / (3,3,3,3) in local rc (FOLLOW_LINE_FULL, as the bowtie tests) on both staring cases, single section
and 3 x 2 multi-section; the 2 m push broom 3 x 2 multi-section.

## Results (validation max error, px)

| Case | λ = 0 | flat dirs | λ = 1e-5 | best pole-free | D degree 1 | no D |
|---|---|---|---|---|---|---|
| RPC 2 m push broom | 0.015, **pole** | 18 | 0.00049 | 0.00049 | 0.00049 | 0.00049 |
| RPC 0.5 m push broom | 0.15, **pole** | 18 | 0.0018 | 0.0018 | 0.0018 | 0.0018 |
| RPC 100 px chip | 0.076, **pole** | 18 | 0.00052 | 0.00042 (λ 0.1) | 0.00041 | 0.00041 |
| RSM push broom 3 x 2, worst section | 0.47, **pole** (all 6) | 18 | 0.00058 | 0.00058 | 0.00048 | 0.00049 |
| RPC frame camera | 5e-9 | 17 | 5e-8 | 5e-9 (λ 1e-9) | 7e-8 | 2.5e-6 |
| RSM frame camera, local rc | 6e-7, **pole** | 18 | 2e-9 | 2e-9 | 2e-9 | 2.3e-6 |
| RPC of the real RPC | 0.0080 | 1 | 0.0080 | 0.0080 (to λ 1e-3) | **0.28** | **0.15** |
| RPC `igc_staring2` | 3.0 | 0 | 3.0 | 3.0 | 14 | 45 |
| RSM `igc_staring2`, one section | 0.77, **pole** (tolerance) | 0 | 0.77, pole | 0.77 (λ 1e-4) | 9.9 | 17 |
| RSM `igc_staring2` 3 x 2, sections | 0.08 to 0.28, sec 5 **pole** | 3 to 6 | 0.08 to 0.29 | same | 0.15 to 0.45 | 0.19 to 4.6 |
| RPC / RSM `igc_staring` | 5e4 / 1.3e5, **pole** | 0 | pole | RPC: 2.1e3 (λ 1; poles up to 0.1) | pole | 1.9e3 / 1.4e3 |

(geocal's normalization of the 2 m push broom, `crosscheck.py`: λ = 0 gives **0.10 px** between the fit points
against 0.00035 px at them; λ = 1e-6 gives 0.00049.)

What this shows:

1. **The poles on near-polynomial images are ill conditioning, and it is measurable.** Push brooms, chips and
   multi-section push brooms have 17 to 18 flat directions (condition numbers 1e7 to 1e12): the data don't constrain
   the denominator, the λ = 0 solution picks a near common factor of N and D, and it is **30 to 300 times worse
   between the fit points** than a well conditioned fit (0.015 to 0.47 px against 0.0005). Small λ (1e-6 to 1e-5)
   removes the pole and gives the best validation error. The fit error at the nodes does not show the problem.
2. **Where a denominator is needed, ridge keeps it and degree 1 doesn't.** The real RPC: λ up to 1e-3 keeps 0.008
   px; degree 1 is 0.28 px, no denominator 0.15. The frame camera is projective (exactly rational in local rc): λ
   = 1e-9 recovers it to 2e-9 px where λ = 0 had a pole. So ridge is better than the degree 1 fallback the tests
   use now.
3. **Ridge large enough is a pure polynomial**, so increasing λ always reaches a pole-free fit; the question is
   only its accuracy.
4. **The bowtie cases are a different problem.** `igc_staring` (±66°) has no usable single rational fit at any λ
   (pole, or 1.9e3 px as a polynomial): it needs a grid or more sections, as the existing tests use. `igc_staring2`
   in 3 x 2 sections fits to 0.08 to 0.28 px; regularization removes section 5's pole at no cost.
5. **A pole that isn't ill conditioning.** On a 41 x 41 x 20 grid over `igc_staring2`'s section 0, λ = 0 gives
   74 px at the nodes and 4 px between, with a pole, and only 1 flat direction; λ = 1e-5 still has a pole; **λ =
   1e-3 gives 0.14 px**, better than λ = 0 on the 21 grid (0.17) and a pure polynomial (0.32). The cause is the
   linearized residual (v·D - N) being small where D goes to 0, not item 1's flat directions. The fixture's attitude
   does have kinks at every line (`OrbitQuaternionList`, one artificial orbit sample per line; the second difference
   of ground x along a line is 100 times its median at integer lines), but nothing here shows the kinks cause the
   pole. Either way a fixed λ is not enough: the search, driven by the pole check, is.
6. **Reweighting by 1/D² (the iterative refinement, from λ = 0) never removed a pole.** It was better in some cases
   (chip 0.076 to 0.0026 px; the frame camera in local rc; `igc_staring2`; push broom sections 0 to 2) and worse in
   others (both push brooms; section 4 of the bowtie gains a pole). After a ridge fit D ≈ 1, so it does nothing there
   (the review checked: identical numbers). Not recommended, because it adds nothing to the ridge fit. (A first
   draft of this note said it made every case worse; the review corrected that.)
7. **The denominator's max/min ratio is not a good conditioning test.** `igc_staring2` as one RPC needs a ratio
   of 13 (3 px; with a ratio limit of 2.5 it is 14 px), and is well conditioned (no flat directions). The singular
   values are the measure that separates ill conditioning (many equivalent solutions) from a strongly rational
   truth. The pole check's tolerance (|D| ≥ 0.05 max|D|) already bounds the ratio at 20.
8. **The NITF TRE makes the λ = 0 defect worse** (found in the review, rerun by the plan's session). RPC00B keeps 7
   significant digits (`%+010.6E`, pynitf's `_tre_rpc_coeff_format`). Rounding the coefficients to that: the 2 m
   push broom at λ = 0 goes 0.015 to **0.088 px** (6 digits: 5.9 px), the chip 0.076 to 0.11, while the λ₀ fits stay
   at 0.00047 and 0.00052. The near common factor solution has cancelling coefficients and so needs every digit; the
   ridge solution doesn't. 7 digits also limit every RPC to about 1e-4 to 1e-2 px (frame camera 0.00035, real RPC
   0.013 with either fit), so τ = 0.01 px is the right size. GDAL metadata writes `{:.16e}`, so only NITF output is
   affected. This is the strongest user visible reason for the change.
9. **Regularizing the numerator too: no** (checked in the review). A numerator ridge at λ₀ costs the frame camera
   5e-8 to 2e-6 px (2e-4 at 10 λ₀) and gains nothing elsewhere: the minimum norm SVD solution already keeps the
   numerator coefficients O(1) (largest about 1.2). Tao and Hu 2001 regularize all the coefficients
   ((AᵀA + h²I)⁻¹); the denominator-only ridge here is a deliberate departure from that, and the code comment says so.

## Proposal

* **Fit:** ridge on the denominator coefficients, one shared helper for `Rpc::fit_all` and
  `RsmRationalPolynomial::fit_data` (each RSM section its own). Start at λ₀ = τ / s, where s is the image half size
  in pixels (line or sample scale) and τ a pixel tolerance (0.01 px). The reason: the flatness test is σ·s < τ,
  i.e. σ < τ/s = λ₀, and a ridge of λ damps exactly the directions with σ < λ, so λ₀ damps every denominator
  direction flatter than τ by construction. Per case it is 2e-5 for the 2 m push broom, 7e-7 for the real RPC, 2e-4
  for the chip, 1e-5 for the frame camera (cost 4.6e-8 px); the single section bowtie RSM needs one x 10 step.
  Implementation: append nd rows with √n·λ in the denominator columns to `ln_jac` / `smp_jac` (zero right hand
  side) before `linear_least_squares`, whose column scaling then covers them; this reproduces the script exactly.
  Without the √n the λ values here are off by √8820 ≈ 94.
* **Search:** if the pole check fails, λ x 10 until it passes. Large λ makes the denominator coefficients O(1/λ²),
  so D → 1 and the search always ends pole-free (`igc_staring` as an RPC: pole-free at λ = 1, at 2060 px, which the
  accuracy check then rejects); cap it (λ = 10) so the end is explicit.
  The first pole-free λ is not always the best (chip: 0.00052 px against 0.00042 at λ = 0.1; dense bowtie: 0.20
  against 0.14 at λ = 1e-3), so continue a few decades (3?) past it and take the pole-free λ with the smallest
  error at the validation points below. (Choosing on the points we then report makes the reported error slightly
  optimistic; negligible with about 7600 points and 4 candidates.)
* **Conditioning check (a separate function, as asked):** the singular values of the column scaled fit matrix,
  returned as the number of directions flatter than τ and the smallest in pixels. With λ₀ the denominator
  directions can't be flat, so this checks the result (a test asserts it) and reports numerator-only flatness (an
  over-ordered numerator on a small section), which doesn't make poles. Exposed to python for diagnosis; not a
  raise by itself.
* **Accuracy at points that are not fit points:** the node error misses both failure modes above. Evaluate the
  fit at the centres of the fit grid's cells, one more pass of image ground connection calls (about 7600 on top of
  `generate_rpc`'s 8820, so roughly twice the time). RSM's second pass points are fit points, so they can't stand
  in for this. Report it: `generate_rpc` writes the validation bias and RMS into `error_bias` / `error_random`
  (today always 0, "we don't calculate these"), and raises only if a tolerance argument is given and exceeded
  (default none, or generous: `igc_staring2` as one RPC was a silent 3 px RPC in 1.x); RSM records it in its fit
  error.
* **Tests:** a round trip through the RPC00B TRE (item 8) as the regression test for the push broom; the RSM on
  the real `fit` path with the second pass, single and multi-section; the edges (maintainer's guidance below).
* **Drop** the degree 1 test fixtures (back to 3/3), the reweighting and the ratio limit. The finders' programs blocked by D5
  run as written.
* **1.28:** its `generate_rpc` (no pole check) gives push broom RPCs that are 0.1 px off between the fit points.
  **Not backported (maintainer, 2026-11-30):** nothing in our own processing uses RPC or RSM now; this is for
  external customers who depend on the formulation, so 2.0 only.

## Maintainer's guidance (2026-11-30)

The results look good and the regularization improves things. At some point an RSM just doesn't work (ECOSTRESS,
for example); push broom and frame cameras can fall back to GLAS/GFM. So the tests are mostly worth having at the
edges, to know where things break down (the bowtie cases are such edges: `igc_staring` at ±66° breaks a single
rational fit; `igc_staring2` works in sections). Changing the coefficients is not a problem: RPCs and RSMs are used
as black boxes, and only the final answer matters.

## Review

Reviewed 2026-11-30 by a Fable agent (scripts `review_check.py`, `dense2_review.log` in the same scratchpad). It
checked every table number against `run1.log` and reran `crosscheck.py` and `dense2.py`. Verdict: the experiment is
sound and the proposal adoptable with its corrections, which are folded in above: the RSM second pass (method), the
flat direction counts, items 5 and 6, items 8 (TRE) and 9 (numerator) new, the reason for λ₀, the √n, the search
cap, `error_bias` / `error_random` and the raise default.

## Open for the maintainer

* τ = 0.01 px (consistent with the TRE's precision, item 8)?
* `generate_rpc`'s raise: no default tolerance (report the error in `error_bias` / `error_random` only), or a
  generous one?

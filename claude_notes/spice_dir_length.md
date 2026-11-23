# SPICE 255 character path limit (branch `spice_dir_length`, 2026-11-17)

Written on `maintain_1.28` (commit `da05a698`, `claude_documents/` there). Ported to `develop_2_0` the same day:
`std::filesystem` and the standard library instead of Boost, the helpers inside `#ifdef HAVE_SPICE`, and one fix
(below, "`short_dir` hang").

## The problem

CSPICE limits file names to 255 characters (FORTRAN `CHARACTER*255` buffers). `furnsh` (`keeper.c`) signals:

- `SPICE(FILENAMETOOLONG)` if the name passed to `furnsh` is longer than 255, or a `KERNELS_TO_LOAD` entry is,
  or a path symbol expands a `KERNELS_TO_LOAD` entry past 255 (`keeper.c` lines ~971, ~1104, ~1176).
- `SPICE(PATHTOOLONG)` if a `PATH_VALUES` entry of a meta-kernel is longer than 255 (`keeper.c` ~1053). This is
  the one hit in practice: `$SPICEDATA/geocal.ker` sets `PATH_VALUES` to the absolute `$SPICEDATA` directory.

`python/tests/unit/spice_long_path_test.py` reproduces both errors.

## Why `SpiceHelper::add_kernel` passes the absolute path to `furnsh_c`

(Phase 8 step 8.4, 2026-11-22: `add_kernel` no longer changes into the kernel's directory, since the current
directory is process wide and other threads use it. A meta-kernel with relative names in `KERNELS_TO_LOAD` or
`PATH_VALUES` is loaded through a copy with absolute names instead (`meta_kernel_copy` in `spice_helper.cc`), which
also removes the reopen problem below for its binary kernels. The rest of this note is from before that.)

`add_kernel` changes into the kernel's directory (`DirChange`) but still passes `furnsh_c` the absolute path. A
relative name would avoid the limit, but SPICE keeps the name and uses it after `furnsh` returns, when the cwd may
be different. Checked against the CSPICE source in `../spice-repo` (`cspice/src/cspice`):

1. **Binary kernels are reopened by name.** The DAF/DAS handle manager (`zzddhman.c`) keeps at most `UTSIZE` = 23
   files attached to logical units. When more binary kernels are loaded, it closes the least used ones, and
   `ZZDDHHLU` reopens a file later with `f_open` on its stored name (`ftnam`, ~line 2255). A relative name is
   resolved against the cwd at that time. This breaks: `spice_dir_length/reopen.c` (in this directory) loads `de.bsp` by a relative
   name from inside `kdir`, goes back to the parent, loads 30 binary PCKs, then calls `spkezr`:

   ```
   === relative
   spkezr after loading 30 PCKs: SPICE(FILEOPENFAIL)
     Attempt to reconnect logical unit to file 'de.bsp' failed. IOSTAT was 2.
   === absolute
   spkezr after loading 30 PCKs: ok
   ```

   (Build: `cc -I$CONDA_PREFIX/include reopen.c $CONDA_PREFIX/lib/libcspice.a -lm`, run in a directory with
   `kdir/de.bsp` and `kdir/p00.bpc` ... `kdir/p29.bpc`, copies of the env's `de432s.bsp` and
   `earth_latest_high_prec.bpc`.) From the source, if a different file with the same relative name exists in
   the new cwd, the reopen would succeed and read the wrong file (not tested).

2. **Duplicate binary loads are detected by name.** `ZZDDHF2H` does a FORTRAN `INQUIRE` on each stored name; libf2c's
   `f_inqu` (`inquire.c`) `stat`s that name relative to the current cwd and compares inode/device. A relative
   stored name gives the wrong answer after a `chdir` (from reading the source, not tested). (`f_inqu` also copies the name into a `char buf[256]`.)

3. **`kinfo`/`unload` match the exact string** (`keeper.c` ~2060, `isrchc_` over `files`, which are `CHARACTER*255`).
   `SpiceHelper::kernel_loaded` already works around this by trying the name and then the absolute path.

Text kernels are read into the kernel pool once, so only 3 applies to them. A meta-kernel is just a text kernel, but
the kernels it loads are binary ones, so 1 and 2 apply to its `KERNELS_TO_LOAD` entries after path expansion.

So a fix can't simply hand SPICE relative names; the names SPICE stores must stay valid whatever the cwd is.

## The fix (`spice_helper.cc`)

`SpiceHelper::add_kernel` passes `furnsh_c` the name from `spice_kernel_name(full_path)`. Short paths are passed
unchanged. Otherwise:

- A per-process temporary directory, `$TMPDIR/geocal-spice-XXXXXX` (`temp_directory_path`,
  `/tmp` if that is longer than 100 characters; created with `mkdtemp`), made the first time it is needed.
- **Long kernel path**: a symbolic link `dN` to the kernel's directory, and SPICE gets `<tmp>/dN/<file>`. Each
  distinct directory gets its own link, so kernels with the same name in different directories don't clash. If a
  link name already exists with a different target (e.g. made by a forked parent or child), the next number is used.
- **Meta-kernel** (a text kernel with `PATH_VALUES` in a `\begindata` section) where some `PATH_VALUES` entry plus
  the longest `KERNELS_TO_LOAD` entry is over 255: a copy `<tmp>/m<pid>_<n>_<file>` with every `PATH_VALUES` entry
  replaced by a `dN` link, written with the `+` continuation in 60 character pieces (text kernel strings are
  limited to 80 characters). The rest of the file is unchanged. `add_kernel` still changes to the original
  meta-kernel's directory, so relative `KERNELS_TO_LOAD` entries work as before.
- `kernel_loaded` also checks the name we gave SPICE (map from absolute path to SPICE name).
- The directory is removed at exit (static destructor), only by the process that created it, since forked children
  share it.

The links are absolute, so the binary kernel reopen (1 above) and `INQUIRE` (2) keep working whatever the cwd.

**`short_dir` hang (found reviewing `da05a698`, fixed in the `develop_2_0` port).** `short_dir` tried the next link
name after *any* error from `create_directory_symlink`, not only "file exists". With any other error (the temporary
directory removed, e.g. by a tmp cleaner or by the parent of a forked child exiting; `/tmp` not writable or full) every
name fails the same way and `add_kernel` loops forever. Now only `file_exists` moves on to the next name; other
errors throw, naming the link and the reason.

Not handled: a literal (no path symbol) `KERNELS_TO_LOAD` entry that is itself over 255 characters, and `+=`
assignments to `PATH_VALUES`.

Tests: `python/tests/unit/spice_long_path_test.py` (long kernel path, long `PATH_VALUES`, and `$SPICEDATA` in a
long directory, which checks the binary PCK and SPK through `conversion_quaternion` and `Ecr.sub_solar_point`), and
the C++ `spice_helper/long_path_test` (long kernel path and long `PATH_VALUES`).

## Build used

On `maintain_1.28`: `/data2/smythdata/geocal-build-1.28/build-spice-debug` (frenchpeas): `--enable-debug
--without-documentation`, installed into its own `install/`, using the 1.28 pixi env at `geocal-build-1.28/build-pixi`
(run through `build.sh` there, which starts from a clean environment). Since the env has its own `libgeocal` installed,
which comes first in the RPATH of `geocal_test_all`, run the C++ tests with `LD_PRELOAD=$PWD/.libs/libgeocal.so.0`, and
the Python tests with `PYTHONPATH=install/lib/python3.13/site-packages LD_PRELOAD=install/lib/libgeocal.so.0`. Without
the preload you silently test the env's library.

On `develop_2_0`: the usual `build-pixi` (`./geocal_test_all --run_test=spice_helper`, and after `make install`,
`pytest tests/unit/spice_long_path_test.py`).

### `taetm` hangs and crashes under `LD_PRELOAD` (not caused by this fix)

The first full pytest run hung for over two hours in the `picmtch5_test.py` fixture: `vicarb f2` deadlocked
between `taetm` and `f2`. The preload is inherited by `vicarb`, so `taetm` (the VICAR shell, from the `vicar`
conda package, repository `Cartography-jpl/vicar`) loads `libgeocal`, and with it OpenBLAS, which starts a pool of
11 threads. `taetm` relies on signals, and a signal can be delivered to one of those threads. Running the `f2`
command in a loop (100 runs each):

| | hangs | crashes (segfault, "stack smashing detected") |
|---|---|---|
| no preload | 0 | 0 |
| preload env's (old) `libgeocal` | 0 | 1-2 of 40-60 |
| preload this build's `libgeocal` | 0 | 4 |
| this build, `OPENBLAS_NUM_THREADS=1` | 0 | 0 |

The core dump was of `taetm`, crashing after a signal handler jumped to address 0, with the OpenBLAS threads idle.
So this is the preload, with the old library as well, and nothing to do with SPICE. Normal installs don't preload,
so `taetm` doesn't load `libgeocal`. Fixed for the tests by `vicar_env()` in `tests/fixtures/vicar_func.py`, which
sets `OPENBLAS_NUM_THREADS=1` for the `vicarb` processes the tests start.

Full suite with the preload on `maintain_1.28` (before that fix): 148 passed, 79 skipped, 2 errors (the picmtch5 fixture I killed).

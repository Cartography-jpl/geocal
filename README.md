# GeoCal
This provides software for map projection, geometric calibration, 
simultaneous bundle adjustment, etc. (NPO 20999).

The software is made up of a core C++ library, python wrappers that allows 
the library to be used through python, and a number of support executables. 
Most programs are written in python.

## Branches

* `develop_2_0`: GeoCal 2.0, under development. Needs C++23 (gcc 14 or
  newer) and current dependencies, and changes the API (see
  [RELEASE_NOTES_2.0.md](RELEASE_NOTES_2.0.md)).
* `maintain_1.28`: GeoCal 1.28, for existing systems that build with C++17
  (for example gcc 11) and the current dependencies. Bug fixes only; a fix is
  made on `develop_2_0` first and then ported back.
* `master`: the latest release.

## Documentation

There is higher level documentation at [Github GeoCal Documentation](https://github.jpl.nasa.gov/Cartography/GeoCalDocumentation). In particular, there
is detailed documentation about one specific mission [MSPI Documentation](https://github.jpl.nasa.gov/pages/Cartography/GeoCalDocumentation/introduction.html).

There is lower level doxgyen documentation describing each class in details.
You can create a local copy as part of:

    make install

where create doxygen documentation for the C++ code.
This will appear in the directory \<install prefix\>/share/doc/geocal.

The documentation can also be viewed from a version pushed into
[Github Pages](https://github.jpl.nasa.gov/pages/Cartography/geocal).
If you work on documentation, you can rebuild the version in Github using
the command

    make github-pages

We also generate python documentation for all of the python code. This
is available in for example in ipython using the normal "help(class)".

## Building

This uses the standard autotools build (the configure/make cycle common
to many software packages). Generic instructions can be be found in
the [INSTALL](INSTALL) file.

There are a number of dependencies for geocal (described below). As an
example, explicit directions for building on a bare Centos 7 can be found
in [Centos 7 Build](README_centos7_build.md)

We can also get the dependencies through [Conda](https://conda.io/docs/).
The usual way is the [pixi](https://pixi.sh) environment in [env](env)
(see [env/README.md](env/README.md)): `env/linux/pixi.toml` lists every
package the build and the tests use, and `make create-env` there creates
the environment. (Geocal 1.x used the `afids-development-tools` conda
metapackage for this. Geocal 2.0 doesn't: the list is in `pixi.toml`.)

If you have a conda environment set up some other way (e.g., conda
activate <env_dir>), you can install the python packages with:

    conda install --yes --file requirements.txt
    conda install --yes --file extra_anaconda_requirements.txt
	
For either of these, there are packages not available in the standard conda
channels (e.g., spice). We have these available at [afids-conda-package](https://github.jpl.nasa.gov/Cartography/afids-conda-package), look there for directions
on setting of the afids-conda-package channel.

A note on the build. We have unit tests run with the standard GNU target
"make check". There is also a standard GNU target "installcheck" that can
be used to run unit tests that require the install step first. However this
is less commonly known, so I wanted to point this out. The various python 
unit tests can only be tested after an install. So a full test cycle would
be:

    make -j 20 all
    make -j 20 check
    make install
    make -j 20 installcheck

Replace -j 20 with whatever is reasonable on your system. Also note that
the install step can't be done in parallel, again this is pretty standard
GNU build.

## The wheel (pip install, no conda)

Besides the conda packages (the main way to get geocal), geocal can be
built as one self-contained wheel for an ordinary python environment:

    pip install geocal-2.0-cp313-abi3-manylinux_2_28_x86_64.whl

It runs on Linux with glibc 2.28 or later (RHEL 8 and later, Ubuntu 20.04
and later), with python 3.13 or any later python (it is built for python's
stable ABI, abi3). pip installs its python
dependencies (numpy, scipy, matplotlib, h5py, pandas, tabulate,
jsonpickle); `pip install "geocal[umfpack]"` adds scikit-umfpack for
faster sparse solves, where pip has a build of it. Everything else is
inside the wheel: `libgeocal`, GDAL and the rest of its libraries (under
their own names, so they don't conflict with numpy's or h5py's), GDAL's
and PROJ's data, and the GDAL plugins for VICAR, HDF5, netCDF,
JPEG2000 and HDF4. If you set `GDAL_DATA`, `PROJ_DATA` or
`GDAL_DRIVER_PATH` yourself, those are used instead.

What the wheel doesn't have:

* the C++ headers and `geocal.pc`: a project that compiles against geocal
  (ECOSTRESS, use-geocal-skeleton) uses the conda package;
* MSP and ISIS, the AFIDS and VICAR programs, and the python programs that
  run them;
* `EciTodBurl` conversions (they need the carto library) and `picmtch5`;
* the GDAL python bindings (`osgeo`): the functions that use them
  (shape files, `misc.mars_fix_projection`, ...) need a separate GDAL
  python install, and no `osgeo` object can be passed to geocal;
* `pynitf` (JPL internal), for the NITF functions;
* data: point `SPICEDATA` at a SPICE kernel directory with a `geocal.ker`
  (the conda package's names its kernels by absolute path, so a copy needs
  those paths edited), `AFIDS_VDEV_DATA` at the AFIDS data (the EGM96 geoid
  for `DatumGeoid96` and the default `SrtmDem`), and `ELEV_ROOT` at the
  elevation data, as with the conda package.

To build it: create the environment with the oldest supported python
(`make -C env create-env ENV_NAME=abi3`, see [env/README.md](env/README.md)),
configure a build without carto (`--without-carto`, and without MSP and ISIS)
with `--with-python-stable-abi=<that environment>`, then `make wheel`
(switching an existing build recompiles all the bindings). That
installs, then writes the wheel to `wheel/` in the build directory
(`script/make_wheel.py`, then `script/repair_wheel.py`, which copies the
libraries in, including a renamed copy of the compiler's `libstdc++`). Without
`--with-python-stable-abi` the wheel is for the build's python only
(`cp314-cp314`). `script/wheel_container_test.sh WHEEL` installs it in a bare
AlmaLinux 8 container (podman or docker) and runs the python tests there
(`WHEEL_TEST_PYTHON=cp314` to use a newer python than the wheel's oldest).

## Extending geocal

In addition to just using geocal, you may want to extend it. If you are just
using this as a python library, nothing special needs to be done. If on the
other hand you are extending the C++ (e.g., add a instrument specific camera
model) and want to access it through python,
there is some cookie cutter set up to use. We have a number of examples of
projects, such as:

* [ECOSTRESS](https://github.jpl.nasa.gov/ecostress/ecostress-level1)
* [OCO-3](https://github.jpl.nasa.gov/OCO/oco3-level1)

Because this has been done a few times, we've created a skeleton that can be used
to get started. This skeleton has some placeholder code that can be removed
when you have other examples (e.g., example C++ code).

* [use-geocal-skeleton](https://github.jpl.nasa.gov/Cartography/use-geocal-skeleton)

## Dependencies

The GeoCal library has a few required library dependencies, and a number
of optional libraries. The configure step will search for the optional
libraries, and in if found the code that depends on them will be included.
If not found, then that portion of the library will not be built. 

A summary of what will be built will be displayed at the end of the configure
step. For example:

```
pistol% ../geocal-repo/configure
  <lots of checking messages>

GeoCal is now configured

  Installation directory:        /home/smyth/Local/geocal-build/install
  Build debug version:           no
  Fortran compiler:               
  C compiler:                    gcc -O2 -g -march=native -Wall
  CXX compiler:                  g++ -O2 -g -march=native -Wall

  Build python bindings:         yes (nanobind 3.1.0)
  Install documentation:         yes
  Include boost serialization:   yes
  Have AFIDS Data:               yes
  Have AFIDS:                    yes
  Have Carto library:            yes
  Have HDF5:                     yes
  Have HDFEOS5:                  yes
  Have MSPI-Shared:              yes
  Have Python OGR Module:        yes
  Have SPICE:                    yes
  Have VICAR GDAL Plugin:        yes
  Have VICAR Run Time Library:   yes
```

The required libraries are 

* [Boost](http://www.boost.org) (need version >= 1.84) 
* [Blitz](http://sourceforge.net/projects/blitz/) (need >=0.9) 
* [GSL](http://www.gnu.org/software/gsl)
* [CSPICE](http://naif.jpl.nasa.gov/naif/toolkit.html)
* [GDAL](http://www.gdal.org), [python](https://www.python.org/)

The normal distribution of CSPICE is a static library. We require a shared
version of this library. A shared build of this is available in the package
[spice](https://github.jpl.nasa.gov/Cartography/spice), this is just the
normal JPL CSPICE but with build scripts added for making a shared library.

In addition, CSPICE depends on a number of spice kernels to actually work.
Again, we have this at [AFIDS](https://github.jpl.nasa.gov/Cartography/afids),
but contact Mike.M.Smyth@jpl.nasa.gov to give you just the data files. 

When using the CSPICE library, you'll need to set the environment variable
SPICEDATA to point to the location of the data, e.g.,:

    export SPICEDATA=/data/linux_ops/AIRMSPI/tools_03232015/install_fedora20/data/cspice

(This is not needed to build or run the unit tests).

The python version should be 2.7, or python >= 3.5. In addition to
python, you should have the libraries listed in requirements.txt. I
often install these in a virtual environment, which you can do if you
don't want to install these at the system level.

## Optional dependencies

There are other libraries that will be used if available.

* The [Doxygen](http://www.stack.nl/~dimitri/doxygen) tools will be used to
  make HTML documentation of the C++ library. This documentation is also
  available in python.

* [nanobind](https://nanobind.readthedocs.io) builds the python bindings
  (the `geocal_cxx` package). configure requires it unless you give
  `--without-python-bindings`, which builds only the C++ library.

* The library 
  [VICAR GDAL Plugin](https://github.jpl.nasa.gov/Cartography/vicar_gdalplugin)
   adds support to GDAL for the VICAR file format.

* The library
  [VICAR RTL](https://github.jpl.nasa.gov/Cartography/vicar_rtl) gives support
  for reading and writing VICAR format files. Even without this library GeoCal
  has some basic support for reading VICAR file format.

* The AFIDS data directories can be used to supply various data sets such
   as the SRTM DEM. Contact Mike.M.Smyth@jpl.nasa.gov for details about this.

* The [HDF5](http://www.hdfgroup.org/HDF5) library can be used to directly
  read and write HDF 5. There is also already support in GDAL for using HDF 5
  (depending on the build options used for GDAL).

* The carto library is used for a few cartography lab classes. These are 
  primarily used for backwards testing, most people will not be interested
  in this code.

* The python OGR library is an optional installation of 
  [GDAL](http://www.gdal.org). If available, this can be used by code that
  works with for example ESRI Shape files.

* The [MSPI-Shared](https://github.jpl.nasa.gov/MSPI/MSPI-Shared) library
  can be used to support MSPI file format read and write classes.


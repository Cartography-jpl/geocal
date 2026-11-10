from setuptools import setup

# Namespace packages are a bit on the new side. If you haven't seen
# this before, look at https://packaging.python.org/guides/packaging-namespace-packages/#pkgutil-style-namespace-packages for a description of
# this.
setup(
    name="geocal",
    # Keep in step with AC_INIT in configure.ac.
    version="2.0",
    description="GeoCal",
    author="Mike Smyth",
    author_email="mike.m.smyth@jpl.nasa.gov",
    # LICENSE (BSD 3-clause, Caltech) is the license. setup.py used to say
    # "Apache 2.0", which was wrong.
    license="BSD-3-Clause",
    packages=["geocal"],
    package_data={
        "geocal": ["cib01_mapinfo.xml", "data/isis_camera/*", "py.typed", "*.pyi"]
    },
    install_requires=[
        "numpy",
        "scipy",
        "matplotlib",
        "h5py",
        "scikit-umfpack",
        "pandas",
    ],
)

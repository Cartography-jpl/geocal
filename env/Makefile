# Install conda environment
# --------------------------------------
# Things the user can change. Note you can change this by creating a Makefile.local
# to set these variables, or just set it on the make line.

# Should we install the latest conda packages, or the "pixi.lock" set known to
# work (which will often lag the latest conda packages). Most of the time
# latest should work fine, but there might be the occasional breakage (e.g.,
# conda moves to a newer version of python and our various packages haven't
# been rebuilt yet the newer python, a python package update breaks
# something).
# ---------------------------------------------------------------------------
PIXI_LOCKED=yes
# pixi reads its own PIXI_LOCKED environment variable (true/false), and make
# exports a variable given on its command line, so "make PIXI_LOCKED=no"
# would make pixi fail. Keep ours out of pixi's environment.
unexport PIXI_LOCKED

mkfile_dir := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
# Which environment: empty for the default development environment
# (linux/ or osx/), or the name of another directory here (gcc14 for the
# minimums build, newest for the canary; see README.md).
# ---------------------------------------------------------------------------
ENV_NAME=

# Location of environment we create
# ---------------------------------------------------------------------------
ifeq '$(ENV_NAME)' ''
ENV_DIR=$(abspath $(mkfile_dir)../../geocal-build/build-pixi)
else
ENV_DIR=$(abspath $(mkfile_dir)../../geocal-build/build-$(ENV_NAME))
endif

# Location of afids conda packages (you can check this out from
# git@github.jpl.nasa.gov:Cartography/afids-conda-package.git
# ---------------------------------------------------------------------------
CONDA_PACKAGE_DIR=$(abspath $(mkfile_dir)../../afids-conda-package/afids-conda-channel)

# Do we have the MSP (Mensuration Service Program) software and want to
# wrap it?
# ---------------------------------------------------------------------------

MSP_INSTALL=no

# Location of MSP software, if we are installing
# ---------------------------------------------------------------------------

MSP_PREFIX=need_to_Set

# Do we have the ISIS install, and want to use it?
# ---------------------------------------------------------------------------

HAVE_ISIS=no

# Location of ISIS software and data
# ---------------------------------------------------------------------------

ISISROOT=/opt/isis
ISISDATA=/opt/afids/data/isisdata

# Include a Makefile.local to override things, if found
# ---------------------------------------------------------------------------

-include Makefile.local

# ---------------------------------------------------------------------------
# Past this point are the rules, shouldn't need to modify these
# ---------------------------------------------------------------------------

OS := $(shell uname -s)

ifneq '$(ENV_NAME)' ''
  PIXI_LOCK_DIR:=$(mkfile_dir)/$(ENV_NAME)
else ifeq ($(OS),Darwin)
  PIXI_LOCK_DIR:=$(mkfile_dir)/osx
else
  PIXI_LOCK_DIR:=$(mkfile_dir)/linux
endif

# The canary has no lock file, on purpose: it always gets the newest
# packages ("make update-env ENV_NAME=newest" before each use).
ifeq '$(ENV_NAME)' 'newest'
  PIXI_LOCKED=no
endif

$(ENV_DIR)/pixi.toml: $(PIXI_LOCK_DIR)/pixi.toml
	sed s"|fake-afids-conda-channel|$(CONDA_PACKAGE_DIR)|"g $< > $@

$(ENV_DIR)/pixi.lock: $(PIXI_LOCK_DIR)/pixi.lock
	sed s"|fake-afids-conda-channel|$(CONDA_PACKAGE_DIR)|"g $< > $@

ifeq '$(PIXI_LOCKED)' 'yes'
PIXI_FILE_INSTALL= $(ENV_DIR)/pixi.toml $(ENV_DIR)/pixi.lock

PIXI_FILE_DEPEND=$(PIXI_LOCK_DIR)/pixi.toml $(PIXI_LOCK_DIR)/pixi.lock

PIXI_INSTALL_COMMAND= pixi install --frozen --manifest-path $(ENV_DIR)
else
# Unlocked: use pixi.toml (which pins only what we need to), but solve
# for the latest packages rather than using pixi.lock.

PIXI_FILE_INSTALL= $(ENV_DIR)/pixi.toml

PIXI_FILE_DEPEND=$(PIXI_LOCK_DIR)/pixi.toml

PIXI_INSTALL_COMMAND= pixi install --manifest-path $(ENV_DIR)

endif

ifeq '$(MSP_INSTALL)' 'yes'

PIXI_INSTALL_COMMAND+= && pixi run --manifest-path $(ENV_DIR) bash -c "\$$CONDA_PREFIX/bin/conda env config vars set MSP_DATA_DIR=$(MSP_PREFIX)/data MSPCCS_DATA=$(MSP_PREFIX)/data CSM_PLUGIN_DIR=$(MSP_PREFIX)/plugins/"
EXTRA_CONFIG=--with-msp=$(MSP_PREFIX)
else
EXTRA_CONFIG=
endif

ifeq '$(HAVE_ISIS)' 'yes'

PIXI_INSTALL_COMMAND+= && pixi run --manifest-path $(ENV_DIR) bash -c "\$$CONDA_PREFIX/bin/conda env config vars set ISISROOT=$(ISISROOT) ISISDATA=$(ISISDATA)"

endif

# Add the "configure" pixi task. This depends on the local machine (source
# path, MSP), so it isn't kept in the committed pixi.toml.
PIXI_TASK_COMMAND= (pixi task rm configure --manifest-path $(ENV_DIR) || true) && \
  pixi task add configure "$(abspath $(mkfile_dir)/../configure) --prefix=\$$CONDA_PREFIX --enable-maintainer-mode $(EXTRA_CONFIG)" --manifest-path $(ENV_DIR)

$(ENV_DIR): $(PIXI_FILE_DEPEND)
	-rm -rf $(ENV_DIR)
	pixi init -c conda-forge -c $(CONDA_PACKAGE_DIR) $(ENV_DIR)
	rm $(ENV_DIR)/pixi.toml
	$(MAKE) $(PIXI_FILE_INSTALL)
	pixi config set --local run-post-link-scripts insecure --manifest-path $(ENV_DIR)
	$(PIXI_INSTALL_COMMAND)
	$(PIXI_TASK_COMMAND)

.PHONY: recreate-env update-env create-env update-lock

# Recreate the environment, deleting if already there
# ------------------------------------------------------------
recreate-env:
	-rm -rf $(ENV_DIR)
	$(MAKE) create-env

# Update the environment in place
# ------------------------------------------------------------
update-env:
	-rm -f $(ENV_DIR)/pixi.toml $(ENV_DIR)/pixi.lock
	$(MAKE) $(PIXI_FILE_INSTALL)
	$(PIXI_INSTALL_COMMAND)
	$(PIXI_TASK_COMMAND)

# Build the conda envirornment, if needed or out of date.
# ------------------------------------------------------------
create-env: $(ENV_DIR)

# Update lock files, from existing environment
# --------------------------------------------
update-lock:
	sed -e "s|$(CONDA_PACKAGE_DIR)|fake-afids-conda-channel|"g -e '/^configure = /d' $(ENV_DIR)/pixi.toml > $(PIXI_LOCK_DIR)/pixi.toml
	sed "s|$(CONDA_PACKAGE_DIR)|fake-afids-conda-channel|"g $(ENV_DIR)/pixi.lock > $(PIXI_LOCK_DIR)/pixi.lock


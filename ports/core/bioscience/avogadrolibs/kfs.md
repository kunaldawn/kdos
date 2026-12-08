## About

The Avogadro libraries are the core of Avogadro 2, a program for building and viewing molecules.
They hold:

- the data structures that describe a molecule or a crystal;
- readers and writers for the chemistry file formats;
- a renderer that draws with OpenGL, the standard programming interface for 3D graphics;
- the Qt 6 widgets and plugins that build, view and analyse a structure.

In KDOS they are there for [kalzium](#port-kalzium), whose molecule viewer is built on them. The
editor application itself, Avogadro 2, is a separate project and is not a port.

## Flags

- `-DBUILD_SHARED_LIBS=ON` — Build shared libraries, the kind a program loads when it starts
  instead of carrying its own copy. This is upstream's default.
- `-DENABLE_RPATH=OFF`, `-DCMAKE_SKIP_INSTALL_RPATH=ON` — Install the libraries and plugins with
  no run path. A run path is a list of directories, stored inside a library or program, where the
  loader looks for the libraries it needs. Avogadro's `cmake/InstallLocation.cmake` sets the
  install run path to `/usr/lib` whatever `ENABLE_RPATH` says, and with `ENABLE_RPATH` on it also
  adds the directory of every library it links. Turning `ENABLE_RPATH` off drops the added
  directories, and the skip drops the run path itself. The loader still finds the libraries,
  because they are in `/usr/lib`.
- `-DUSE_QT=ON`, `-DQT_VERSION=6`, `-DUSE_OPENGL=ON` — Build the Qt 6 widget, GUI and OpenGL
  rendering libraries and the plugins. They build on [qt6-qtbase](#port-qt6-qtbase),
  [glew](#port-glew) and [libglvnd](#port-libglvnd).
- `-DOpenGL_GL_PREFERENCE=GLVND` — Link OpenGL through libglvnd's `libOpenGL` rather than the
  legacy `libGL`.
- `-DUSE_HDF5=OFF`, `-DUSE_MMTF=OFF` — Leave out HDF5 storage of large data sets, and the MMTF
  format for macromolecules. Both are off in upstream's default. [hdf5](#port-hdf5) is a port but
  is not in `depends`, and no MMTF library is a port.
- `-DUSE_PYTHON=OFF` — Leave out the Python bindings of the library API, which let a Python
  program call the libraries. They are off in upstream's default.
- `-DUSE_SPGLIB=OFF`, `-DUSE_LIBMSYM=OFF`, `-DUSE_PLOTTER=OFF` — Leave out three groups of
  plugins: space groups (spglib), symmetry detection (libmsym), and the spectra, conformer, PDF
  and XRD plots (JKQTPlotter). None of the three libraries is a port, so those plugins are not
  built.
- `-DUSE_LIBARCHIVE=OFF` — Leave out the plugin package installer. It is the one plugin that needs
  libarchive, and it downloads plugin packages over the network at run time and unpacks them. The
  same switch gates the file library's reading and writing of compressed files (`.gz`, `.bz2`,
  `.xz`, `.zst`), so that is left out too.
- `-DBUILD_GPL_PLUGINS=OFF` — Leave out the code under the GPL: the QTAIM analysis plugin, and the
  GPL parts of the force-field plugin. The package then stays under the BSD licence named in
  `license`. Off is upstream's default.
- `-DUSE_EXTERNAL_NLOHMANN=ON`, `-DUSE_EXTERNAL_PUGIXML=ON`, `-DUSE_EXTERNAL_TOMLPLUSPLUS=ON` —
  Build against the [nlohmann-json](#port-nlohmann-json), [pugixml](#port-pugixml) and
  [tomlplusplus](#port-tomlplusplus) ports instead of the copies in the source tree.
- `-DPython3_EXECUTABLE=/usr/bin/python3` — Name the Python interpreter that runs the script
  plugins (input generators, charge models, script file formats). The build compiles this path
  into the GUI library, so the flag gives the system interpreter rather than whatever CMake finds
  first.

## Notes

Four plugins install data that is not in the main source: fragment insertion, peptide insertion,
the template tool and the input generators. That data comes from four more tarballs in `source`,
all tagged with the library's version.

The build looks for each one as a directory beside the source tree, named exactly `molecules`,
`crystals`, `fragments` and `avogenerators`. When one of the first three is absent, the build
clones it from GitHub. The build has no network, so that clone fails. The archives unpack with the
version in the directory name, so `build.sh` first moves each to the name the build expects.

A missing `avogenerators` is only reported and skipped. The `test -e` line after the install
therefore stops the build unless the generators' `pyproject.toml` is in the package.

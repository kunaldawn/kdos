## About
VTK is a C++ library for processing and drawing meshes, volumes and scientific data, with Python
bindings. [FreeCAD](#port-freecad)'s FEM workbench needs it, its Python modules included.

## Flags
- `-DVTK_USE_X=ON` — with `-DVTK_OPENGL_HAS_EGL=ON`, builds the X11 and the EGL render windows; VTK
  falls back to EGL when there is no display.
- `-DVTK_WRAP_PYTHON=ON` — without the bindings FreeCAD is built without its VTK filters.
- `-DVTK_GROUP_ENABLE_Qt=NO` — builds none of the Qt widgets.
- `-DVTK_MODULE_ENABLE_VTK_IOOCCT=NO` — leaves out the STEP and IGES reader.
- `-DVTK_MODULE_USE_EXTERNAL_VTK_eigen=ON` — this and every such switch that is `ON` uses the port
  instead of VTK's bundled copy.
- `-DVTK_MODULE_USE_EXTERNAL_VTK_hdf5=OFF` — VTK is written for HDF5 1.x and the
  [hdf5](#port-hdf5) port is 2.x.

## Notes
`-DLOGURU_STACKTRACES=0` in `CXXFLAGS` keeps the bundled logger off `<execinfo.h>`, which musl does not
have.

The bundled fmt, gl2ps, utfcpp and libharu stay although ports exist. VTK renames or forks them, so
they cannot clash with the ports in one process.

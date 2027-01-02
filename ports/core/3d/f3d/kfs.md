## About

F3D opens a 3D model in a plain window within a moment, or draws it to a picture with no window. It
gives Dolphin thumbnails of these files. It is built on [vtk](#port-vtk).

## Flags

- `-DF3D_PLUGIN_BUILD_USD=OFF`, `-DF3D_PLUGIN_BUILD_VDB=OFF`, `-DF3D_PLUGIN_BUILD_PDAL=OFF`,
  `-DF3D_PLUGIN_BUILD_WEBIFC=OFF` — USD and IFC need libraries that are not ports; OpenVDB and point
  clouds need modules the vtk port does not build.

## Notes

The vtk port draws through X11, or EGL with no display, so the window runs under Xwayland and a
thumbnail needs no display. Its Open File box is [kdialog](#port-kdialog).

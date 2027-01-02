## About
Goxel is a 3D voxel editor: you build a model out of cubes, paint it and export it to glTF, OBJ, PLY
or `.vox`. It draws its own interface with OpenGL through [glfw](#port-glfw) and links no toolkit.

## Flags
- `mode=release` — the default, `debug`, links AddressSanitizer into the program.
- `werror=false` — the default stops the build on any new compiler warning.
- `nfd_backend=portal` — opens the desktop's own file dialog over D-Bus; the default links GTK 3.

## Patches
- `goxel-app-id.patch` — gives the window the app id `goxel`; without it the app id is empty and the panel cannot match the window to its entry.

## Notes
`build.sh` writes its own `goxel.desktop` over upstream's, with the matching `StartupWMClass`.

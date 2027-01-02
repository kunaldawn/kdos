## Notes

The library and include directories are passed typed (`:PATH`): the project declares them as PATH
cache entries, and an untyped relative value becomes a path under the source tree. The bindings
stay under `include/Bindings/<language>`, which `lib3mfConfig.cmake` and OpenSCAD's `FindLib3MF`
name literally.

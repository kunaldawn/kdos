## Notes

The udev directory is `/usr/lib/udev`, where kpkg rebuilds the hwdb from; a hwdb file elsewhere
never tags a tablet `ID_INPUT_TABLET`. `libwacom-show-stylus` is removed, since the Python modules
it imports have no port.

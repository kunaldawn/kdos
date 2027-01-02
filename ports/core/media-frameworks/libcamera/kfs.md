## Notes

- The package is not byte-reproducible, because each build makes a new signing key.
  `kpkg verify --repro libcamera` reports a difference.
- Keep `-Dv4l2=disabled`: the `libcamerify` shim needs glibc symbols and crashes on musl.
- `-Dipas` must name every pipeline that has one, or that camera runs without auto-exposure and
  white balance.
- Keep `cam`'s SDL2 output off: sdl3 needs pipewire, which depends on libcamera.

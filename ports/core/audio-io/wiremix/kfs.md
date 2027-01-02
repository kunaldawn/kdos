## About

wiremix is a PipeWire mixer for the terminal. It shows each stream and device, its volume and where
it is routed, which `alsamixer` cannot. Its desktop entry is *Volume Mixer*.

## Notes

`pipewire-sys` and `libspa-sys` generate their bindings with `libclang` during the build.
`LIBCLANG_PATH` says where it is, and a statically linked build script could not load it, so the
build also fails without `-C target-feature=-crt-static`.

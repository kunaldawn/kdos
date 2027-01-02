## About

libvpl finds and loads Intel's [Quick Sync Video]{.idx} runtime, [vpl-gpu-rt](#port-vpl-gpu-rt). No
program in the tree links it yet.

## Flags

- `-DINSTALL_EXAMPLES=OFF` — no sample sources and clips.
- `-DVPL_INSTALL_LICENSEDIR=share/licenses/libvpl` — puts the licences where the others are.
- `-DVPL_INSTALL_ENVDIR=share/libvpl/env` — the default is `/usr/etc`, which the lint refuses; `build.sh` deletes the directory.

## Notes

The runtime is loaded with `dlopen`, so only `runtime` in the recipe shows the need for it.

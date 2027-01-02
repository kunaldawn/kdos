## About
LLVM's linker. The browsers, both WebKitGTK ports, [wine](#port-wine), [qemu](#port-qemu) and
[limine](#port-limine) ask for it. binutils' `ld` stays the default.

## Notes
- `LLVM_TARGETS_TO_BUILD` has no effect here: the installed llvm's CMake files set it. Change it in the
  [llvm](#port-llvm) recipe.
- Upstream's install leaves out the manual page, so `build.sh` copies it.

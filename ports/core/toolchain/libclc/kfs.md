## Notes

Upstream's install writes one directory per triple and no `libclc.pc`, so the build adds the
pkg-config file and the `spirv-mesa3d-.spv` and `spirv64-mesa3d-.spv` links Mesa's rusticl reads
from its libexecdir; Mesa stops at setup without both.

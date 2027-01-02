## Notes
The library has no scalar path, so on x86-64 it needs SSSE3; `ENABLE_DISTRIBUTION` fixes that floor
instead of probing the build machine, which would bake in AVX2 or AVX-512.

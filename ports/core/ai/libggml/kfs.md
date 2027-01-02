## Notes

`GGML_NATIVE` stays off, or the library is tuned to the build machine and dies with SIGILL
elsewhere. `GGML_CPU_ALL_VARIANTS` builds one CPU backend per microarchitecture under
`/usr/lib/ggml` and needs `GGML_BACKEND_DL`, which needs shared libraries; a program that finds no
module there has no CPU backend.

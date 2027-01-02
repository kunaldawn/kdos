## Notes

Each makefile adds `-Werror` before the environment's `CFLAGS`, so `-Wno-error` there keeps a
warning a newer compiler adds from failing the build.

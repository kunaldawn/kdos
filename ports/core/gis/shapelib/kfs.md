## Notes

Do not pass `CMAKE_INSTALL_LIBDIR`: the project declares it a `PATH` entry, so a relative value is
taken against the build directory.

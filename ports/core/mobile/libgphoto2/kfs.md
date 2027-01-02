## Notes
A `--with-<lib>` value other than `no` or `auto` is read as an install prefix and links a library
name that does not exist, so the library checks stay on `auto` and the build fails when `config.h`
lacks one of them.

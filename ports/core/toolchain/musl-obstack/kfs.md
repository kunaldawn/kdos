## About
The `obstack` functions, a memory pool that grows like a stack. glibc has them and musl does not.
[elfutils](#port-elfutils) and [dwarves](#port-dwarves) use the library.

## Notes
The source is a tag archive with no `configure`, so `build.sh` runs `./bootstrap.sh` first.

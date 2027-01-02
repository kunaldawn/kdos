## About

clinfo lists the OpenCL platforms and devices of the machine. System Information
([kinfocenter](#port-kinfocenter)) runs it for its OpenCL page, which is empty without it.

## Notes

`kpkg` copies only the licence files whose names begin with `LICENSE`. This one refers to
`legalcode.txt`, so `build.sh` installs that as well. It also names `MANDIR`, because upstream's default,
`/usr/man`, is not where `man` looks.

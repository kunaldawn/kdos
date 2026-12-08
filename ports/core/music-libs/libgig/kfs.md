## About

A sampler is an instrument that plays recorded sounds, and a sample library is the file that holds
those recordings. libgig reads and writes the sample-library formats of hardware and software
samplers: Gigasampler (`.gig`), DLS, SoundFont 2 and KORG. Its companion `libakai` handles Akai
sampler disks. The port also installs the `gigextract`, `gigdump`, `dlsdump`, `sf2dump`,
`korgdump`, `akaidump` and related tools. LMMS loads Gigasampler instruments through it.

## Flags

- `pkglibdir=/usr/lib` — Install `libgig` and `libakai` in `/usr/lib` rather than the automake
  default `/usr/lib/libgig`. That directory is not on the library path of musl, the C library
  KDOS uses, so every consumer would link and then fail to load them. The setting is passed to
  both `make` calls, so the build and the install agree.

## Patches

- `pc-libdir.patch` — sets `libdir=@libdir@` instead of `@libdir@/libgig` in `gig.pc.in` and `akai.pc.in`, the templates of the pkg-config files that tell other builds where the libraries are. As a result `gig.pc` and `akai.pc` point consumers at `/usr/lib`, where `pkglibdir=/usr/lib` installs the libraries, rather than at `/usr/lib/libgig`, which this build does not create.

## Notes

The configure script stops unless it finds libsndfile or libaudiofile. The tools `gigextract`,
`sf2extract`, `akaiextract` and `wav2gig` read and write audio files with one of them. Configure
searches for libaudiofile only when libsndfile is missing, so the [audiofile](#port-audiofile)
port is not a dependency.

Configure also stops without `uuid_generate()`, which gives a new DLS or gig file its DLSID. That
function comes from util-linux's libuuid.

At the end, `build.sh` checks that both libraries were installed in `/usr/lib` and that `gig.pc`
says `libdir=/usr/lib`.

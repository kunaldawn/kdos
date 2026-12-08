## About

Wine runs Windows programs on Linux. It does so by providing the Windows API itself, not by
emulating a machine. The port is a WoW64 build: one 64-bit loader runs both 64-bit and 32-bit
Windows programs, and no 32-bit Linux library is needed.

[wine-mono](#port-wine-mono) and [wine-gecko](#port-wine-gecko), Wine's .NET runtime and HTML
engine, are in `depends`. They install under `/usr/share/wine`, where Wine looks for them when it
sets up a prefix, the directory in which it keeps one Windows installation.

## Flags

- `CROSSCFLAGS="-O2 -pipe"` — Sets the compile flags for the Windows half of Wine, the DLLs in
  Windows' own PE file format. They replace upstream's default, `-g -O2`, so the DLLs carry no
  debug information.
- `--enable-archs=x86_64,i386` — Builds the PE side for both architectures in one tree. This is
  the WoW64 layout: the Unix side is 64-bit only, and the i386 DLLs run under it.
- `--with-mingw=clang` — Compiles the PE side with [clang](#port-clang) in its MSVC-compatible
  mode, linked by [lld](#port-lld). Wine carries its own C runtime, so no MinGW toolchain or
  headers are involved. Without the value, configure (the script that prepares the build)
  searches for a `*-w64-mingw32-gcc` first.
- `--disable-tests` — Skips building the regression tests.
- `--with-wayland` — This switch and every `--with-` after it name libraries that Wine uses
  whenever it finds them. Naming one turns a missing library into a configure error (`This is an
  error since --with-… was requested`) instead of a notice. Between them they are: both
  display drivers (`--with-wayland` and `--with-x` with its X extensions); OpenGL, Vulkan and
  OpenCL; ALSA and PulseAudio sound; CUPS printing; D-Bus and udev device hot-plugging; libusb;
  SDL game controllers; V4L2 cameras; gPhoto digital cameras; SANE scanners; libpcap; PC/SC smart
  cards; GnuTLS for Schannel; Kerberos and GSSAPI; GStreamer and FFmpeg codecs; fontconfig and
  FreeType; and inotify, libunwind and pthreads.
- `--without-hwloc` — Stops Wine using hwloc for the CPU and cache topology. Upstream's help text
  says that path is FreeBSD's. On Linux Wine reads the topology from sysfs.
- `--without-oss` — Builds no OSS sound driver. OSS is not on this system.
- `--without-capi` — Builds no CAPI, the ISDN interface.
- `--without-coreaudio` — Builds no CoreAudio driver, which is macOS's.
- `--without-netapi` — Stops Wine using Samba's NetAPI library.

## Patches

- `rpath-origin.patch` — Adds a check to `configure.ac`, and the same check generated into `configure`, that the compiler accepts `-Wl,-rpath,$ORIGIN`; when it does, the patch adds that run path to `UNIXLDFLAGS`, the link flags of Wine's Unix libraries. A run path is a directory recorded in a library that tells the loader where to search for the libraries it needs, and `$ORIGIN` stands for the library's own directory. Wine's Unix libraries, under `/usr/lib/wine/x86_64-unix`, name each other in `DT_NEEDED` by bare file name. musl's loader matches an already-loaded library only when it was found by a search, not by the path Wine `dlopen`s it with, so without an `$ORIGIN` run path every one of them fails to load.

## Notes

Wine sets up a prefix with the one [wine-mono](#port-wine-mono) version named by `MONO_VERSION`
in `dlls/appwiz.cpl/addons.c`, and that port's `series` holds it there. A bump of Wine reads
that line and moves wine-mono to match.

Both display drivers are built. Wine tries x11 before wayland and the session always sets
`DISPLAY`, so `winex11` under Xwayland is the default. A Vulkan surface there needs the
[vulkan-loader](#port-vulkan-loader)'s xcb and xlib platforms. There are two ways to choose
`winewayland` instead:

- per prefix, with `Graphics=wayland` under `HKCU\Software\Wine\Drivers`;
- for one run, by starting `wine` with `DISPLAY` unset.

`build.sh` links `wine64` to `wine`, for scripts that call `wine64`; in WoW64 the one loader is
both. Only the English manual pages are kept: the `*.UTF-8` directories under
`/usr/share/man` are removed.

`build.sh` writes two desktop entries. The program loader's entry has `NoDisplay=true`, which
keeps it out of the menu, and only opens a Windows program from the file manager. `winecfg` is
the one menu row: a prefix is made on first use, and every other Windows program is reached
through the file it opens or `wine <program>`. The window class of `winecfg` is its executable
name, `winecfg.exe`.

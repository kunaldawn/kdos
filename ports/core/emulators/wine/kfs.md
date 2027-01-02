## About
Wine runs Windows programs by providing the Windows API. One 64-bit loader runs 64-bit and 32-bit
programs, without any 32-bit Linux library. [wine-mono](#port-wine-mono) is its .NET runtime and
[wine-gecko](#port-wine-gecko) its HTML engine.

## Flags
- `CROSSCFLAGS="-O2 -pipe"` — Build the Windows DLLs without the default `-g`.
- `--enable-archs=x86_64,i386` — Build the DLLs for both kinds of program.
- `--with-mingw=clang` — Compile the DLLs with [clang](#port-clang). By default configure looks for
  a MinGW compiler first.
- `--with-wayland` — This and every other `--with-` stop the build when the library is missing.
- `--without-hwloc`, `--without-oss`, `--without-capi`, `--without-coreaudio`, `--without-netapi` —
  Parts for other systems, or whose library Wine does not need here.

## Patches
- `rpath-origin.patch` — Gives Wine's Unix libraries a run path of `$ORIGIN`. They name each other
  by file name only, and musl then finds none of them.

## Notes
On a bump, read `MONO_VERSION` and `GECKO_VERSION` in `dlls/appwiz.cpl/addons.c`. Move wine-mono's
`version` and `series`, and wine-gecko, to match.

Wine tries X11 before Wayland, so it runs under Xwayland. For Wayland, start it with `DISPLAY`
unset, or set `Graphics=wayland` under `HKCU\Software\Wine\Drivers`.

Vulkan there needs [vulkan-loader](#port-vulkan-loader)'s xcb and xlib platforms.

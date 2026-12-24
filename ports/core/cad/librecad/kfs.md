## About
[LibreCAD]{.idx} is a 2D CAD program for drafting. You use it to draw plans, technical drawings
and parts with lines, arcs, dimensions, hatches and blocks on layers. It saves natively as DXF and
can import DWG.

It is a Qt 5 application. The port also installs `ttf2lff`, the tool that converts a TrueType
face into LibreCAD's own LFF stroke-font format.

## Patches
- `no-execinfo.patch` — makes the crash handler in `librecad/src/lib/debug/lc_crashhandler.cpp` build without `<execinfo.h>`, the header that declares the functions a program uses to print its own call stack. With the patch the header is included only when `__has_include` finds it, and the `backtrace()` and `backtrace_symbols_fd()` calls are compiled only then; otherwise the handler records zero frames and writes `(no frames captured)` in place of a backtrace. musl, the C library KDOS uses, has no `<execinfo.h>` and the tree carries no library that provides one, so on KDOS a crash report carries the signal but no stack.

## Notes
Upstream's `install()` rules put the plugins in `bin/resources/plugins`, beside the executable,
and install none of the support data. `build.sh` does two things about that:

- it moves the plugins to `/usr/lib/librecad/plugins`;
- it copies the fonts, hatch patterns and part library from `librecad/support/` to
  `/usr/share/librecad`.

Both are directories LibreCAD searches relative to its executable (`../lib/librecad/plugins` and
`../share/librecad/<kind>`, in `RS_System::getDirectoryList`), so nothing is left under `/usr/bin`
but the two programs.

The CMake build installs no manual page, icon or AppStream file. `build.sh` installs those three
from the source by hand, and it writes the desktop entry, the file that puts LibreCAD in the
application menu.

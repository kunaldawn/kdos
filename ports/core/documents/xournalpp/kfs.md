## About
[Xournal++]{.idx} is a notebook you write in by hand, with a graphics tablet's pen, a touchscreen or
a mouse. It also writes over a PDF: open one, mark it up, and export the result as a new PDF. It
draws shapes and LaTeX formulas, records sound beside the notes, and searches a PDF's text. Its
plug-ins are written in [Lua](#port-lua).

## Flags
- `-Wl,-z,stack-size=2097152` — Gives every thread 2 MiB of stack. musl, the tree's C library,
  gives a thread 128 KiB unless the program's header asks for more, and the background threads
  that draw pages run [poppler](#port-poppler) and [cairo](#port-cairo) deep enough to use it up.
- `-D ENABLE_CPPTRACE=OFF` — Leaves out cpptrace, which writes a stack trace into the crash log. It is
  not a port, and the build would download it.
- `-D ENABLE_QPDF=ON` — Exports through [qpdf](#port-qpdf), which keeps the original PDF's text and
  links under the notes.
- `-D CMAKE_DISABLE_FIND_PACKAGE_X11=ON` — Links no X11 library. The one use is a workaround for the
  X11 backend of GTK, and the desktop is Wayland.
- `-D MAN_COMPRESS=OFF` — Installs the manual pages as plain files.

## Notes
- **LaTeX formulas need a TeX system.** The formula dialog runs `pdflatex`, which
  [texlive](#port-texlive) carries. Everything else works without it.

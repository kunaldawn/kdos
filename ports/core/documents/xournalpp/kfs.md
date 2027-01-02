## About
[Xournal++]{.idx} is a notebook for handwriting with a pen or touchscreen, and it writes over PDFs.

## Flags
- `-Wl,-z,stack-size=2097152` — musl gives a thread 128 KiB of stack, and the threads that draw pages
  with [poppler](#port-poppler) need more.
- `-D ENABLE_CPPTRACE=OFF` — cpptrace is not a port, and the build would download it.
- `-D CMAKE_DISABLE_FIND_PACKAGE_X11=ON` — leaves out a workaround for X11.

## Notes
The formula dialog runs `pdflatex`, so it needs [texlive](#port-texlive), which is not in
`depends`. The rest works without it.

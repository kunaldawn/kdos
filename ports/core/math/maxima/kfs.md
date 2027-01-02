## About
Maxima is a computer algebra system: it works with formulas, not only numbers. It is written in Lisp and
runs on [ecl](#port-ecl). [wxmaxima](#port-wxmaxima) is its window, and [cantor](#port-cantor) can use it.

## Flags
- `--enable-ecl`, `--with-default-lisp=ecl` — Uses ECL, whatever other Lisp is installed.
- `--infodir=/usr/share/maxima/$version/info` — Maxima reads its manual when it runs, and KDOS does not install
  `/usr/share/info` by default.

## Notes
- **The add-on packages are compiled here.** Maxima would otherwise compile each one, such as `draw`, at
  its first use, which needs C headers that KDOS does not install by default.
  `packaged-share-binaries.patch` makes it use ours. Add a new Lisp package to the loop in `build.sh`.
- **`compile(f)` makes bytecode without those headers**, and faster code with the
  [build-tools group](../../../../docs/kdos/03-architecture/packaging.md#groups).
- **Keep [gnuplot](#port-gnuplot) and [tk](#port-tk) in `runtime`.** Maxima starts them by name, for plots and
  for `xmaxima`.
- **Xmaxima has no menu entry**, or a search for "maxima" would find it before wxMaxima.

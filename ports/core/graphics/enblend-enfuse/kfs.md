## About

[Enblend]{.idx} joins overlapping photographs without a visible seam, and [Enfuse]{.idx} merges
differently exposed or focused shots of one scene. [hugin](#port-hugin) runs both to finish a
panorama, and [digikam](#port-digikam) runs Enfuse.

## Flags

- `--enable-openmp` — Uses every processor core.

## Notes

- **`latex=no` is needed for `configure`.** It stops with "Unable to find a LaTeX application"
  otherwise, though no manual is asked for.
- **`HELP2MAN=:` keeps the manual pages in the archive.** They would otherwise be made by running the
  programs.
- **Build only `src`.** The rest is the LaTeX manual.
- **The CMake build does not work.** The archive lacks two `CMakeLists.txt` files.

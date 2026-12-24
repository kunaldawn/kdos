## About

Matplotlib is a Python library that draws 2D plots. This port builds the Agg raster backend,
which produces images made of pixels, and the PDF, PS and SVG writers. The interactive GUI
backends need toolkit bindings that this port does not depend on.

## Notes

The recipe carries the line `runtime = fonttools`. A `runtime =` line names ports that the
package loads by name when it runs, in a way that none of its installed files shows.

Saving a figure as PDF or PostScript embeds subset fonts through
`matplotlib/backends/_backend_pdf_ps.py`, which imports `fontTools`. The import is in a submodule
that the [run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs)
record, written when a package is installed, does not read. [fonttools](#port-fonttools) is also
a build-only port. So without the word `fonttools` on that line, a prebuilt install would leave
fonttools out, and `savefig` to a `.pdf` or `.ps` would fail while PNG works.

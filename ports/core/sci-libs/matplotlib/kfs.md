## About
Matplotlib is a Python library for 2D plots. It writes pictures, PDF, PostScript and SVG. It has no
window of its own, because no toolkit is in `depends`.

## Notes
Keep `runtime = fonttools`. Saving a PDF or PostScript file imports it from a submodule that the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record does not
read. Without the line a prebuilt install saves only PNG.

Keep `system-freetype`, `system-libraqm` and `system-qhull`. Each default downloads a copy, and the
build has no network.

## About

OCRmyPDF makes a scanned PDF searchable. A scan is only a picture of each page, so you cannot
search or copy its words. OCRmyPDF recognises the text (optical character recognition, or OCR),
adds it as an invisible, searchable text layer, and leaves the scanned images as they are.

It is a Python program that drives other tools:

- [tesseract](#port-tesseract) reads the page;
- [pypdfium2](#port-python3-pypdfium2) rasterises it by default, which means turning the page
  into a grid of pixels;
- fpdf2 writes the text layer;
- [ghostscript](#port-ghostscript) produces PDF/A output, the form of PDF meant for long-term
  archiving.

## Notes

**The font is rebuilt from source.** The text layer is set in Occulta, a glyphless font: one
whose characters draw nothing. Upstream ships it prebuilt as `src/ocrmypdf/data/Occulta.ttf`.
`build.sh` deletes that file and regenerates it from upstream's own
`scripts/generate_glyphless_font.py` with [fonttools](#port-fonttools), so the installed font is
built from source like every other payload
([What is built from source](../../../../docs/kdos/05-developer/writing-ports.md#what-is-built-from-source)).

The script stamps the font's creation and modification dates with `time.time()`, the current
time, which would differ on every build. The inline Python in `build.sh` replaces `time.time`
with `SOURCE_DATE_EPOCH`, the fixed timestamp of the build, before calling the script, so two
builds write the same bytes
([Reproducible packages](../../../../docs/kdos/03-architecture/packaging.md#reproducible-packages)).
`test -s` stops the build if the script wrote nothing.

**The Python modules come from two places.** The modules that only OCRmyPDF uses come from the
vendor bundle, `ocrmypdf-vendor-<version>.tar.xz`, an archive of dependencies kept beside the
main source. `ports/fetch` fills it with the source distributions of the recipe's `pypackages`
list (`pydantic`, `annotated-types`, `typing-inspection`, `fpdf2`, `img2pdf` and `pdfminer.six`)
and the build backends pip needs to build them. Everything else OCRmyPDF imports is a port in
`depends`.

`pip3 install --no-deps --no-index` installs exactly the six named distributions and OCRmyPDF
itself, resolving nothing. The two options tell pip not to work out dependencies and not to
consult the online package index. A distribution missing from the bundle therefore fails the
build, and a dependency missing from `depends` is not noticed until the program imports it. See
[The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

**`pydantic` is pinned.** It has a fixed version in `pypackages` because its compiled half is the
separate [python3-pydantic-core](#port-python3-pydantic-core) port, held with `series` at the one
version that pydantic release requires. If you bump the pin here, move that port with it.

**`runtime = fonttools` names fonttools as a run-time need.** The default renderer, fpdf2, builds
the text layer with the `fpdf` module this package carries, which imports `fontTools` on its
first import. The import is in a submodule the
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs)
record does not read, and [fonttools](#port-fonttools) is a build-only port. Without the word
`fonttools` on the recipe's `runtime` line, a prebuilt install would leave it out and every OCR
run would stop with `No module named 'fontTools'`.

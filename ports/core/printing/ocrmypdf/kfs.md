## About

OCRmyPDF makes a scanned PDF searchable. [tesseract](#port-tesseract) reads the pages, and the text goes
in as a layer that you do not see.

## Notes

- That layer's font, Occulta, is a prebuilt file in the source. `build.sh` deletes it and makes it
  again with upstream's script, its clock fixed to `SOURCE_DATE_EPOCH`. The widths come from Python's
  `unicodedata`, so a python3 bump can change the font.
- pip installs the distributions in `pypackages` and resolves nothing. One that the bundle lacks stops
  the build. One missing from `depends` shows only when the program runs; see
  [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).
- `pydantic` is pinned to the release that [python3-pydantic-core](#port-python3-pydantic-core) fits.
  Move the two together.
- `runtime = fonttools` must stay. Nothing else records that need, and without it every run from a
  prebuilt package stops with `No module named 'fontTools'`.

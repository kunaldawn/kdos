## About
ConvertLIT's `clit` unpacks Microsoft Reader `.lit` e-books into HTML and an `.opf` file.
[ebook-tools](#port-ebook-tools)' `lit2epub` runs it.

## Flags
- `-funsigned-char` — upstream compiles the program so.
- `-Ilzx` — for `litsections.c` alone. `lzx/` and `newlzx/` each have an `lzx.h`, and only the first
  declares what that file calls.
- `-include string.h` — the source calls functions without including their headers, which GCC refuses.
- `-ltommath` — links the [libtommath](#port-libtommath) port.

## Patches
- `bounds.patch` — corrects two writes one element past the end of an array.

## Notes
`build.sh` compiles the files by hand. Upstream's makefiles set their own flags and need a
`libtommath-0.30` directory that the archive does not have.

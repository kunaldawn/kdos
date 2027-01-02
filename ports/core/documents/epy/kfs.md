## About
epy is an e-book reader for the terminal: EPUB, MOBI, AZW3 and FictionBook. Its desktop entry is hidden
from the menu and lets the file manager open a book with it.

## Patches
- `python313-imghdr.patch` — recognises a cover's image format by its first bytes, because Python has no `imghdr` module from 3.13 on.

## Notes
The vendor bundle holds only `poetry-core`, the build backend. pip takes it from there in an isolated
build, so this recipe does not pass `--no-build-isolation`.

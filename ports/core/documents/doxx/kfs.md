## About
doxx shows a Word `.docx` file in the terminal and exports it as Markdown, text, JSON or CSV. Its
desktop entry is hidden from the menu. It is there so that the file manager can open a `.docx` with it.

## Notes
The `readelf` line fails the build when the program does not link the system's `libzstd`, which means
that a crate has compiled its own copy.

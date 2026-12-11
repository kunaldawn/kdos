## About
[unifdef]{.idx} removes C preprocessor conditionals from a file. These are the `#if`/`#ifdef`
blocks that include or leave out a stretch of C source depending on whether a symbol is defined.
You tell unifdef which symbols are defined or undefined, and it keeps or drops each block
accordingly. It leaves the rest of the file as it was.

KDOS carries it for [webkitgtk](#port-webkitgtk) and [webkitgtk6](#port-webkitgtk6), which name
it in `depends`.

## Notes
unifdef's makefile installs under `${HOME}`, your home directory, unless told otherwise. The
`prefix=/usr` on the install line is what puts `unifdef` and the `unifdefall` script in
`/usr/bin` and their manual pages in `/usr/share/man/man1`.

The patch is upstream's own (its `Patch-Source:` line names the pull request). It renames a
variable called `constexpr`. That word is a keyword in C23, GCC's default dialect of C, and a
keyword cannot be used as a variable name. The makefile compiles with the tree's `CFLAGS`, whose
`-std=gnu11` selects an older dialect that does not make it a keyword. The patch therefore
matters to any compile of `unifdef.c` that does not carry those flags; see
[The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags).

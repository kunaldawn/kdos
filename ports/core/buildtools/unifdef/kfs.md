## About
[unifdef]{.idx} removes chosen `#if` and `#ifdef` blocks from C source. [webkitgtk](#port-webkitgtk)
and [webkitgtk6](#port-webkitgtk6) need it to build.

## Notes
The makefile installs under `$HOME` unless `prefix=/usr` is on the install line.

The patch renames a variable called `constexpr`, a keyword in C23. The tree's `-std=gnu11` hides
that error, and a compile without the tree's `CFLAGS` stops.

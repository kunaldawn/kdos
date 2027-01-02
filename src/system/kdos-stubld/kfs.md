## About
A program built for [glibc]{.idx} asks for `/lib64/ld-linux-x86-64.so.2`. This package puts a file
there that says why the program cannot start here and that a box can run it, and exits 127.

## Flags
- `-nostdlib` — A C library's start code would read the other program's headers.
- `-no-pie` — Leaves out the dynamic section. musl's loader then refuses the file, as it must, when a glibc library asks for it.
- `-Wl,-Ttext-segment=0x200000000000` — An address clear of the program, the heap and the stack.
- `-fno-stack-protector` — The protector reads thread storage that nobody has set up.
- `-fno-tree-loop-distribute-patterns` — Stops GCC turning a loop into a call to `memcpy`, which is not there.

## Notes
The path it prints comes from whoever made the program. Control characters, broken UTF-8 and
text-reordering characters must be printed as `\xNN`.

An installer that looks for this file to recognise glibc is misled. A 32-bit program never reaches it.

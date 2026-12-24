## About

patchelf edits an ELF file in place. ELF is the format of Linux executables and shared libraries.
The tool can change:

- the dynamic loader a program asks for (`--set-interpreter`);
- its run path, the list of directories stored in the file where the loader looks for libraries
  (`--set-rpath`, `--remove-rpath`);
- its `DT_NEEDED` list, the shared libraries the file asks for (`--add-needed`,
  `--replace-needed`);
- a library's soname, the name a shared library records for itself.

With it, a binary linked against another system's loader can be pointed at this one,
`/lib/ld-musl-x86_64.so.1`, and at libraries outside the default search path.

It is built in `30_foundation`. No recipe runs it and no port names it in `depends`.

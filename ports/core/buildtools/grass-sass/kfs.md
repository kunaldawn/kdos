## About
grass compiles Sass, the language with variables and nested rules that many programs write their
style sheets in, to the CSS a toolkit reads. The port installs one program, `/usr/bin/grass`. It
exists for [Fractal](#port-fractal), whose build accepts `sass` or `grass` and nothing else.

The port is named `grass-sass` because GRASS, the geographic information system, is the box app
`app.grass`. Under one name the two would read as the same software in Discover and in
`kdos search`, and the catalogue check refuses a box app that carries a port's name.

## Flags
- `-p grass` — Builds the command-line program alone. The source is a Cargo workspace whose other
  members are the compiler library and its macros, which the program pulls in itself.

## Notes
The build needs no network: `grass-sass-vendor-<version>.tar.xz` is a vendor bundle, an archive of
every Rust library the program depends on. See [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

[sassc](#port-sassc), the tree's other Sass compiler, is written in C++ and reads the older form of
the language. Fractal's style sheets use modules (`@use`), which sassc does not have.

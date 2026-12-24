## About
[just]{.idx} is a command runner. A project keeps a file named `justfile` that lists recipes.
Each recipe is a short sequence of shell commands that can take arguments, and `just <recipe>`
runs one.

It is a Rust program built from the crates, Rust's name for libraries, in its vendor bundle; see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).

## Notes
The source holds no manual page, and the build compiles the scripts under `completions/` into the
binary. `build.sh` runs the binary it has just built, as `just --man` and
`just --completions <shell>`, and installs what each prints: the manual page and the bash, zsh
and fish completions. They therefore always describe the program in the package.

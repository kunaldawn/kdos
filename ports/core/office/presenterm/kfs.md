## About
presenterm presents a Markdown file as slides in the terminal, with syntax-highlighted code and
pictures.

It is written in Rust and built from its
[Rust vendor bundle](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).
It highlights code with the syntax and theme sets the [bat](#port-bat) port compiles. The
package adds a desktop entry, "Slides", which opens a file in a terminal. The entry is
`NoDisplay=true`: presenterm given no file exits at once, so Start does not list it.

## Notes
presenterm embeds bat's serialized syntax and theme sets, `bat/syntaxes.bin` and
`bat/themes.bin`, with `include_bytes!`, the Rust macro that copies a file's bytes into the
program at compile time. Upstream ships the two files prebuilt from a bat checkout. Before cargo
runs, `build.sh` copies the sets the `bat` port built from source, and its acknowledgements, from
`/usr/share/bat/assets` over those files. That is why `bat` is in `depends`.

The sets are bincode dumps of the types of syntect, the highlighting library both programs use,
and they carry no version tag. Sets written by a `bat` that links another syntect major version
abort presenterm at the first code block. A bump of either port therefore has to keep both
`Cargo.lock` files on the same syntect. See
[A bundle no tool writes](../../../../docs/kdos/05-developer/writing-ports.md#a-bundle-no-tool-writes).
presenterm's own stock themes still come from the dump inside the vendored syntect crate; see
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#presenterms-seven-stock-syntax-themes-are-not-compiled-here).

After the build, `build.sh` runs `readelf` to read the list of shared libraries the binary asks
for. The check stops the build unless the binary needs `libonig.so.5`. syntect's `regex-onig`
feature links [oniguruma](#port-oniguruma), a regular-expression library, and the check catches a
build that compiled the crate's bundled copy instead.

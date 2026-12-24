## About
ttyper is touch-typing practice in the terminal. It shows a run of words and times you as you type
it. At the end it reports:

- your speed in raw and accuracy-adjusted words per minute;
- your accuracy and your worst keys;
- a chart of your speed across the test.

It then offers a new test made of the words you missed.

The port installs the program and a desktop entry, a file that lists it in the application menu.
The entry opens ttyper in a terminal as *Typing Practice*.

## Notes
ttyper is built from a
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle),
`ttyper-vendor-<version>.tar.xz`, an archive of the Rust crates it depends on. `ports/fetch` makes
it with `cargo vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The build is the [rust build shape](../../../../docs/kdos/05-developer/writing-ports.md#rust) with
nothing added.

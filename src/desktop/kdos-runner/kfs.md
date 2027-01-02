## About

`kdos-runner` puts KDOS in KRunner: the command palette, the offline library and the local language
model. What you can type is in
[The Plasma shell](../../../docs/kdos/04-programs/plasma-shell.md#krunner-and-the-kdos-runner). It is a
C program on D-Bus that links [basu](#port-basu) and SQLite, and nothing from Qt.

## Notes

- **Do not rename the runners `kdos` and `kdos-library`.** `kdos menu`, `krunnerrc`, the `lib` row and
  the tests name them.
- **The palette ranks above every other source**, so a row that answers too easily takes Enter from
  the right one. That is why a pack answers only after `install`, and `install kdos` gives no row on
  the live medium.
- **KRunner shows eight rows and keeps no order among equals.** Give each value of a verb its own
  relevance.
- **Never forget rows at Teardown.** On Wayland it can arrive before the Run, and the click is lost.
- **Never block the loop.** One process answers every keystroke. The book index is built in a child,
  and the library answers after 250 ms with what it has.
- **Answer an `ask` within 20 seconds.** KRunner gives up at 25.
- **Name a model in every request to `llama-server`.** It refuses one without.

## About

qpwgraph draws PipeWire's graph: every node a box, every port a socket and every link a wire,
for audio, video and MIDI alike. Dragging a wire connects a program to a device or to another
program, and a patchbay saves a set of links to restore, or to enforce, later. It is a Qt 6
program that speaks PipeWire's own protocol, and it is in the `multimedia` group.

## Flags

- `-D CONFIG_QT6=ON` — Qt 6, upstream's default, named.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6=ON` — upstream looks for Qt 6 quietly and falls back to
  Qt 5 when it is missing; required, a missing Qt 6 stops the configure instead.
- `-D CONFIG_ALSA_MIDI=ON` — shows ALSA's MIDI sequencer ports beside PipeWire's.
- `-D CONFIG_SYSTEM_TRAY=ON` — the tray icon, which keeps the program running with its window
  closed.
- `-D CONFIG_XUNIQUE=ON` — a second start raises the running window instead of opening another.

## Notes

The build asks `git describe` for its version and uses the project's own when there is no
repository, as in the chroot. The box catalogue carries no qpwgraph row, so `qpwgraph` names this
one program.

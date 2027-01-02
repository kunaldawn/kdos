## About
Kajongg is Mah Jongg for four players, not the solitaire, with computer players and network games. It is
Python on PyQt6, and nothing is compiled.

## Notes
configure checks only Twisted and [libkmahjongg](#port-libkmahjongg). Keep the run-time needs in
`depends`: [python3-qtpy](#port-python3-qtpy), [python3-pyqt6](#port-python3-pyqt6), and
[vorbis-tools](#port-vorbis-tools) and [sox](#port-sox) for the voices.

A table that other machines join listens on TCP 8303, which
[the firewall](../../../../docs/kdos/03-architecture/security-model.md#the-firewall) blocks.

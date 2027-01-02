## About
[ardopcf]{.idx} is a sound-card modem for ARDOP, which sends data over short-wave radio.
[Pat](#port-pat) uses it for Winlink email.

## Notes
- **`series = 1` stays.** The tag `2.0.3.2.1` is older than 1.0.4, but the version checker would offer it
  as the newest; see [Filtering](../../../../docs/kdos/05-developer/writing-ports.md#filtering).
- **Flags go on the `make` line**, because the makefile assigns its own. Keep `-MMD`: it writes the
  dependency files that the makefile includes.

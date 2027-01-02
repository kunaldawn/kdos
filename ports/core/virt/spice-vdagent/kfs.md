## About

[spice-vdagent]{.idx} shares the clipboard and the pointer between a QEMU guest and its SPICE
viewer.

## Notes

- configure looks only for `libsystemd`. The two `LIBSYSTEMD_LOGIN_` variables give it
  [elogind](#port-elogind) instead.
- `--with-init-script=none` leaves the start to KDOS's `58_spice-vdagentd`, which must load `uinput`
  first.
- The agent is an X11 program, so a copy made in a Wayland window does not reach the host; see
  [Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#a-copy-in-a-spice-guest-reaches-the-host-only-from-an-x11-window).

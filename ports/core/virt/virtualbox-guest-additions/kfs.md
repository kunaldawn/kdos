## About

[virtualbox-guest-additions]{.idx} connects a VirtualBox guest to its host: clock, shared folders,
clipboard and display size. Its drivers are the kernel's own. It has not been run in a VirtualBox
guest.

## Flags

- `--only-additions`, `VBOX_ONLY_ADDITIONS=1` — not the host program.
- `--disable-kmods` — no kernel modules.
- `--with-kbuild=/usr/share/kBuild` — use [kbuild](#port-kbuild); the source's own `kmk` is a glibc
  program.
- `--nofatal` — go on without `makeself`, which only upstream's installer needs.
- `VBOX_WITH_PAM=` — no login with credentials that the host passes.
- `VBOX_WITH_ADDITIONS_SHIPPING_AUDIO_TEST=` — otherwise needs ALSA.
- `TOOL_YASM_AS=yasm` — the one in `PATH`.
- `VBOX_PATH_DOCBOOK_DTD=/usr/share/xml/docbook/xml-dtd-4.5` — the default is Debian's path.
- `VBoxService_INCS.linux=/usr/include/utmps` — find the logged-in users; musl's own functions are
  stubs.

## Notes

- Unset `GNUMAKEFLAGS` before `kmk`; see [kbuild](#port-kbuild).
- The tree's compiler flags do not reach this build, so `build.sh` strips the debug information
  itself.
- `VBoxClient` and the guest control load Wayland and PAM with `dlopen()`. Nothing detects that, so
  keep `wayland` and `pam` in `runtime`.
- Without `60-vboxguest.rules`, only root can open `/dev/vboxuser`, and the clipboard does not work.

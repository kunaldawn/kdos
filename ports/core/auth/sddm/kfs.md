## About

SDDM is the login screen. Its greeter runs on `kwin_wayland`, as the `sddm` account. Its settings,
`kdos-dm` and that account are in `fs/`; the start of it is in
[Boot and init](../../../../docs/kdos/03-architecture/boot-and-init.md#the-display-manager).

## Flags

- `-D NO_SYSTEMD=ON`, `-D USE_ELOGIND=ON` — configure looks for `libelogind` only when both are on.
- `-D INSTALL_PAM_CONFIGURATION=OFF` — Upstream's PAM files would replace those `build.sh` writes.
- `-D UID_MIN=1000`, `-D UID_MAX=60000` — Without them configure needs `login.defs` in the build
  root.
- `-D CMAKE_CXX_STANDARD_LIBRARIES=-lutmps` — Write the login records through [utmps](#port-utmps);
  musl's functions do nothing.

## Notes

- **elogind.** A build that misses it succeeds with the wrong power commands, so `build.sh` checks
  the CMake cache.
- **`sddm-greeter` stack.** `pam_turnstile` is `required`: without a runtime directory the greeter
  is a black screen.
- **Real-time limit.** `30-sddm.conf` stands in for KWin's file capability, which kpkg's archive
  does not keep.
- **`pam_kwallet5`** comes after `system-login` in both phases. Earlier, it finds no runtime
  directory and asks for a password itself.
- **Autologin.** The stack refuses accounts below uid 1000 but `plasma-setup`. Without that
  exception, an OEM install never leaves the login screen.
- **Locked autologin.** `sddm-autologin.conf` reads `/etc/kdos/autologin-xdg`, which the installer
  makes. Keep it out of `/etc/xdg`, or every password login asks twice.
- **The `sddm` id stays 64.** `useradd -r` gives out ids from 999 down, so a higher one could be
  taken.
- All three patches are to be offered upstream. Alpine's are not needed.

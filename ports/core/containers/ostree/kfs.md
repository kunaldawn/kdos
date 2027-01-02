## About

OSTree stores whole file trees by content, as git stores source, and fetches only what changed.
[Flatpak](#port-flatpak), its one user here, keeps applications in it.

## Flags

- `--without-soup`, `--without-soup3` — Fetches with curl alone. `configure --help` is wrong:
  libsoup 3 is used whenever it is found.
- `--with-gpgme` — Checks the signatures Flathub's repositories carry.

## Notes

`build.sh` deletes the GRUB hook and boot helpers of an OSTree-deployed system.

`libostree-1.so` names `/usr/etc`, a deployment's pristine `/etc`, so it is on the allowlist in
`kdos-kpkg`'s `lint.c`.

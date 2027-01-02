## About
An interactive shell with suggestions from the history and completion of most commands. It is not on the
base image; `sudo kdos update install fish` adds it. See
[Changing a login shell](../../../../docs/kfs/16-wiki/users-and-groups.md#changing-a-login-shell).

## Flags
- `--target all sphinx-manpages` — Build the manual pages too, which every builtin's `--help` reads.
- `-DWITH_DOCS=OFF` — Leave out the HTML manual.
- `-DFISH_USE_SYSTEM_PCRE2=ON` — This is not enough on musl. `PCRE2_SYS_STATIC=0` in the environment is
  what makes the crate use [pcre2](#port-pcre2), and the `readelf` line checks it.
- `-DWITH_MESSAGE_LOCALIZATION=OFF` — Build no message catalogues.

## Notes
- Unpack the bundle in `.kdos-vendor`, not over the source. It would replace fish's own
  `.cargo/config.toml`, and the manual pages fail with `no such command: xtask`.
- `FISH_BUILD_DOCS=1` makes a missing Sphinx stop the build. Otherwise the package ships without manual
  pages.
- fish cannot read `/etc/profile`. `conf.d/kdos-profile.fish` runs it in `/bin/sh` and copies the
  variables, so a login fish has the same environment as a login bash.

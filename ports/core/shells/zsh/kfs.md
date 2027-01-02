## Notes

`/etc/zsh/zprofile` sources `/etc/profile` under `emulate sh`: zsh never reads it, and the
session's `PATH`, XDG directories and `/etc/profile.d` live there. `--enable-pcre` only asks, so
`config.modules` is checked after configure.

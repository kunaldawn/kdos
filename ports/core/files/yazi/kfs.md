## About

yazi is a file manager for the terminal that shows previews, pictures among them in
[Konsole](#port-konsole).

## Flags

- `VERGEN_GIT_SHA="$version"` — A tarball has no commit, and the build script wants one for the
  version string.
- `VERGEN_IDEMPOTENT=1` — Leave the build date out of the binary.
- `YAZI_GEN_COMPLETIONS=1` — Write the shell completions that `build.sh` installs.

## Notes

- **The `readelf` line** checks that yazi links the system's [oniguruma](#port-oniguruma). When the
  tree's `RUSTONIG_SYSTEM_LIBONIG` is lost, a private copy is compiled in without a message.
- **Previews come from other programs,** which are in `depends` for run time. A missing one gives a
  blank preview, not an error.

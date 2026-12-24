## About

libsass is the C/C++ implementation of the Sass stylesheet compiler. Sass is a language for
writing stylesheets, and a Sass compiler turns it into plain CSS. Upstream has deprecated libsass
in favour of Dart Sass.

KDOS builds it because [sassc](#port-sassc) links it. sassc is the Sass compiler that
[breeze-gtk](#port-breeze-gtk) and [kde-gtk-config](#port-kde-gtk-config) run at build time to
turn Breeze's SCSS into GTK 3 and GTK 4 stylesheets. Nothing on KDOS uses libsass at run time.

## Flags

- `--disable-tests` — Configure without the test runner. The runner needs the `sass-spec` and
  `sassc` source trees beside this one.

## Notes

The GitHub archive carries no `configure` script and no `VERSION` file, so `build.sh` runs
`autoreconf` to generate `configure`.

While Autoconf writes `configure`, it reads the version from `version.sh`. That script takes
`LIBSASS_VERSION` from the environment before it tries `git describe` and the `VERSION` file. An
archive has neither a git history nor that file, so without the variable the version would be
`[na]`, and `libsass.pc` and `libsass_version()` would report that.

`build.sh` passes the recipe's version in the variable. The result is the same as Alpine's
`fix-pkgconfig-version.patch`, without a patch.

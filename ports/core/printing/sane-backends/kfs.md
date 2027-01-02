## Notes

The GitLab tag archive has no `.tarball-version`, which build.sh writes; without it the version is
`UNKNOWN` and every backend fails to compile inside `SANE_VERSION_CODE`. udev gets the scanner
table as `20-sane.hwdb` and `65-libsane.rules` from `tools/sane-desc` in the udev+hwdb form: the
plain form names a `scanner` group this system does not have, which eudev resolves to gid 0.

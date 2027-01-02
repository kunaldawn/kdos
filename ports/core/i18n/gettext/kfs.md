## About
GNU gettext is the set of translation tools: `xgettext`, `msgfmt`, `autopoint` and others. KDOS ships no
translations, but very many builds run these tools. It also installs libtextstyle, which
[bison](#port-bison) needs. The run-time library is the [libintl](#port-libintl) port.

## Flags
- `--disable-nls` — installs no `libintl.h`; see
  [Gettext on musl](../../../../docs/kdos/05-developer/build-troubleshooting.md#gettext-on-musl).
- `--disable-java` — [openjdk](#port-openjdk) is built in a later phase.
- `--with-xz` — fixes the format of `autopoint`'s archive; configure would otherwise take what it finds.
- `--with-included-libxml` — the [libxml2](#port-libxml2) port needs doxygen, which needs bison, which
  needs gettext.
- `--with-libunistring-prefix=/usr` — links the [libunistring](#port-libunistring) port.

## Notes
`--disable-java` still installs `javaversion.class`, which the release carries compiled. `build.sh`
deletes it, because nothing here built it.

Keep [acl](#port-acl) and [attr](#port-attr) in `depends`. configure uses them when it finds them, so the
package would change with the build root.

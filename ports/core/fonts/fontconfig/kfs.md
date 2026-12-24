## About
fontconfig is how programs find fonts. A program asks it for something like "monospace, bold,
able to draw this character", and fontconfig answers with an ordered list of matching faces. (A
face is one style of a typeface, such as its bold or its italic.) To answer quickly, it indexes
every face under the font directories into a cache. The order of the answer follows the rules in
`/etc/fonts/conf.d`.

Almost every program that draws text asks fontconfig, cairo, Pango and Qt among them. The font
ports install their own rules beside upstream's, and the numbers in their file names fix the
order in which faces are preferred; see [noto-fonts](#port-noto-fonts) and
[nerd-fonts-symbols](#port-nerd-fonts-symbols).

## Flags
- `--with-cache-dir=/usr/lib/fontconfig/cache` — Keeps the system font cache under `/usr/lib`
  instead of upstream's default, `/var/cache/fontconfig`. The image and every pack exclude
  `var/cache`, so a cache there would never reach a booted machine, and the first program to start
  would rescan the whole font tree. `kpkg`, the KDOS package manager, rebuilds this cache with
  `fc-cache -s` whenever a package touches `/usr/share/fonts` or `/etc/fonts`; see
  [Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).
- `--with-default-fonts=/usr/share/fonts` — Sets the font directory that is compiled into the
  library, for use when the configuration cannot be read. It is the same as upstream's default on
  Linux, and every font port installs under it.
- `--disable-docbook` — Does not rebuild the documentation with `docbook2html`. The release
  tarball ships the manual pages already generated, and they are installed as they are.

## Notes
`fc-cache` is the fontconfig command that writes the font cache. `make install` with `DESTDIR` set
does not run `fc-cache`, so the package carries an empty `/usr/lib/fontconfig/cache/`. The cache
is written on the target by `kpkg`'s font index.

The cache the image ships is written once more by `70_image`, after every font directory's time
has been set to `SOURCE_DATE_EPOCH`. This matters because fontconfig records each directory's time
in the cache and discards an entry whose directory time differs. See
[Databases stamped into the image](../../../../docs/kdos/05-developer/build-system.md#databases-stamped-into-the-image).

fontconfig installs no font itself, which is why its font index also watches `/etc/fonts`. A
system whose fonts were all installed before fontconfig would otherwise have no cache.

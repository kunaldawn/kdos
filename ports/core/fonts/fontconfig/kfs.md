## About

fontconfig finds the font for a program that asks for one. Nearly every program that draws text uses
it. The font ports add their own rules in `/etc/fonts/conf.d`, where the number in the file name
decides which face is preferred.

## Flags

- `--with-cache-dir=/usr/lib/fontconfig/cache` — the image leaves `/var/cache` out, so a cache there would make the first program of every boot rescan all fonts.
- `--disable-docbook` — installs the manual pages that the release carries.

## Notes

- The package holds an empty cache directory. `kpkg` fills it whenever a package touches
  `/usr/share/fonts` or `/etc/fonts`; see
  [Shared indexes](../../../../docs/kdos/05-developer/writing-ports.md#shared-indexes).
- fontconfig discards a cache entry whose directory has another time. `70_image` therefore writes the
  cache again after it stamps the directories; see
  [Databases stamped into the image](../../../../docs/kdos/05-developer/build-system.md#databases-stamped-into-the-image).

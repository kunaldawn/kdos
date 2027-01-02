## About

kio-extras is a set of KIO workers and thumbnailers. Through it KDE programs open `smb:/`, `sftp:/`,
`mtp:/`, `afc:/` and `man:/`, list recent files and draw previews. It also builds four pages of System
Settings, among them Trash and Proxy.

## Flags

- `-D WITH_LIBPROXY=OFF` — leave automatic proxy detection out of the Proxy page; libproxy is not in
  `depends`.
- `-D CMAKE_DISABLE_FIND_PACKAGE_TIRPC=ON` — build no `nfs:/` worker; NFS shares are mounted with
  [nfs-utils](#port-nfs-utils).
- `-D CMAKE_DISABLE_FIND_PACKAGE_libappimage=ON` — no AppImage previews; the library is not a port.

## Notes

Upstream leaves out a worker or a preview, without an error, when its library is missing. The
`CMAKE_REQUIRE_FIND_PACKAGE` switches prevent that: add one for each library a new release starts to
use.

[djvulibre](#port-djvulibre) stays in `depends` although the configure does not look for it: the DjVu
previews run its `ddjvu`.

## About
GVfs lets GTK programs open `sftp://`, `smb://`, `mtp://` and `trash:///` places like local files, and
lists disks, phones and cameras in their file choosers. Its daemons start on demand over D-Bus.

## Flags
- `XML_CATALOG_FILES=/etc/xml/catalog` — Finds the manual pages' stylesheet in
  [docbook-xsl](#port-docbook-xsl) and not on the network.
- `--libexecdir=lib/gvfs` — Puts the daemons in `/usr/lib/gvfs`.
- `-Dsystemduserunitdir=no`, `-Dtmpfilesdir=no` — Left empty, either one stops configure for want of systemd.
- `-Dlogind=true` — Links [elogind](#port-elogind), to show only the drives of the session's own seat.
- `-Darchive=true` — Opens archives as folders; upstream has it off.
- `-Dfuse=true` — Shows every mount under `$XDG_RUNTIME_DIR/gvfs`, for programs without GIO.
- `-Dgoa=false`, `-Donedrive=false`, `-Dgcr=false`, `-Dwsdd=false` — Their libraries or daemon are not ports.

## Notes
The backends that are on are [samba](#port-samba), [libsoup3](#port-libsoup3), [openssh](#port-openssh),
[libmtp](#port-libmtp) and the rest in `depends`. A missing library stops configure.

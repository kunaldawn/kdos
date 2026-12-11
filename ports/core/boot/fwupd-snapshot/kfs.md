## About
fwupd-snapshot lets a machine list its firmware updates with no network. Firmware is the software
stored inside a device, and the LVFS, the Linux Vendor Firmware Service, is the site where
hardware makers publish updates to it. The LVFS describes those updates in a metadata file. This
port carries that file as it stood on the day a KDOS release was cut.

It installs the LVFS's `firmware.xml.zst` and the `firmware.xml.zst.jcat` that signs it under
`/usr/share/fwupd/remotes.d/kdos-snapshot/`. A remote is a source of metadata that fwupd is
configured to read. The `kdos-snapshot` local remote,
`/usr/share/fwupd/remotes.d/kdos-snapshot.conf` from `fs/`, reads the installed file. With it
[fwupd](#port-fwupd) lists the firmware updates that apply to this machine, in `fwupdmgr
get-updates` and on Discover's Updates page, with no network.

Installing an update fetches its cabinet, the archive that holds the firmware, from the LVFS.
Somebody started that download by pressing the button.

## Notes
- **The source is made, not downloaded by the build.** The script `ports/fwupd-snapshot` is run
  when a release is cut. It fetches the two files and checks them. It packs them into
  `fwupd-snapshot-<date>.tar.xz` together with a `SNAPSHOT` record, which says where they came
  from, when, their sha256 and the signing certificate's subject. Then it rewrites `version` and
  `sha256` here. After that, `ports/publish fwupd-snapshot` puts the tarball in the source
  archive, which is the only place it exists, so `source =` names the file and no URL. The
  tarball is reproducible: its members are sorted, their owner is 0, and every mtime
  (modification time) is the date at 00:00 UTC. A second run over the same two files therefore
  gives the same hash.
- **The signature is checked before the tarball is written.** fwupd trusts a local remote
  outright: it marks every release in it as trusted metadata and payload. The snapshot must
  therefore be the LVFS's own. The jcat file holds signatures and checksums of the metadata, and
  the script makes two demands of it. A PKCS#7 signature in the jcat must verify over the
  metadata against the LVFS CA certificates, the certificates of the authority the LVFS signs
  under. Every SHA-256 and SHA-512 the jcat records must also match. The script takes the
  certificates from the fwupd source tarball, after checking that tarball against
  [fwupd](#port-fwupd)'s pinned sha256. The LVFS signs with RSA and with ML-DSA-87. `openssl cms`
  verifies the RSA signature. It refuses the ML-DSA one's SHAKE256 digest, which the script
  reports and passes over. After that the recipe's sha256 pins the bytes, as it does every
  source.
- **It is as current as the release.** Firmware published after the snapshot does not appear
  until the next release, or until `fwupdmgr enable-remote lvfs` turns on the LVFS's own
  download remote. Once on, that remote outranks this one (`OrderAfter=lvfs`), and Discover
  refreshes it at each start.

## About

fwupd-snapshot carries the LVFS's firmware metadata from the day of a release, so
[fwupd](#port-fwupd) and Discover list firmware updates with no network. `fs/` holds its remote,
`kdos-snapshot.conf`.

## Notes

- **Refresh it with `ports/fwupd-snapshot`.** The script fetches the metadata, checks the signature
  against the LVFS certificates, packs the tarball and rewrites `version` and `sha256`. Then run
  `ports/publish fwupd-snapshot`: the source archive is the only place the tarball exists.
- Never pack it by hand: fwupd trusts a local remote outright, so the script's check is the only
  one.

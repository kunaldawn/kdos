## About

`kdos-sysupdated` lets Discover install a KDOS update. It answers the calls Discover makes to
systemd's update service, serves the System Versions page, and confirms a boot that worked.
`kdos update` and `kdos-bootctl` do the work. See
[Updating a machine](../../../docs/kdos/03-architecture/packaging.md#updating-a-machine).

## Notes

On every Plasma bump, copy Discover's `org.freedesktop.sysupdate1.xml` over the one in `tests/` and
run `testing/selftest.sh`. That interface is not stable.

`Acquire` must answer only after `kdos update` says `verified` or `refused`. Discover shows the
message of a failed call, but of a failed job only "failed".

Answer a `CheckNew` that polkit does not allow from `/var/lib/kdos/update.json`. Discover shows an
error as "Update Issue".

Offer nothing during a trial boot: the slot an update would fill is the way back. Offer nothing
either when the document's `installed` is not the running version, because each slot keeps its own
document.

Never open a file on a stick to see whether it changed: anybody may have written it. Compare the
mount table's lines alone.

The AppStream file must carry the download size as an artifact of the offered release. Discover's
`sysupdate-size.patch` reads it there.

Ship no D-Bus activation file. The bus would start a second copy, and the supervised one could not
take its name.

Discover finds the daemon on the session bus with `DISCOVER_TEST_SYSUPDATE=1`, so you can test with
`kdos-sysupdated --session --root <dir>`.

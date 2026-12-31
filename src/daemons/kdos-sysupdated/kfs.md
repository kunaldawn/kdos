## About

`kdos-sysupdated` is the daemon (a background program) that lets Discover, Plasma's software
centre, install a KDOS system update. It runs as root and owns `org.freedesktop.sysupdate1` on the
system bus, the D-Bus message bus that programs use to call system services. There it answers the
calls Discover's stock SystemdSysupdate backend makes:

- one target, `host`;
- its version;
- an AppStream file describing the update (AppStream is the metadata format software centres
  read);
- the newest version (`CheckNew`);
- `Acquire`, which does all the long work and reports its progress;
- `Install`, which arms the filled slot for the next boot.

A slot here is a [root slot](../../../docs/kdos/06-reference/glossary.md#root-slot), one of the
two A/B root filesystems.

The daemon does none of that work itself. Every check, download and install is a `kdos update` run
(`check --fetch`, `apply --acquire --mount`, `apply --arm --mount`), and every boot decision is a
`kdos-bootctl` run. Each is exec'd with an argument vector (a program and its list of arguments,
with no shell) and read through a progress pipe while the bus keeps answering. See
[Updating a machine](../../../docs/kdos/03-architecture/packaging.md#updating-a-machine) and
[A/B slot selection](../../../docs/kdos/03-architecture/boot-and-init.md#ab-slot-selection).

It also serves `io.kdos.Slots1`, the interface behind the System Versions page. Its contract is
that page's [`io.kdos.Slots1.xml`](../../desktop/kcm-kdos-system/io.kdos.Slots1.xml): the slots,
the armed trial, the update channel, the install route (`install =` and `build-deps =` of
`/etc/kdos/update.conf`), `Try`, `CancelTry`, `SetChannel`, `SetInstallRoute` and `Bless`.

Last, it is the root half of the session-confirmed boot. It runs `kdos-bootctl mark-good` once
`/run/kdos/bless/` holds two marks: the one the end of `rcS` writes, and the one a Plasma session
(through `Bless`) or a login greeter that stayed up for a minute earns.
[`rcS`](../../../docs/kdos/06-reference/glossary.md#rcs) is the script that brings the system up
at boot.

The port is KDOS's own C on `basu`, with no upstream source. `build.sh` compiles the daemon with
`libkbase` and installs it beside its bus policy, its two polkit action files and the packaged
AppStream file. polkit is the service that decides whether a caller may do a privileged action.

## Notes

- **It is tested against Discover's own XML.** `tests/org.freedesktop.sysupdate1.xml` is
  discover-6.8.4's `libdiscover/backends/SystemdSysupdateBackend/org.freedesktop.sysupdate1.xml`,
  byte for byte. It is the file Discover generates its proxies from. `testing/selftest.sh` runs
  the daemon on a private bus with `--session --root` over fixture slots. It then diffs the
  daemon's introspection, the description of itself it gives on the bus, against that file and
  against the Slots1 contract. The sysupdate1 API is not stable upstream, so every Plasma bump
  replaces the vendored copy with the new Discover's and reruns the selftest.
- **Acquire answers only after `kdos update` has said `verified` or `refused`.** Discover shows a
  failed call's message, and shows a failed job as nothing but "failed". The daemon therefore
  waits, so that these failures reach the person as the call's error: a release index,
  [binhost](../../../docs/kdos/06-reference/glossary.md#binhost) index or image manifest no
  trusted key signed, a package the binhost (a directory of built packages) does not cover, or a
  slot that cannot be mounted. Only an update that can go ahead becomes a job.
- **A `CheckNew` that polkit does not allow is answered from the document on disk.** The offer is
  the update document's, which every account reads, so `org.freedesktop.sysupdate1.check` guards
  only the fetch. A caller it denies or challenges is answered without a fetch, never with an
  error Discover would raise as "Update Issue".
- **`CheckNew` offers only what the release index named.** A fetch takes the release's signed
  `kdos-update.idx` first. It takes the binhost index and slot image manifest only where that
  file says, with the hash it gives. The offer in the update document is made from those alone.
  See [Packaging](../../../docs/kdos/03-architecture/packaging.md#publishing-a-release).
- **A stick is noticed by the mount table alone.** `CheckNew` compares the lines under
  `/run/media`, `/media` and `/mnt` with those of its last fetch and has `kdos update` fetch the
  binhost index again when they differ. The daemon opens no file on a stick, whose contents anybody
  may have written.
- **The update is a slot image or binhost packages, whichever `kdos update check` offered.** The
  daemon passes no lane to `kdos update apply`. The update document's `lane` only changes the
  AppStream text, which names the signed system image or the packages.
- **The size travels in the AppStream file.** The size still to download is in the update
  document. The AppStream text Discover shows above the release notes states it. The offered
  release also carries it as an artifact's download size, which [discover](#port-discover)'s
  `sysupdate-size.patch` reads for the Updates list. Nothing listens on localhost:3129, the size
  service Discover asks when no artifact names a size.
- **A trial boot is offered nothing.** While this boot is the trial of the other slot, the slot
  an update would fill is the confirmed way back. `CheckNew` answers empty and `Acquire` is
  refused until the trial is confirmed or rolled back.
- **No D-Bus activation file.** An activation file is what lets the bus start a service on its
  first call. `/etc/init.d/46_sysupdated.sh` supervises the daemon, and a bus that started a
  second, unsupervised copy for an early caller would keep the supervised one from its names.
- **Discover reaches it on the session bus with `DISCOVER_TEST_SYSUPDATE=1`,** which is where
  `kdos-sysupdated --session --root <dir>` serves it, so the whole flow can be driven without
  root.
- **The update document belongs to the root that wrote it.** `/var/lib/kdos/update.json` is in
  each slot. The first boot of a slot, or the boot a rollback returns to, therefore finds one
  written before that root was what it is now. A document whose `installed` is not the running
  version offers nothing. The daemon rewrites it at start with `kdos update check --out`, which
  reads the tree and index already on the machine and downloads nothing.
- **The AppStream file lives on `/run`.** `/run/kdos/sysupdate/io.kdos.system.metainfo.xml` is
  regenerated whenever `/var/lib/kdos/update.json` changes. The copy in `/usr/share/kdos/update/`
  is the fallback that names the system and offers nothing.

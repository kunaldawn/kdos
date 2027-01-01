## About

Discover is Plasma's software centre: the program you open to install applications and to update
the system. Discover gets everything it lists from plugins called backends, one for each source
of software. This port builds Discover itself with two of upstream's backends:

- operating-system updates over the A/B slots (see
  [root slot](../../../../docs/kdos/06-reference/glossary.md#root-slot)),
  through `SystemdSysupdateBackend`, which talks to `org.freedesktop.sysupdate1` on the system
  bus, the D-Bus message bus that system services answer on;
- firmware updates, through [fwupd](#port-fwupd).

Applications, packs, boxes and host software come from a third backend that is not upstream's:
`kdos-backend.so`, installed by [kdos-discover](#port-kdos-discover), which also adds the KDOS
update notifier plugin. The glossary defines
[pack](../../../../docs/kfs/17-appendices/glossary.md#pack) and
[box](../../../../docs/kfs/17-appendices/glossary.md#box).

This port also carries the Software Update page of System Settings and the tray notifier that
announces pending updates. There is no third-party store: no Flatpak, no Snap, no PackageKit and
no KNewStuff add-ons (see
[Offline by construction](../../../../docs/kdos/01-philosophy/principles.md#offline-by-construction)).
What each page shows on a running system is in
[Discover](../../../../docs/kdos/04-programs/discover.md).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_SystemdSysupdateBackend=ON` — Builds the backend for `org.freedesktop.sysupdate1`.
  Upstream's default is off. KDOS serves that interface over its A/B slots, so this backend is how
  Discover lists, downloads and installs a new system image. Without it Discover has no operating
  system updates to show.
- `-D BUILD_FwupdBackend=ON` — Builds the firmware backend. It is upstream's default, but the
  backend is still dropped in silence when the `fwupd` pkg-config module is missing, so the last
  line of `build.sh` checks that it was built.
- `-D BUILD_FlatpakBackend=OFF` — Builds no Flatpak backend. Upstream's default is on. Flatpak is
  not a port, and KDOS has no third-party store. Software Discover installs comes through
  `kdos-backend.so` alone: ports from the signed release binhost, packs and boxes.
- `-D BUILD_SnapBackend=OFF` — Builds no Snap backend, for the same reason. Upstream's default is
  on.
- `-D BUILD_AlpineApkBackend=OFF` — Builds no backend for Alpine's package manager. Upstream's
  default is on and only the absence of ApkQt keeps it out. Naming it off means a stray ApkQt in
  the build root cannot bring it in.
- `-D BUILD_PackageKitBackend=OFF` — Builds no PackageKit backend. PackageKit is not a port. Host
  software is installed into the running system by `kdos-backend.so`, through the same helper as
  `kdos update install`.
- `-D BUILD_RpmOstreeBackend=OFF` — Builds no rpm-ostree backend. KDOS has no OSTree deployments.
- `-D BUILD_HoloBackend=OFF` — Builds no backend for SteamOS's image updater.
- `-D BUILD_DummyBackend=OFF` — Builds no test backend, which would show invented applications.
- `-D BUILD_AppStreamPreviewBackend=OFF` — Builds no backend that opens a loose AppStream file as
  an installable entry. Upstream defaults it to whether AppStreamQt was found, which on KDOS is
  always.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6NewStuff=ON` — Tells CMake to act as if KNewStuff is not
  installed. This turns off the KNewStuff backend, which has no option of its own: it is built
  whenever KF6Attica, KF6NewStuff and AppStreamQt are all found, and all three are ports. That
  backend downloads themes, widgets and scripts from store.kde.org.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — Builds without KUserFeedback, which
  Discover uses to submit telemetry (usage reports sent to the project). It is not a port.
  Refusing it means a stray copy in the build root cannot be picked up.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6WebView=ON` — Builds without Qt WebView. Discover uses it only
  for the web sign-in a Flatpak remote can ask for, and the Flatpak backend is not built. If it
  were found, it would link Qt WebEngine into Discover for a dialog that never opens.
- `-D WITH_KCM=ON` — Builds the Software Update page of System Settings (`kcm_updates`), where
  automatic updates and the notification frequency are set. It is upstream's default, named so the
  page cannot disappear unnoticed.
- `-D WITH_NOTIFIER=ON` — Builds `DiscoverNotifier`, the tray notifier started from
  `/etc/xdg/autostart`. It is upstream's default, named for the same reason.

## Patches

`odrs-offline.patch` lets a setting turn off the download of application ratings. It adds
`[Software] FetchOdrsRatings` to `discoverrc`, and the ratings backend reads that key before it
downloads anything. Upstream fetches every application's ratings from odrs.gnome.org at each
start whose cached copy is a day old, for the Home page's "Most Popular" list.
`/usr/share/kdos/xdg/discoverrc` sets the key false. The key defaults to true, so the patch
changes nothing where it is unset, and it is to be proposed upstream in that form.

`sysupdate-errors.patch` makes the system-update backend read the error replies of
`org.freedesktop.sysupdate1`. Upstream reads `GetVersion` and `CheckNew` straight into a string,
and an error reply converts to its own message. A refused check (kdos-sysupdated's
`Interactive authentication required`) is therefore listed as an update to a version of that
name. With the patch an error reply is a passive message and the target gets no resource, and a
failed `ListTargets` ends the fetch it began.

The patch makes two more changes. It sets "restart to finish" only when the Install job ends
with status 0, so a refused or failed Acquire leaves nothing pending. It also asks the size
service upstream expects at `http://localhost:3129` once per update, and leaves the size empty
when nothing answers there, which on KDOS is always. An update with no size of its own then
shows no size row instead of a busy indicator that never stops. The patch is to be offered
upstream.

`sysupdate-size.patch` makes the system-update backend take an update's size from the AppStream
file the target names: the download size of an artifact of the release whose version is the one
offered. sysupdate1 has no size query, so upstream asks only the size service above.
[kdos-sysupdated](#port-kdos-sysupdated) writes that artifact from the update document, and the
Updates list shows the size and its total instead of "Unknown". An offer of size 0, every file
already cached, still shows "Unknown": the artifact gives 0 as it does for no size, and Discover's
Updates list shows 0 as "Unknown" for every backend. It applies after
`sysupdate-errors.patch` and is to be offered upstream.

`update-failed-stays-listed.patch` keeps an update on the Updates page when it fails. It reports
a transaction that ended with an error to the page as not started, as a cancelled one is,
instead of done. The page hides rows whose state is done, and the page keeps its rows when the list
of offered updates is unchanged, which it is after a refused or failed update. Without the patch
the page lists nothing, with Update All still enabled, until Refresh. It is to be offered
upstream.

`sysupdate-appstream-after-check.patch` makes the system-update backend ask a target's `GetVersion`
and `CheckNew` before it fetches the target's AppStream, and fetch the AppStream only for a target
that offers a version. [kdos-sysupdated](#port-kdos-sysupdated) regenerates the AppStream from the
update document, which the check behind `CheckNew` rewrites, so a copy read before the check
describes the previous one. Upstream's order shows the first session that finds a release with its
size "Unknown" until Refresh, because `sysupdate-size.patch` finds no release of the offered
version. It applies after `update-failed-stays-listed.patch` and is to be offered upstream.

`notifier-reboot-clears.patch` lets the request for a restart be withdrawn as well as raised. It
makes the tray notifier ask every backend notifier's `needsReboot()` at each `needsRebootChanged`
and report the change both ways. It makes the tray item set its title, tooltip, icon and the
"Install Updates and Restart…" and "Install Updates and Shut Down…" entries from the answer each
time. The notifier keeps its persistent "Restart is required" notification, and closes it when
the restart is withdrawn and before it posts another. A restart withdrawn while updates are still
offered shows the tray item again at once. Upstream hides an item of ordinary updates until
`requiredNotificationInterval` has passed since the last notification, which would keep the
update the disarmed slot held out of the tray for up to a day, the interval
`/usr/share/kdos/xdg/PlasmaDiscoverUpdates` sets.

The patch also has the system-update backend read `io.kdos.Slots1`'s `State`, on the bus it reaches
`sysupdate1` on, when it starts, and follow it after. The backend sets the updater's restart when
two things hold: `rebootRequired` is true, and the armed slot's version (`State`'s `version`
while its `phase` is `armed`) is newer, by AppStream's `vercmpSimple`, than the version the
target's `GetVersion` answered (less the `(slot A)` that answer carries).

An update applied from a terminal then puts the restart prompt on the Updates page instead of
"Up to date". A slot armed at the running or an older version is a switch between versions and
sets no restart. A `State` that arrives before the first fetch has read `GetVersion` is taken
again when the fetch ends. When `rebootRequired` goes false, the backend clears the restart and
lists the targets again, so an open Updates page drops "Restart and Install Updates" and offers
the update again.

Without the patch, upstream latches the first announcement for the session in the notifier, and
learns of a restart only from the backend's own Install, which it keeps for the life of the
process. After "Keep" on the System Versions page disarms a trial slot, the tray (through
[kdos-discover](#port-kdos-discover)'s notifier plugin), the notification and the open window would
then keep asking for a restart that boots the slot already running. The notifier half is to be
offered upstream; the backend half names a KDOS interface and stays KDOS's.

`sysupdate-licenses.patch` makes the system-update resource's `licenses()` return
`AppStreamUtils::licenses()` of its component, the license objects (name, URL, whether it is free)
the application page's Licenses field reads. Upstream returns the project and metadata licences as
bare SPDX strings, which the page reads as nothing. More Info on the KDOS update then shows
"Licenses:" with nothing after it although
[kdos-sysupdated](#port-kdos-sysupdated)'s AppStream file carries `MIT`. It is to be offered
upstream.

`notifyrc-update-restart.patch` makes the tray notifier's "Restart is required" notification,
posted when an installed update needs a restart, find its configuration and go out once. Upstream
has three faults here. First, it builds the notification with the static
`KNotification::event()`, which queues a `sendEvent()` of its own, and then calls `sendEvent()`
itself, so `org.freedesktop.Notifications` receives two `Notify` calls for every restart.
Second, it posts the `UpdateRestart` event with `KNotification::DefaultEvent`. That makes
KNotification look the event up in the default component, `plasma_workspace`, whose notifyrc
declares no such event, rather than in the `discoverabstractnotifier` component the call names.
Third, that component's notifyrc spells the group `[Event/UpdateResart]`.

The patch constructs the `KNotification` with its title, text and icon and the
`discoverabstractnotifier` component, without `DefaultEvent`, so the one `sendEvent()` posts it,
and renames the group `[Event/UpdateRestart]`. KNotification shows nothing for an event its
component does not declare, so the notification appears only with both halves. It applies after
`notifier-reboot-clears.patch` and is to be offered upstream.

`notifier-restart-labels.patch` labels the two buttons of that notification "Restart" and "Shut
Down" where upstream reads "Update and Restart" and "Update and Shut Down". They open the logout
prompt's restart and shut-down pages and start nothing else, and KDOS has staged the update in the
other slot before the notification is posted. It applies after `notifyrc-update-restart.patch` and
is to be offered upstream.

`ratings-need-reviews.patch` shows ratings and reviews only where something serves them. It shows
the application page's rating row and its Reviews section, with "Write a Review", only when the
resource's backend has a reviews backend. It leaves the Home page's "Highest-Rated Games" and
"Highest-Rated Developer Tools" rows empty when the current application backend has none. Neither
KDOS backend has one, so on KDOS no page offers a rating or a review it has nowhere to send, and
no row is ranked by ratings nobody gave. It is to be offered upstream.

`origin-beside-install.patch` shows each application's `displayOrigin` in its list row, under the
name and as the row's accessible description, and on the application page beside the Install
button, which then says "Install" instead of "Install from %1". Upstream names a source in a
row only as the badge of a backend other than the default one, and on the page only inside the
button when a single source offers the application. KDOS has one application backend whose
`displayOrigin` is how the application installs (Prebuilt, Built from source, Box app, Box app ·
Proprietary or Pack; see [Discover](../../../../docs/kdos/04-programs/discover.md#how-each-application-installs)),
so without the patch no list says which applications are boxed and the page reads "Install from Box
app". It applies after `ratings-need-reviews.patch`, which changes the same page, and is to be
offered upstream.

`broken-install-label.patch` makes the Install/Remove button of a resource in the `Broken` state
say Install or Remove, still disabled. Upstream labels it "Loading…" in that state, because its
PackageKit backend marks a local file `Broken` while the file is still being resolved. The KDOS
backend marks a `.ktar` or `.kpack` file it refuses `Broken` (see
[Discover](../../../../docs/kdos/04-programs/discover.md#installing-and-removing)), and that state never changes.
Without the patch the page shows a greyed "Loading…" beside the notice that the file cannot be
installed. It applies after `origin-beside-install.patch`, which changes the same text, and is
KDOS-only, because KDOS builds no PackageKit backend.

`sysupdate-call-timeout.patch` makes the system-update backend call `org.freedesktop.sysupdate1`
with no timeout, on the target proxy and on the job proxy that cancels. Upstream calls with
D-Bus's default of 25 seconds. [kdos-sysupdated](#port-kdos-sysupdated) answers `Acquire`,
`Install`, `CheckNew` and `Cancel` only after polkit has decided, which can wait for a password,
and goes on with the update whatever became of the call. Without the patch, an `Install` whose
password prompt stays open past 25 seconds shows "Update Issue" and "Did not receive a reply" for
an update that armed its slot. It is to be offered upstream.

`no-offline-sheet.patch` takes out the "Discover is Offline" sheet, which upstream opens over the
window whenever the computer has no network and which says to connect to one to install
applications. On KDOS that is untrue with the offline ISO or a stick of application volumes, from
which [kdos-discover](#port-kdos-discover) installs with no network. A step that does need one is
refused by that backend with its own reason. It applies last and is KDOS-only.

## Notes

The last line of `build.sh` fails the build unless `/usr/lib/qt6/plugins/discover/` holds exactly
`fwupd-backend.so` and `systemdsysupdate-backend.so`. A backend that appears or goes missing there
is a change to what Discover offers, so it stops the build instead of shipping.

`build.sh` removes two hidden desktop entries upstream installs whatever backends are built. A
desktop entry is a file that describes a program to the desktop, including the kinds of link and
file the program opens.

- `org.kde.discover.snap.desktop` claims `snap:` links.
- `org.kde.discover.appstreampreview.desktop` claims loose AppStream files.

With neither backend built, each would open a Discover window with nothing in it, and claim a type
for a program that cannot handle it (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).

Three of Discover's own paths reach the network whatever backends are loaded:

- The ratings fetch is turned off by `odrs-offline.patch`.
- The featured list is read from the URL in `/usr/share/discover/featuredurlrc`, which
  [kdos-discover](#port-kdos-discover) installs pointing at a local file, instead of
  `autoconfig.kde.org`.
- The firmware backend refreshes the metadata of every enabled remote that is neither local nor a
  directory each time Discover starts (`FwupdBackend::setRemotes`). [fwupd](#port-fwupd) installs
  its LVFS remote switched off and lists firmware from the `kdos-snapshot` local remote, so
  starting Discover downloads nothing. Once `fwupdmgr enable-remote lvfs` turns the LVFS on,
  every start of Discover downloads its metadata.

libdiscover, the library Discover's backends are written against, is private to Discover and
installs no header. `build.sh` therefore copies its headers, and the three the build generates
(`DiscoverConfig.h` with the plugin IIDs, and the two export headers), to `/usr/include/discover`.
[kdos-discover](#port-kdos-discover) builds its backend and its notifier plugin against them. An
IID is the identifier string a Qt plugin carries. The IIDs embed the full version
(`org.kde.discover.6.8.4.…`), and Discover's loader skips a plugin whose IID differs. Every
discover version bump, point releases included, therefore rebuilds kdos-discover and changes its
`KDOS_DISCOVER_VERSION`. Upstream keeps libdiscover private on purpose, so the header installation
stays KDOS's.

The system-update backend only pings `org.freedesktop.sysupdate1` to decide whether it is usable,
so it finds KDOS's own `kdos-sysupdated`, which owns that name on the system bus, with no patch.
Discover's packaging-library plugins are versioned by the exact Plasma release
(`DISCOVER_PLUGIN_IID`), so a backend built against another Discover release is not loaded.

The configure also finds the `libmarkdown` pkg-config module when [discount](#port-discount) is
installed. Only the PackageKit backend uses it, so its presence changes nothing that is built.

[kirigami](#port-kirigami), [kirigami-addons](#port-kirigami-addons),
[kitemmodels](#port-kitemmodels) and [purpose](#port-purpose) are QML modules Discover loads at
run time. The configure checks only for `org.kde.kitemmodels`.

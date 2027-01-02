# Discover

Discover is Plasma's software centre, and on KDOS it is the one window for software of every kind. Open
it from the menu, search, and press **Install**. It lists:

- native programs, which are KDOS [ports](../06-reference/glossary.md#port);
- programs that run in a [box](../06-reference/glossary.md#box), and
  [packs](../06-reference/glossary.md#pack);
- [Flatpaks](#flatpak), once you add a remote;
- firmware for this machine;
- new versions of KDOS.

This chapter says what Discover shows, what it does when you press a button, and what it does on the
network. Everyday use is in [Applications](../02-user-guide/applications.md#discover). Why KDOS uses
Discover is in
[Decisions](../01-philosophy/decisions.md#discover-with-kdos-backends-as-the-one-software-centre).

## What Discover shows

### How each application installs

Every KDOS entry has a label that says how it installs. It is under the name in a list, beside the
Install button, and in the source picker:

| Label | What Install does |
|---|---|
| **Prebuilt** | Downloads a ready-made KDOS package, signed by the release |
| **Built from source** | Compiles the same port on this computer |
| **Box app** | Builds the program into a box of its own, with a Debian userland |
| **Box app · Proprietary** | The same, and downloads it from its vendor under the vendor's licence |
| **Pack** | Makes a box from a pack on this computer or the boot medium. Nothing is built or downloaded |

The page's notice, above Install, begins with that line. It goes on with what matters for this program,
such as the network it needs, a size estimate, or that a live session will lose it at restart.

**By how it installs**, in the sidebar, has a page for each label.

**A program offered more than one way** has one page, with a source picker. Any port of the release is
offered both Prebuilt and Built from source. Lists show the one that `install =` in
`/etc/kdos/update.conf` prefers, which is Prebuilt until you change it in
[System Versions](kdos-settings.md#system-versions). Once a port is installed, it is listed as Prebuilt
however it came.

**A proprietary program** asks before anything is downloaded. The question names the licence, and
installing accepts it. KDOS does not host these programs.

### Search

An application whose whole name is your word comes first. Then come the applications of the category your
word stands for, then names that contain it, and last keywords and summaries. These words stand for a
category:

| Words | Category |
|---|---|
| `browser`, `web` | Web browsers |
| `mail`, `email`, `e-mail` | Mail clients |
| `office` | Office |
| `terminal` | Terminals |
| `editor` | Text editors |
| `chat` | Messengers |
| `music`, `video` | Players and editors |
| `game`, `games` | Games |

Within a category, native programs come before Debian's in a box. Programs for the terminal, and helpers
such as tray icons and notifiers, come after the programs they help.

Debian has thousands of desktop applications, so Discover searches their names and keywords only, not
their summaries. The first search after Discover starts can take a few seconds.

### Groups, Boxes and other pages

- **Groups** has a page for each [group](../02-user-guide/applications.md#groups), with its native
  programs and its boxed ones. A group with boxed programs also has a **set**, such as *Office set*,
  which installs all of those at once. The native ones are installed one at a time here, or together
  with `sudo kdos update install <group>`.
- **Boxes** lists the boxes that belong to no application, such as the ones you made. It is there while
  a box exists. Make one in [the Boxes application](kdos-settings.md#the-boxes-application), not here.
- **Selected during install** lists the boxed programs you chose in the installer, which does not build
  them. Install each one here, or all of them with `kdos app install --pending`. The page goes away
  when that command has finished without a failure.

An installed program that runs in a box has a **Runs in a box** part on its page: the box, what it was
made from, whether it is running, its colour, whether it keeps its files, and what it may reach. **Box
Settings…** opens the box on System Settings' [Boxes](kdos-settings.md#boxes) page.

### The Home page and ratings

The Home page shows eight programs chosen by KDOS, in `/usr/share/kdos/discover/featured.json`: Krita,
darktable, Inkscape, OBS Studio, Endless Sky and Siril, which are native, and VSCodium and Meld, which run in
boxes. The native six appear after Discover has reached the release server once.

There are no ratings and no reviews. KDOS has nowhere to keep them, and it does not ask the server that
other distributions use.

### Settings KDOS gives Discover

KDOS's defaults are in `/usr/share/kdos/xdg/discoverrc`. What you choose in Discover's settings is
saved in `~/.config/discoverrc` and wins.

| Group and key | Value | Does |
|---|---|---|
| `[ResourcesModel] currentApplicationBackend` | `kdos-backend` | Prefers KDOS's entry when several sources have a program |
| `[FlatpakSources] PreferUserInstallation` | `true` | Installs Flatpaks for you alone |
| `[Software] FetchOdrsRatings` | `false` | Asks no server for ratings or reviews |
| `[Software] UseOfflineUpdates` | `false` | Never installs updates during a boot |
| `[DiscoverUI] appsListPageSorting` | `256` | Sorts a category by name |

## The KDOS backend

Discover gets its entries from plugins called backends. It has four here: KDOS's own, for ports, packs
and boxes; Flatpak; firmware; and system updates. KDOS's backend keeps no list of its own. It asks
`kpkg`, `kdos-appbox`, `kdos-box` and [`kdos-packd`](daemons.md#kdos-packd) each time you press
**Refresh** on the Updates page, so it agrees with what those commands say at a prompt.

### Installing and removing

**Without a network**, an install that has to download is refused before it starts. Three kinds still
work:

- a pack on this computer or the boot medium;
- a prebuilt port whose packages have all been downloaded already;
- a prebuilt port while the [offline medium](../03-architecture/packaging.md#the-offline-media), or
  another copy of the release's packages, is mounted. Open the stick in the file manager, then press
  **Refresh**.

**If an install fails**, the page shows "<Name> was not installed:" and the reason, until you try again.
Discover's own message says only "Please try again later".

- After a broken download, press Install again. It goes on from where it stopped.
- After a failed build from source, read `/var/log/kdos-build/<port>.log`.

**Removing a boxed program** closes it, then removes its box. Your files in your home directory stay, and
so do the box's settings, unless the box was made from a pack
([Removing](../02-user-guide/applications.md#removing)).

**Removing a box of your own** asks first. Its container, every package you installed in it, its settings
and its menu entries go. Files in your home directory stay, and for a box made from a pack so does
`~/.local/share/kdos/boxes/<name>`.

**Updating a boxed program** builds it again on this computer. That needs a network, closes the program if
it is open, and keeps its settings. It is listed on the Updates page when KDOS's catalogue has a newer
base or recipe for it. It does not list a publisher's own newer version, or any Debian program the
catalogue does not name. Update those at a prompt:

```sh
kdos app update app.signal        # a publisher's own newest version
kdos app update deb:<package>     # a Debian program the catalogue does not name
```

**Launch** starts the program's menu entry. A box that holds only commands has no Launch button, and its
page names the commands to type. If Discover says that a program "has no launcher yet", run
`kdos-appbox genlaunchers --packs --user`.

### Opening a file or a link

Double-click a `.ktar` set or a `.kpack` pack to open it in Discover. Every pack in it is checked before it
is installed, and nothing is downloaded. Install is greyed out for a file that is damaged, that is not a
KDOS file, or whose signature does not verify.

`appstream://<id>` links open a program's page. When KDOS has the program as a port or in its catalogue,
the link opens that and not Debian's.

### AppImages

An AppImage is installed by [opening its file](../02-user-guide/applications.md#appimages), not in Discover.
Once installed it is listed as a **Box app** with its version, and you can launch and remove it here. Removing
it keeps what it wrote in `~/.local/share/kdos/boxes/appimage.<id>`.

Discover cannot tell whether there is a newer AppImage. An update is listed only when the parts all AppImages
share have changed, and it builds the same version again. To get a newer one, open the newer file.

### Debian applications

Discover also offers the desktop applications of Debian trixie that KDOS's catalogue does not name. Each
is built into a box called `deb.<package>`. The command for the same is
`kdos-appbox install deb:<package>`.

The list is the one that was current when KDOS was released. Debian's entries have icons and no
screenshots. A summary can be
[in another language](../06-reference/known-gaps.md#a-debian-applications-summary-can-be-in-another-language).

Discover leaves out a Debian application when:

- a port is the same program, even in another major version;
- KDOS's catalogue has it;
- it cannot work from a box. Examples are partition editors, programs that manage a Debian system, and
  those that need a system service or an X server's whole screen. The list is
  `/usr/share/kdos/discover/debian-exclude`.

A box you already have for such a program stays listed, so that you can remove it. KRunner and the
application menu follow the same rules for their "Get …" results.

### Host software

Host software means the ports: programs installed in the system itself and not in a box. Discover lists
the ports you have, and every port in the release's [binary host](../06-reference/glossary.md#binhost).
If you see only the ones you have, press **Refresh** on the Updates page with a network, or run
`sudo kdos update fetch`.

**Installing one:**

1. Press **Install**. Discover works out what would happen and asks, for example "**Kate** (Prebuilt):
   Installs 3 packages; downloads 41 MB."
2. Press **Proceed** and type an administrator's password.
3. The status reads Waiting, then Downloading, then Installing. Everything is downloaded before anything
   is installed.

| Button's label | Runs | polkit action |
|---|---|---|
| Prebuilt | `kdos update install --prebuilt <port>` | `io.kdos.ports.install`. The password is kept for a few minutes |
| Built from source | `kdos update install --source <port>` | `io.kdos.ports.build`. The password is asked every time |
| Remove | `kdos update remove <port>` | `io.kdos.ports.remove`. The password is kept for a few minutes |

A build from source can take hours. What it needs and the machine lacks is downloaded or built, as
`build-deps =` in `/etc/kdos/update.conf` says. What else each way does is under
[Installing more software](../03-architecture/packaging.md#installing-more-software).

**Cancelling** is possible while it runs. The download or the build stops within a minute. Packages that
were already installed stay. Cancelling at the question or at the password changes nothing.

On an installed system the program is kept by the next system update. On the live medium it is in memory
and is gone when the machine restarts.

**Removing one.** Only a program you added can be removed. One that came with KDOS, or that another
program needs, has no Remove button, and its page says which. Discover asks before it removes anything,
and says how many packages nothing else needs will go as well. See
[Removing a port](../02-user-guide/applications.md#removing-a-port).

#### How a port is listed

One package is one entry, even if it holds several programs. LibreOffice is listed once, and its page
names Writer, Calc and the rest. Searching for "writer", or opening Writer's link, finds it.

The name, summary, author, licence and icon come from the metainfo file the program ships. When that has a
gap, its desktop entry fills in the name and summary, and its recipe the licence, homepage and
description. A program whose metainfo names nobody shows "Unknown author".

Programs with no window, and libraries, are under Application Support. Add-ons have a page of their own.

### kdos-discover-catalog

`kdos-discover-catalog` writes the AppStream catalogue Discover lists host software from. The image build
and every install from Discover run it. You need it only to rebuild a catalogue by hand, as root, for
example after `kpkg remove`.

```sh
kdos-discover-catalog [--root DIR] [--out FILE] [--origin NAME]
                      [--package NAME]...
kdos-discover-catalog --debian-exclude LIST [--out FILE] [--root DIR]
```

| Option | Does |
|---|---|
| `--root DIR` | Read the package database of this root instead of `/` |
| `--out FILE` | Write here instead of `usr/share/swcatalog/xml/<origin>.xml` under the root |
| `--origin NAME` | `kdos-ports`, the default, for what the root has installed; `kdos-binhost` for what a binary host offers |
| `--package NAME` | Describe only this package; repeat it for more |
| `--debian-exclude LIST` | Write `kdos-debian-exclude.xml` instead: it takes the Debian applications of the packages `LIST` names out of the AppStream pool |

| Exit | Means |
|---|---|
| 0 | The catalogue was written |
| 1 | An unknown option, a file that could not be read or written, or a `LIST` that names no application |
| 2 | An `--origin` that is neither name, or no package database under the root |

[How a port is listed](#how-a-port-is-listed) says what it puts in each entry.

## Flatpak

Flatpak works, and no remote is set up. To add Flathub, open Discover's **Settings**, and under Flatpak
press **Add Flathub**. Or type:

```sh
flatpak remote-add --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
```

Neither asks for a password. Flatpaks are installed for you alone, in `~/.local/share/flatpak`, so each
account downloads its own. What one may use is on System Settings'
[Application Permissions](kdos-settings.md#confinement) page.

Discover opens `.flatpakref`, `.flatpakrepo` and `.flatpak` files, and `flatpak+https://` links.

When a Flatpak and a KDOS entry are the same application, lists show KDOS's. Choose the Flatpak in the
source picker on its page.

A remote that asks you to sign in on a web page does not work in Discover. Other limits are in
[Known gaps](../06-reference/known-gaps.md#a-flatpaks-limits).

## Nothing downloads on its own

Discover never downloads or installs a program you did not ask for. It does make these requests:

| When | It asks |
|---|---|
| You open Discover or press **Refresh** | The release server, for its signed indexes, at most once an hour |
| You open Discover, and you added a Flatpak remote | That remote, for its list, when the copy is over six hours old |
| You log in, wake the computer after more than a day, or change something in Discover, with a Flatpak remote added | That remote, for updates of the Flatpaks you have |
| You open Discover, and you turned on the [live firmware service](#firmware) | That service, for its list |

It does not ask KDE for a list of featured programs or a server for ratings. KDOS's own entries show a
screenshot only from a file on this computer. KDE's store of add-ons, which other systems open with
**Get New…**, is turned off.

The rule behind this is in [Principles](../01-philosophy/principles.md#offline-by-construction).

## System updates

A system update is a whole release. It is written into the [slot](../06-reference/glossary.md#root-slot)
you are not running, so you keep working, and the next restart tries it.

1. Open the **Updates** page and press **Refresh**.
2. Press **Update** and type an administrator's password. If the download takes more than a few minutes,
   you are asked again before the last step.
3. Press **Restart** when it is offered.

What an update keeps, and how to go back, is in
[Keeping it current](../02-user-guide/administration.md#keeping-it-current). How an update is made and
checked is in [Updating a machine](../03-architecture/packaging.md#updating-a-machine).

Closing Discover does not stop an update. Open it again and its progress is shown, on
[every page but Updates](../06-reference/known-gaps.md#a-discover-opened-during-an-update-shows-the-update-on-every-page-but-updates).

**You can cancel** until the new slot is filled. A slot that was stopped part way is marked *incomplete*
in [System Versions](kdos-settings.md#system-versions) and cannot be started. The next update writes it
again.

**An update that failed** changes nothing in the running system. It stays listed, so press **Update** to
try again. The reason is under the details of the message.

**While you are trying a new version**, nothing is offered, because the other slot is the way back.

### kdos-sysupdated

`kdos-sysupdated` is the daemon that does the work, with `kdos update` and `kdos-bootctl`. Its options and
the polkit actions are in [The root daemons](daemons.md#kdos-sysupdated).

### Checking for an update

Refresh asks the release server at most once an hour. It asks again sooner if the last try found no
network, or if you mounted or took out a stick.

An update is offered only if this machine can take it whole: either a signed image of the system, or all
the packages that changed. Programs you built here are built again as part of it.

**A machine with one slot** gets no system update in Discover. Run `sudo kdos update apply` instead.
Refresh still fetches the list of ports. Press it a second time if the new ones are not shown.

**The live medium** is never updated. Install KDOS to get updates.

### What the update page says

**More Info** shows who signed the update, whether it is a system image or packages, its size, and the
release notes. The size says "to copy" when the files are on a stick. A size of
[Unknown](../06-reference/known-gaps.md#an-update-already-in-the-cache-shows-its-size-as-unknown) can mean
that everything is downloaded already.

**A warning above the list** says what went wrong the last time, with the details in brackets. It goes
away at the next check that finds no problem.

| The warning says | What to do |
|---|---|
| "no network was found" | Connect, then press Refresh |
| "could not be fetched" | The server did not answer, or the download stopped. The brackets say which. Try later |
| "No package index is published at …" | Look at `binhost =` in `/etc/kdos/update.conf` |
| "does not verify against this computer's keys" | Nothing was installed. Try once more; if it says so again, do not work around it |
| "holds no key that could verify a release" | The release's key is missing from `/etc/kdos/keys`. Nothing was fetched |
| "building it from source failed" | Run the update [at a prompt](#updating-from-a-terminal) and read the build's output |
| "the disk space set aside for the new version is too small" | The release does not fit in the slot |
| "needs building from source" | The release has no package for something you installed. `kdos update check` names it |
| "did not pass its file check" | Press Update. The slot is written again |
| "it would have erased files that only the other system version on this computer holds" | Copy them out, as [What an update keeps](../02-user-guide/administration.md#what-an-update-keeps) says |

**A notice that a program "is not part of this release of KDOS"** means that you installed a port this
release does not carry. It gets no updates, and the next system update leaves it out.

### Restart, trial and confirmation

The new version is started on trial. It is kept once every service has started and a desktop session, or
the login screen, has stayed up for a minute. Otherwise the next start goes back to the version that
worked, and a notification says "Your last update didn't start".

A desktop that breaks only after you log in can still be counted as good on a machine that shows a login
screen. Go back yourself in that case:
[Going back to the other slot](../02-user-guide/administration.md#going-back-to-the-other-slot). How the
count works is in [Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection).

## The update notifier

An icon in the system tray says when:

- an update is available, or a security update, which closes a vulnerability that `kdos cve` lists;
- an update is waiting for a restart. The notification has **Restart** and **Shut Down**, and neither
  installs anything more;
- an update is running while Discover is closed.

It reads what the last check wrote, and never asks the release server itself. So it knows of a new release
only after something else has checked, such as opening Discover.

If you cancel the trial in System Versions, the restart notice goes away. Choosing an older version there is
not an update, and the icon does not report it.

It speaks at most once a day, and never installs anything. That is set in
`/usr/share/kdos/xdg/PlasmaDiscoverUpdates`; your own choice goes in `~/.config/PlasmaDiscoverUpdates`:

```ini
[Global]
UseUnattendedUpdates=false
RequiredNotificationInterval=86400
```

The interval is in seconds, and `-1` turns the notice of an available update off. It is off on the live
medium.

## Firmware

Discover lists firmware for the devices of this machine, and can do so with no network. The list comes
with KDOS, so it is as old as the release. Installing one downloads it from the Linux Vendor Firmware
Service. `fwupdmgr get-updates` shows the same list.

To get the newest list, turn the live service on:

```sh
fwupdmgr enable-remote lvfs
```

Discover then refreshes it each time it starts.

## Updating from a terminal

`kdos update` does everything Discover does:

```sh
sudo kdos update fetch
sudo kdos update apply --mount            # the system image if there is one, else packages
sudo kdos update apply --mount --binhost  # choose packages; --image chooses the image
sudo kdos update apply --mount --source   # build it from source here
```

Each ends in the same trial. See [kdos update](kdos-command.md#kdos-update).

## Changing the backend

The backend, the notifier and the catalogue writer are `src/desktop/kdos-discover`. Discover itself is the
port `discover`, and its `kfs.md` explains each patch.

**Rebuild `kdos-discover` with every release of Discover**, even a point release. Discover ignores a plugin
that was built for another version and gives no error: KDOS's entries are just gone. The port refuses to
build against a version it does not name.

To run the whole update without root, start the daemon on the session bus with a directory of test files,
and point Discover at that bus:

```sh
kdos-sysupdated --session --root <dir>
DISCOVER_TEST_SYSUPDATE=1 plasma-discover
```

`testing/selftest.sh` tests the daemon this way, and `testing/plasmatest.sh` the backend and the notifier.
See [Testing](../05-developer/testing.md).

## See also

- [Applications](../02-user-guide/applications.md) — finding, installing and removing software
- [Administration](../02-user-guide/administration.md#keeping-it-current) — updates and going back
- [KDOS's settings pages](kdos-settings.md) — System Versions and Boxes
- [kdos-appbox](kdos-appbox.md) — the boxes that applications run in
- [Packaging](../03-architecture/packaging.md) — the binary host and how updates are made
- [Packs and boxes](../03-architecture/packs-and-boxes.md) — what a pack is

<!-- book-nav -->
---

*Part IV — Programs, chapter 24.* Previous: [23. KDOS settings pages](kdos-settings.md) · [Contents](../README.md) · Next: [25. kdos-appbox](kdos-appbox.md)

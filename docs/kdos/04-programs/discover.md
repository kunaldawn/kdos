# Discover

Discover is Plasma's software centre: the application you open to find, install, remove and update
software. On KDOS it is the one window for software of every kind:

- native [ports](../06-reference/glossary.md#port);
- boxed applications and [packs](../06-reference/glossary.md#pack) from the
  [catalogue](../06-reference/glossary.md#catalogue);
- the [boxes](../06-reference/glossary.md#box) already on the machine;
- firmware;
- the operating system itself.

Discover learns about software through backends. A backend is a plug-in that knows one kind of
software and tells Discover what exists, what is installed and how to install it. KDOS builds
Discover with three backends and no others:

- **`kdos-discover`** is KDOS's own backend. It lists ports, packs and boxes.
- **Discover's `sysupdate1` backend** shows system updates. The daemon `kdos-sysupdated` (a
  daemon is a program that runs in the background) answers it, working over KDOS's two
  [root slots](../06-reference/glossary.md#root-slot). The `discover` port patches this backend so
  that it reports the daemon's errors, reads the update's size and notes, shows its licence, and
  keeps a failed update listed.
- **Discover's stock fwupd backend** lists firmware.

There is no Flatpak, Snap, PackageKit or KNewStuff backend, and no online store to sign in to.

This chapter is for you if you want to know what Discover is doing on a KDOS machine, if you
administer updates, or if you are changing the backend or the daemon. It explains:

- what each backend shows and where its answers come from;
- how a system update travels from Discover's Update button to a confirmed boot of the new
  version;
- what keeps Discover from reaching the network on its own.

Two things are covered elsewhere. Installing and using applications day to day is in
[Applications](../02-user-guide/applications.md). The reason KDOS uses Discover with its own
backends rather than a software centre of its own is in
[Decisions](../01-philosophy/decisions.md#discover-with-kdos-backends-as-the-one-software-centre).

## What Discover shows

This section describes what you see in Discover's lists and pages: where each item comes from, how
it is labelled, how a search is ordered, and what an application's page shows.

Discover calls every item it lists a *resource*. Each resource has an origin, which is the
[lane](../06-reference/glossary.md#lane) it comes from. The backend groups its lists by origin and
filters them by it:

| Origin | What it lists | Backend |
|---|---|---|
| `kdos-packs` | The packs in the [pack store](../06-reference/glossary.md#pack-store), and each catalogue application whose pack is there | KDOS |
| `medium` | Packs and `.ktar` sets on the boot medium, `/mnt/iso/packs`, and each catalogue application whose pack is only there | KDOS |
| `kdos-store` | Catalogue applications with no pack anywhere, every set in the catalogue, and Debian desktop applications no catalogue row names; each is built into a box on request | KDOS |
| `kdos-boxes` | Boxes that none of the above accounts for | KDOS |
| `kdos-ports` | Host software: the ports installed, and those the release's signed [binary host](../06-reference/glossary.md#binhost) holds | KDOS |
| `kdos-ports-source` | Each port the binary host holds, built on this computer instead | KDOS |
| `local` | A `.ktar` or `.kpack` opened from a file manager | KDOS |
| the system | The next KDOS release, for the two root slots | sysupdate1 |
| firmware | Firmware updates for this machine's devices | fwupd |

Discover does not show the lane as a KDOS resource's origin. Where it names the origin on screen,
it shows how the application installs, as the next section describes.

Some catalogue rows are built from the publisher's own package or download rather than from Debian.
These are the `deb`, `repo` and `bin` rows; VSCodium, Signal, Google Chrome, Steam and Telegram are
among the 31 shipped. Such a row keeps the `kdos-store` origin. It is a Box app like any other row,
or a Box app · Proprietary one when its licence says so. Debian's catalogue has no entry (a
*component*) that describes such an application, so two things differ on its page:

- Its licence, author, homepage and description come from the catalogue's `about` row for it.
- Its notice says where the package comes from: the publisher's `.deb` release, its apt repository
  checked against the publisher's signing key, or its own download, unpacked into the box.

### How each application installs

Every application carries one label that says how it installs: downloaded ready-made, compiled on
your computer, built into a box or composed from a pack. The label is the resource's
`displayOrigin`, so it appears wherever Discover names a source:

- in each list row, under the name;
- beside the Install button on the application's page;
- in the source picker of an application offered more than one way.

The rows and the page show it through the `discover` port's `origin-beside-install.patch`. The same
patch makes the button read "Install" rather than "Install from <label>".

| Label | What it is | The line on the page |
|---|---|---|
| **Prebuilt** | A port from the release's binary host (`kdos-ports`) | Downloads a ready-made KDOS package, signed by the release |
| **Built from source** | The same port built on this computer (`kdos-ports-source`) | Compiles on this computer; it takes longer and needs the build tools |
| **Box app** | A catalogue row or a set with no pack here, a Debian application, a box (`kdos-store`, `kdos-boxes`) | Runs in its own container with a Debian userland; built on this computer the first time |
| **Box app · Proprietary** | A catalogue row whose `about` licence is `LicenseRef-proprietary`, or a set with one | The same, and downloaded from its vendor under the vendor's licence |
| **Pack** | A catalogue row or pack whose pack is in the store or on the medium, or a `.ktar` or `.kpack` file (`kdos-packs`, `medium`, `local`) | Composed from a KDOS pack into a box of its own; nothing is built |

Before an application is installed, its notice opens with the line from the third column. The rest
of the notice is that application's own case: the network it needs, a live session's memory, the
size estimate.

A catalogue row's proprietary mark is the last field of `kdos-appbox catalogue`'s answer. Because
the mark comes from that one answer, `kdos app` and Discover cannot disagree about it.

**An application offered more than one way** is one page with a source picker. A port the binary
host holds is two resources, Prebuilt and Built from source, that share one AppStream id. (AppStream
is the freedesktop standard for describing software to a software centre, and the id is the name
that identifies one application in it.) The picker lists first the one that `install =` in
`/etc/kdos/update.conf` prefers. That is Prebuilt unless the setting says to build; see
[Prebuilt or built here](#prebuilt-or-built-here).

A native application never shares its page with a boxed copy, for two reasons. The catalogue never
carries a box of a program a port provides: `imageset.py --check` refuses an app row named after a
port. And the Debian lane leaves out every application the host has.

**The confirmation repeats it.** Before a port's install asks for the password, it asks a question
that names the program, its label and what the dry run will do: "**Kate** (Prebuilt): Installs 3
packages; downloads 41 MB." A plan that both downloads and builds reads "Installs 12 prebuilt and
builds 2 from source". Those are the words `kdos update install --dry-run` prints on its `method`
line.

A Box app · Proprietary row, or a set with one, asks before anything is downloaded. The question
carries its label, its line and the licence its `about` row names. KDOS hosts none of its bytes.
Its notice, above Install, opens with the label's line and goes on: "It is downloaded from
<publisher> onto this computer under <publisher>'s licence, which installing accepts; KDOS does not
host or redistribute it." The publisher is the `about` row's author, or else the application's
name. The licence list on the page shows the licence as proprietary, with a link to the terms.

**By how it installs** is a category with a page per label: Prebuilt, Built from source, Box apps
(Box app and Box app · Proprietary), Proprietary box apps and Packs.

- A page lists applications only, never the runtimes, libraries and add-ons the same lanes carry.
- A port is listed under the twin that names its method, whichever one `install =` prefers
  elsewhere.
- A Debian application no catalogue row names is on Box apps only once its box exists. The rest of
  that lane is found by search.

### Settings KDOS gives Discover

KDOS ships Discover with a few defaults of its own. They are in the configuration file
`/usr/share/kdos/xdg/discoverrc`, which sets four things:

- `[ResourcesModel] currentApplicationBackend=kdos-backend`: when more than one source could
  install an application, the KDOS backend is the default. A choice you make in Discover's settings
  is saved in `~/.config/discoverrc`, and your choice wins.
- `[DiscoverUI] appsListPageSorting=256`: a category lists by name. Discover's own default sorts by
  the number of reviews, and no KDOS source has reviews. A search always lists by relevance whatever
  this key says, because Discover sets that order for every search and never stores it. The
  Installed page sorts by `installedPageSorting`, which Discover's own default leaves at name.
- `[Software] FetchOdrsRatings=false`: Discover stays off the ratings server
  ([below](#nothing-downloads-on-its-own)).
- `[Software] UseOfflineUpdates=false`: Discover installs nothing as an offline update at the next
  boot. A system update goes into the other root slot instead
  ([below](#system-updates)).

### Search order

The KDOS backend ranks each search result itself. A result can match in several ways, and it takes
the best rank it earns. Highest first:

| Rank | The result… |
|---|---|
| 1 | has the search term as its whole name |
| 2 | has a keyword or component name that is the whole term (for a term that names no category) |
| 3 | belongs to the category the term stands for, raised when its summary says a word for that category and again when its name holds the term |
| 4 | has a keyword that is the whole term, for a term that names a category, on a program outside that category |
| 5 | has a name that starts with the term |
| 6 | has a name that holds the term as a whole word |
| 7 | has a name that holds the term anywhere |
| 8 | has a package name that holds the term |
| 9 | has a keyword that holds the term |
| 10 | has a summary that holds the term |

Some search terms stand for a whole category of application. The terms, and the category each
stands for, are:

- `browser` and `web` (WebBrowser);
- `mail`, `email` and `e-mail` (Email);
- `office` (Office);
- `terminal` (TerminalEmulator);
- `editor` (TextEditor);
- `chat` (InstantMessaging and Chat);
- `music` (Music and Audio);
- `video` (Video);
- `game` and `games` (Game).

Four searches show the effect:

- "browser" lists the web browsers before AT-SPI Browser.
- "chrome" lists Chromium, whose keyword it is, before mkchromecast.
- "mail" lists the mail clients (KMail, Thunderbird, Claws Mail) ahead of the tools that only file
  themselves under Email, such as Account Wizard and KTnef.
- "video" lists the video players and editors ahead of Qt V4L2 test Utility, which carries the
  keyword but files itself under AudioVideo alone.

Several rules decide what counts as a member of the category. In these rules, the *head* of a
summary is the words before the summary's first "for", "with" or "to".

- **A catalogue row or a pack names one main category**, such as Network rather than WebBrowser. For
  one of those, a summary that says a word for the category counts as the category, raise and all:
  Surf's "Simple web browser" lists with the web browsers.
- **An application filed under AudioVideo with a narrower category the term does not name**
  (AudioVideoEditing, Player, Recorder) counts as a Video or Music application when the head of its
  summary says the word. Kdenlive's "Video editor" and Dragon Player's "Play video files" list with
  the video players.
- **Any other application that says what the category's programs handle** (mail, chat, music,
  games) in the head of its summary takes the category's base rank. That puts it level with the
  members that do not say the word, below those that both file themselves there and say it, and
  above every name, keyword or summary match. Kontact is filed under Office alone, but its summary
  is "Handle all your emails", so it lists with the mail applications, ahead of KMail Import Wizard
  (a name match) and gLabels (its "mail merge" keyword). SieveEditor, "Editor for email filter
  Sieve scripts", does not.
- **The words for browsers, editors, terminals, video and office get no such stand-in**, because
  they also describe other programs. "browser" does not list CUPS's "CUPS Web Interface" among the
  browsers, nor "video" Chocolate Doom Setup's "Controls, sound, video and network settings".

Some results are placed lower on purpose:

- **A Debian build in a box** takes the category's base rank with neither raise, so every native
  application of the category that says the word lists above Light Video or OpenShot.
- **A program that runs only in a terminal** (category `ConsoleOnly`, or an AppStream console
  application) takes its keyword and category ranks below every name match. "mail" lists the mail
  clients that draw a window ahead of aerc, while "aerc" still lists aerc first.
  `kdos-discover-catalog` writes `ConsoleOnly` into the component of any desktop entry that sets
  `Terminal=true`, so w3m and Lagrange list after the graphical browsers. (A desktop entry is the
  `.desktop` file that describes a program to the application menu.)
- **An accessory** is a program whose summary head calls it a notification, notifier, notify, tray
  icon, daemon, applet, indicator, gateway, plugin, thumbnailer or thumbnail generator. A client *for* a
  daemon is not one: Ymuse, a "client for Music Player Daemon", is a music player. An accessory
  takes its keyword and category ranks below every application of the category and above a name
  that starts with the term. So "mail" lists Evolution, Geary and Thunderbird ahead of Mailnag and
  Birdtray, "video" lists FFmpeg Thumbnailer after the video applications, and "mailnag" still lists
  Mailnag first.
- **Media plumbing** takes the same place, for "video" and "music" only. An application filed under
  both Audio and Video names no medium. The head of its summary has to say the term's word,
  "media" or "player", or it lists after every application of the category, Debian builds included.
  "video" lists qpwgraph, "A PipeWire Graph Qt GUI Interface", after the video applications and
  "music" after the music players, while mpv and SMPlayer, each a "media player", stay with the
  players.

Discover adds its own relevance terms on top: one for how close the name is to the search, and one
for a name that holds it. The backend scales its rank so that the rank always decides the order.
Discover's name terms, and then the name itself, only order results of the same rank.

Within one rank, the binary host's ports and packs list before a Debian build. The backend adds
half a rank step to every result except a Debian package. That is more than Discover's name terms
and less than a step.

### Ratings, the Home page and application pages

This section covers three parts of Discover that depend on data KDOS does or does not have:
ratings, the Home page's featured applications, and what an application's page shows.

**Ratings.** No source on KDOS has ratings or reviews. The `discover` port's
`ratings-need-reviews.patch` shows an application's rating row and its Reviews section, with Write
a Review, only for a resource whose backend has a reviews backend. The same patch leaves the Home
page's Highest-Rated Games and Highest-Rated Developer Tools rows empty when the current
application backend has none.

**The Home page.** On KDOS the Home page is therefore Editor's Choice alone: the eight entries of
`featured.json`.

- Five native ports lead it: Krita, darktable, Inkscape, OBS Studio and Endless Sky. Each is a
  `kdos-backend://port/<name>` link to the binary host's prebuilt package.
- Three boxed catalogue applications follow: VSCodium, Meld and Siril.

A port's card appears once the binary host's catalogue has been read, which needs the network once.
Offline, the Home page shows the boxed three. Two kinds of application are not featured:

- a port that `ports/base` names, because every machine already has it installed;
- a boxed application that duplicates one the base system carries.

**A catalogue application's page** shows:

- **Icon.** An application not yet installed is drawn with the first of these that exists:
  1. the 64×64 icon Debian's catalogue carries for its component, from
     `/usr/share/swcatalog/icons/debian-trixie-main/64x64`, which the `debian-dep11` port installs;
  2. the stock icon the component names, when the host's icon theme has it;
  3. its category's icon (Graphics' is `kcolorchooser`).
- **Author, licence and description** come from its package's Debian component. The author is the
  component's developer, else its project group, so Okteta reads "KDE". A package with
  several components, as paraview has, takes the one with a licence, then a developer or project
  group, then a description, and of equals the first.

**What makes an entry fit to feature.** The featured entries are applications whose data gives them
an icon of their own or their category's, an author, a licence and a description. A port's data
comes from its metainfo (the AppStream file an application ships to describe itself), carried in
the binary host's catalogue with its icon embedded. A boxed application's comes from its Debian
component or `about` row. The colour wheel, KColorChooser's own icon, is not one a featured card
borrows.

Two backend tests hold this. They run over the shipped `featured.json` and catalogue, and a binary
host catalogue that mirrors the release's entries for the featured ports:

- `featuredIcons` fails when an entry is neither a port nor a catalogue application, when a port
  follows a boxed entry or is one `ports/base` names, or when an entry would draw `kcolorchooser` or
  `applications-other`.
- `featuredComplete` fails when an entry's page would lack an author, a licence or a description,
  or its summary repeats its name.

Blender's metainfo names no developer and VLC's summary repeats its name, which is why neither is
featured.

**Only the expected backends.** The build of the `discover` port fails unless
`/usr/lib/qt6/plugins/discover/` holds exactly the fwupd and sysupdate1 backends. A stock backend
that appears or goes missing therefore stops the build instead of changing what Discover offers.

## The KDOS backend

The KDOS backend is the plug-in that lists ports, packs and boxes in Discover and installs and
removes them. This section is for readers who want to know how it works or who are changing it. It
covers the files the backend ships, where it gets its answers, how an install or a removal runs,
and how the Debian and host-software lanes behave.

The `kdos-discover` port installs these files:

| File | What it is |
|---|---|
| `/usr/lib/qt6/plugins/discover/kdos-backend.so` | The backend: the origins above |
| `/usr/lib/qt6/plugins/discover-notifier/KdosNotifier.so` | The tray notifier for system updates ([below](#the-update-notifier)) |
| `/usr/bin/kdos-discover-catalog` | The catalogue writer ([below](#host-software)): writes `/usr/share/swcatalog/xml/kdos-ports.xml`, the AppStream catalogue of the installed ports, from kpkg's manifests; and, at the image build, `kdos-debian-exclude.xml`, which takes the Debian applications `debian-exclude` names out of the AppStream pool |
| `/usr/libexec/kdos-discover/kdos-ports-helper` | The root step of installing host software prebuilt, and of removing it ([below](#host-software)) |
| `/usr/libexec/kdos-discover/kdos-ports-builder` | The root step of building host software on this computer and installing it |
| `/usr/share/polkit-1/actions/io.kdos.ports.policy` | The polkit actions the two helpers run under ([below](#host-software)) |

It also:

- points Discover's featured list at `/usr/share/kdos/discover/featured.json`, through
  `/usr/share/discover/featuredurlrc`;
- ships the Debian lane's exclusion list, `/usr/share/kdos/discover/debian-exclude`
  ([below](#debian-applications));
- defines the MIME types `application/vnd.kdos.ktar` and `application/vnd.kdos.kpack`, and installs
  a hidden desktop entry that opens both in Discover. (A MIME type is the name of a file format,
  which the desktop uses to choose the program that opens a file.)

### Where each answer comes from

The backend keeps no database of its own. Every answer comes from the tool that owns it. The
backend asks each tool at every refresh, and **Refresh** on Discover's Updates page is the same
refresh.

| Question | Asked of |
|---|---|
| What the catalogue offers, and what is installed | `kdos-appbox catalogue` |
| Which boxes the store built are out of date | `kdos-appbox catalogue --updates` |
| What each box is made of | `kdos-box list --json`, a JSON array |
| What the pack store and the medium hold | the [kdos-packd](daemons.md#kdos-packd) socket |
| Which ports are installed | `kpkg list --json`, each described by its `kdos-ports.xml` component |
| Which ports the binary host offers | `/var/lib/kdos/binhost/swcatalog/xml/kdos-binhost.xml`, read again at every refresh |
| The boxed applications chosen in the installer, which it records and never builds | `/var/lib/kdos/apps-pending` |
| What a box is allowed | `kdos-box profile <box>`, asked only when its page opens |
| A Debian application's description and categories | the DEP-11 catalogue (Debian's AppStream data), through the libappstream library |

kpkg, the package manager, is the authority on which ports are installed. `kdos-ports.xml` only
describes them. Suppose the catalogue names a package that `kpkg list --json` does not list, such
as one taken off with `kpkg remove`, which leaves the catalogue as it was. That package is not
installed, so the binary host's catalogue offers it again. Only when kpkg does not answer, failing
or printing no package list, does the catalogue's own version stand for the installed one.

**Runs in a box.** An installed application's page carries a "Runs in a box" group for each
resource that has a box. It shows:

- the box;
- what it is made from: a pack by its name, or "Debian packages, built on this computer";
- whether it is running, stopped, or "Made at its first start" for a box whose container does not
  exist yet;
- its colour, or "Neutral" for a box with no accent, whose title bar is the neutral one;
- whether it keeps its files.

A link opens the box in System Settings' [Boxes](kdos-settings.md#boxes) page. An application that
is not installed shows no box group, whatever box profile is left behind, and is not on the Boxes
page.

A store box is created with its container at install. So when `kdos-box list` reports a box as
`not created` over its own image, `image:kdos/<name>`, that box is the profile an uninstall keeps.
The backend counts it as no box, and offers the Debian application it belonged to for install
again.

**Ids and links.** Each resource has an `appstreamId` of its own, because Discover's lists keep only
the first of several resources that share one. A host port has its component's id. Every other
resource has an id made from its lane and its id under `io.kdos.`, which no link names. Its link
stays `kdos-backend://<lane>/<id>`, the form the featured list uses.

**Categories.** Beside the stock categories the backend adds:

- **Groups**, **By how it installs** ([above](#how-each-application-installs)) and **Add-ons**;
- **Boxes**, while at least one box exists;
- **Selected during install**, there only while `/var/lib/kdos/apps-pending` names something. It
  holds the applications and groups chosen in the installer, which records them and builds none.
  Each can be installed from there. The command `kdos app install --pending` builds them all from a
  terminal and removes the file after a run with no failure, and the category goes with it.
  `kdos-notice` points at this category ([The Plasma shell](plasma-shell.md#kdos-notice)).

**Groups.** The catalogue's [groups](../06-reference/glossary.md#group) and the native groups of
`/ports/groups` are one list
([Groups](../02-user-guide/applications.md#groups)). Each group is one page under Groups, named by
its title, such as *Graphics, photos and 3D*. A group both files name is one page: its ports,
Prebuilt or Built from source, beside its boxed applications, each with its label.

The backend reads `/ports/groups` once, as it reads the catalogue. A member can be a meta port,
which is a recipe with no `source =` whose `build.sh` runs no command, such as `kde-gear-games`. A
port with no source whose `build.sh` writes files, such as `noto-cjk-prefer-zh`, is a member of its
own. The backend replaces a meta port by
the ports it depends on, read from the recipes beside the file as the installer reads them. A port
is on the page of every group that installs it. `$KDOS_GROUPS` names another file, for a test.

A group with boxed members also has a set: a resource named after the group, such as *Office set*,
on the same page, which installs that group's boxed applications.

- **What it runs.** `kdos-appbox install <group>`, which builds every member from Debian packages,
  or a `deb` row from its publisher's own release, whatever packs the members have.
- **Origin and label.** Because it builds, a set's origin is `kdos-store` and its label is Box app,
  or Box app · Proprietary when a member is.
- **Notice.** It says the set builds the members one after another and needs a network connection.
  It names the publishers' own `.deb` releases when a member is a `deb` row.
- **Author and licences.** Its author is KDOS. Its licences are those its members' pages show,
  joined as `(<one>) AND (<other>)`. A member with no licence of its own adds none, and a set none
  of whose members has one shows no licence.

The backend has no resource that installs a native group's ports in one step. A native group is
installed with `sudo kdos update install <group>` or in the installer; Discover installs each of its
ports from its own page ([Native groups](../02-user-guide/applications.md#native-groups)).

**`appstream://` links.** KRunner's software results and other programs hand Discover
`appstream://` links. Such a link opens the KDOS resource with that component id. For an
application only Debian's catalogue knows, it opens the catalogue row that application is, when
there is one (see [Debian applications](#debian-applications)), and otherwise the Debian lane's
resource.

A link is answered once the backend has read the machine, and an `appstream://` link once the
AppStream pool has loaded as well. So when Discover is started on a link, or with its featured list
cached, it opens the application rather than "No entry". An id the pool does not hold as written
is looked up among Debian's desktop applications case-folded and without a trailing `.desktop`:
the link's id is the URL's host, which Qt lowercases, and Debian's catalogue keeps legacy ids such
as `org.gnome.SwellFoop.desktop`, so `appstream://org.gnome.SwellFoop` opens Swell Foop.

### Installing and removing

This section follows what happens after you press Install, Remove or Update on a boxed application,
a pack or a box. Host ports have their own section, [Host software](#host-software).

An install or a removal is a list of argument vectors and kdos-packd requests. An argument vector is
a program name and its arguments passed as separate strings, so no shell ever interprets them. The
list runs as one transaction, and only one transaction runs at a time.

**What reaches the network.** A catalogue row whose pack is already in the store or on the medium
becomes a box over that pack, offline. Only a row with no pack anywhere is built by the store lane,
which downloads from the Debian archive, and the resource says so before it starts.

A step that downloads is refused before it starts whenever Qt's network information reports
anything but online. A network with no route out, or NetworkManager with networking switched off,
counts as offline. The reason given is "it needs a network connection, and this computer is
offline". Discover opens with no warning of its own about the network, because an offline medium
needs none: the `discover` port's `no-offline-sheet.patch` takes out upstream's.

A prebuilt port's install downloads unless every package of the cached binary-host index is on this
computer. The backend reads the index's `ORIGIN` and `INDEX` in `/var/lib/kdos/binhost` with its
catalogue: when each `binhost/` file there resolves to a `file://` URL, the install reaches no
network and runs offline. That is the [offline media](../03-architecture/packaging.md#the-offline-media),
the full offline ISO and a mounted stick with the application volumes, and any directory or stick
`binhost =` names. A published release's index names its GitHub releases, so a copy of it on a stick
still downloads. A port built from source always downloads its sources.

When a prebuilt install is refused for want of a network, the reason goes on to name the offline
way: a stick with this release's application volumes, or its offline ISO, opened in the file
manager, then **Refresh** on the Updates page. Refresh fetches the index again, which is what finds
the stick. A stick opened since the last fetch is looked at whenever that was
([kdos-sysupdated](daemons.md#kdos-sysupdated)).

**Updates.** An installed catalogue application whose box the store built is listed with the
updates when `kdos-appbox catalogue --updates` names it. That happens when its image was built from
a catalogue row, a runtime under it or a Debian snapshot other than the ones the catalogue describes
now.

- **Versions.** Its installed and available versions are the first twelve characters of the image's
  digest and of the one the catalogue gives it now (`-` for an image built with none). A digest is
  a hash that identifies the image's exact content.
- **Notice.** It says that updating builds the application again on this computer, which needs a
  network, closes a running copy and keeps the box's settings and files.
- **What runs.** Updating it runs `kdos-appbox update <id>`, metered like an install by its chain's
  rows and the closing `==> <id> updated` line.

Two cases do not appear among the updates. An application whose download follows its publisher's
newest release is not listed for a newer release, which no digest can show; `kdos app update <id>`
fetches it again. A Debian-lane box is not listed; `kdos app update deb:<package>` updates it. See
[kdos-appbox](kdos-appbox.md#update).

**Data rows.** A data row is offered only while its pack is in the store or on the medium.
kdos-packd [grafts](../06-reference/glossary.md#graft) a data pack where its program looks (`graft`
and `boxgraft` rows), and a data row the store built would be an image nothing reads. One the store
already built stays listed, so it can be removed.

**Sizes.** The size a store-lane row shows is an estimate. It is the catalogue's size of the
application, plus the measured size of each base and runtime row up its chain whose image this
machine has not built yet, as `kdos-appbox catalogue --chain` reports them. A set counts each such
row once, however many of its applications sit on it, and the notice says the size is an estimate
that counts those rows. A size nobody knows, such as an installed host port's, is not shown.

**When it fails.** The application's page shows an error notice, "<Name> was not installed:
<reason>" or "<Name> was not removed: <reason>". It stays through the refresh after it, until the
next install or removal of that resource starts. Discover's own dialog says only "Please try again
later", with the same reason behind See Technical Details. The reason is the failed tool's last
standard-error lines (standard error is the stream a program writes its error messages to), each a
clause, joined with "; ".

- The two root helpers ([Host software](#host-software)) run `kdos update` under
  `KDOS_UPDATE_FRONT=discover`, so a download that is cut off ends "nothing was installed —
  pressing Install again continues the download", and pressing Install again asks the server for
  the rest.
- `kdos-ports-builder` copies every line the run prints, on the stream it came on, into
  `/var/log/kdos-build/<port>.log` (mode 0644, under a 0755 directory, so the session user can read
  it) and names that file in `KDOS_UPDATE_LOG`. A failed build's reason ends "the build's log is in
  /var/log/kdos-build/<port>.log", since the build's own output is shown nowhere and its work
  directory is removed. The next build of the port replaces the file, and a build that succeeds
  removes it.

**Removing a boxed application** stops the box first and then removes it. The order matters because
a box stays up for a while after its application's last window closes, and `kdos-box remove`
refuses a running one.

**Removing a box** of the `kdos-boxes` origin, one no application accounts for, asks first, before
anything runs: "Remove the box <name>?". The question says what goes and what stays:

- The container goes, with every package installed in it, its profile and every launcher exported
  from it.
- The files in the home folder stay. For a box made over a pack, its writable layer, snapshots and
  private home in `~/.local/share/kdos/boxes/<name>` stay too.

Cancel leaves the box as it was. Proceed runs `kdos-box stop` and `kdos-box remove <name> --purge`.
How a box is built and launched is in [kdos-appbox](kdos-appbox.md), and the pack store in
[Packs and boxes](../03-architecture/packs-and-boxes.md).

**Opening a set or pack file.** You can open a `.ktar` set or a `.kpack` from Dolphin, from the
stick offer of [kded-kdos](plasma-shell.md#kded-kdos) or from KRunner's medium rows. It opens in
Discover through the hidden desktop entry, and the backend imports it offline and verifies every
pack. Four kinds of file open as a page that installs nothing. The backend reports each as
`Broken`, and its Install button is greyed out:

- A tar whose `SELECTION` names no application opens as a page that says "This file is not a KDOS
  set.".
- A `.ktar` that is no readable tar, a file shorter than one 512-byte tar block included, opens as
  one that says "This file is not a readable .ktar archive.".
- A file `kdos-pack extract-meta` cannot read opens as one that says "This file is not a KDOS
  pack, or it is damaged.".
- A pack `kdos-pack extract-meta` reads but `kdos-pack verify` refuses, because its payload or its
  signature does not verify, opens under its own name, with a notice that says "kdos-pack refused
  this file".

Upstream Discover labels the button of a `Broken` resource "Loading…".
`broken-install-label.patch` makes it read Install, so the page does not promise a result that
never comes.

### Debian applications

Beyond the catalogue's own rows, Discover can offer the desktop applications of Debian, each built
into a box on request. This section says where that list comes from, which applications it leaves
out and why, and how such an application is shown and launched.

The `kdos-store` origin lists Debian desktop applications from the DEP-11 (Debian's AppStream)
catalogue. The `debian-dep11` port installs it at
`/usr/share/swcatalog/yaml/debian-trixie-main.yml.gz`, a dated snapshot of Debian trixie's `main`.
The catalogue holds thousands of applications, so the backend makes a resource for one only when a
search or a category asks for it, or when its box exists.

**Search.** A search offers a Debian application only when every word of the query, case-folded,
occurs in its name, its component id, its package name or one of its keywords. (Case-folded means
compared without regard to capital letters.) AppStream's own search also matches summaries and
descriptions, which over thousands of applications answers almost any query. A search or a
category that reaches the Debian lane is answered once the AppStream pool has loaded, which takes a
few seconds after Discover starts: Discover asks once, so an answer given before then would hold
the host's applications alone.

**Install.** Installing one runs `kdos-appbox install deb:<package>`, which builds a box named
`deb.<package>` (each `+` in the package name spelled `_`). The backend reads that name back to
tell that the application is installed.

**What is never offered in a box.** The Debian lane leaves out an application that a host port or
a catalogue row already provides, and one the exclusion list names. A Debian application is left
out of every search, category and `appstream://` link when any of these holds:

1. **A host port is the same application by id.** Its component id or desktop-id launchable (the
   desktop entry a component names as the one that starts it) matches a component of the installed
   ports' catalogue `kdos-ports.xml` or of the binary host's
   `/var/lib/kdos/binhost/swcatalog/xml/kdos-binhost.xml`, compared without a trailing `.desktop`.
   With the binary-host index fetched, LibreOffice and Filelight are therefore offered only
   natively.
2. **A host port is the same application by name and origin.** It has the name of a desktop
   application in either catalogue, case-folded, in the session's language, *and* either:
   - the same homepage host, without `www.`, or
   - a package stem of four letters or more that begins the other's or is begun by it. The stem
     is the package name's leading run of ASCII letters.

   On a code-hosting site or an application directory such as `github.com`, `sourceforge.net` or
   `apps.kde.org`, the homepage comparison uses the host and the first two segments of the path, so
   two programs called Notes on `github.com` stay apart.

   Debian's Schism Tracker (`schism`) is the `schismtracker` port and Debian's MuseScore 3
   (`musescore3`) the `musescore` port, and an `appstream://` link to either opens the port. The same
   name alone is not enough, so GNOME Calculator is still offered in a box beside Kalk.

   The rule has two costs. A Debian build of another major version of a port's program is not
   offered while the port is. And a pair whose name only one catalogue translates is not caught and
   is offered twice.
3. **A catalogue row covers it.** Either a catalogue row names its package, or it has a catalogue
   application's name, case-folded, and one of these: the same homepage host as the row's `about`
   homepage, or a package stem that begins, or is begun by, the stem of one of the row's packages.

   A row packs its program with what the program needs, and Debian may list the program by a
   package the row does not name, as `supercollider-ide` beside the `app.sonicpi` row's
   `supercollider`. A search, a category and an `appstream://` link all give the row instead.
   GNUstep's Chess (`chess.app`) is a different program from the `app.gnome-chess` row of the same
   name and stays offered.
4. **`/usr/share/kdos/discover/debian-exclude` names its package**, one package a line. Each is a
   program that cannot do its job from a box on KWin's Wayland session, or whose job belongs to a
   Debian system:
   - KMag and KMouseTool, which work only on an X server's own screen;
   - firewall front ends such as Firewall Configuration and Gufw, which configure a firewall daemon
     the host does not run (the host's packet filter is set from the
     [Firewall](kdos-settings.md#firewall) page);
   - Synaptic and GNOME Software, which manage a Debian system's packages; and Install Debian
     (Calamares), Configure-Debian, GkDebconf, G Alternatives, Debian Reference and reportbug's
     window, which install, reconfigure and document Debian and report bugs against it;
   - programs that talk to a daemon on the system bus, which no box can reach: the NetworkManager
     connection editor, GNOME Firmware (fwupd), GNOME Power Statistics (UPower), CoreCtrl (a root
     helper through polkit), and GNOME's and MATE's settings panels;
   - programs that need the host's disks: GParted, Disks, Timeshift and the USB image writer
     mintstick.

A box already made for an excluded application stays listed, so it can be removed.

The image build also writes `/usr/share/swcatalog/xml/kdos-debian-exclude.xml`. It holds a
`remove-component` merge for each `debian-exclude` application whose id no host port has. The
condition is there because a merge removes every component of its id, so Discover, GParted and
Disks, which the host ships, keep theirs. The file takes those applications out of every AppStream
pool on the machine. KRunner's software results read the pool directly, and without the file would
offer, as "Get …", an application this lane refuses.

**Text.** A Debian application's name, summary and description are libappstream's pick for the
session's locale: its own locale (`en_US`, then `en`), else the catalogue's untagged `C` text. The
untagged text is in whatever language the application's desktop entry or metainfo gave its untagged
key, so MystiQ Video Converter's summary reads in Spanish in an English session
([known gaps](../06-reference/known-gaps.md#a-debian-applications-summary-can-be-in-another-language)).

**Icons.** Debian's 64×64 icons are installed beside its catalogue, under
`/usr/share/swcatalog/icons/debian-trixie-main/64x64`, and its screenshots are not. A Debian
application shows the icon its component names there, else its stock icon when the host's icon
theme has it, otherwise the icon of its category, and no screenshot.

KRunner's and Kickoff's "Get …" results read the same AppStream pool and show the same icon. Those
results come from Plasma's own Software Center runner, which follows Discover's search rule above:
it offers an application only when every word of the query occurs in its name, id, package or
keywords. It offers none when an installed application or command is named exactly what was typed
(KCalc for `kcalc`, the `htop` command for `htop`). A fuzzy application match (KCalc for
`galculator`) does not hold it back.

A catalogue application with no AppStream icon shows its category's icon too. Every catalogue
category is a main desktop-entry category (AudioVideo, Development, Education, Game, Graphics,
Network, Office, Science, Settings, System or Utility), and each has an icon.

Once its box is installed, a catalogue application, a pack or a Debian application that would show
its category's icon shows something else instead: the `Icon=` of the launcher that
`kdos-appbox genlaunchers` wrote for its box, which is the icon Kickoff draws it by. That icon is
read from the user's hicolor theme when the loaded icon theme has not seen it (installed VSCodium
shows VSCodium's). A pack's own icon or a component's stays. hicolor is the fallback icon theme
that freedesktop desktops read when the chosen theme lacks an icon.

**Launch.** Launch on a boxed application starts, through
[KIO](../06-reference/glossary.md#kio), the launcher `genlaunchers` wrote for its box. Of a box's
several launchers it starts the box's own, as `kdos app launch` does: the one whose launcher id is
the box id, or whose name is the id less `app.`, compared without `-` and `_` (Sonic Pi's
`sonic-pi`, not the Pure Data that app.sonicpi also carries). A box with none of those starts its
first launcher in name order.

- A catalogue row whose `cmd` rows give host commands and whose box has no launcher, as G'MIC,
  GROMACS or mesa-utils, has no Launch button: its page says it is a command and names each one to
  type in a terminal.
- Launch on a row whose launcher is missing for any other reason says "<Name> has no launcher yet"
  and names `kdos-appbox genlaunchers --packs --user`.
- A program that exits as it starts gives no message: KIO's launcher job ends once the program has
  started.

### Host software

Host software is the ports: programs installed on the system itself rather than in a box. This
section explains how Discover lists them, installs them prebuilt or from source, decides which may
be removed, and asks for your password.

The `kdos-ports` origin lists the host software that is installed. More becomes available once
`kdos update fetch` has put the release's signed binary-host index and its catalogue in
`/var/lib/kdos/binhost`. Each of the two is taken where the release's signed
[release index](../03-architecture/packaging.md#the-release-index) says, and kept only with the
hash it gives. From then on, any port that catalogue lists can be installed, by either of two
origins:

| Origin | Labelled | Install runs, through `pkexec` | polkit action |
|---|---|---|---|
| `kdos-ports` | Prebuilt | `kdos-ports-helper install <port>`, which runs `kdos update install --prebuilt <port>` | `io.kdos.ports.install`: an administrator's password, kept for a while |
| `kdos-ports-source` | Built from source | `kdos-ports-builder install <port>`, which runs `kdos update install --source <port>` | `io.kdos.ports.build`: an administrator's password, asked every time |

Both helpers run through `pkexec`, the command of polkit that runs a program as root after polkit
has allowed it. polkit is the service that decides whether a user may do a privileged thing, and
it asks for a password where its rules say so. Each privileged operation it knows is called an
action.

**Where the install goes.** The page of a port not installed says so.

- On an installed system it goes into this version of the system, and the next system update keeps
  it (or, built here, builds it again).
- On the live medium it goes into the live session: "It runs from memory and is gone when the
  machine restarts; install KDOS to keep it."

The backend knows it is on the live medium by the test `kdos-bootctl` makes: `/` is an
[overlay](../06-reference/glossary.md#overlay) in `/proc/mounts`, or in the table `$KDOS_MOUNTS`
names.

#### Part of the system, or removable

Discover offers a Remove button only for a port you added yourself. A port the system came with, or
one that another package needs, has none.

**What is part of the system is decided by the world set.** `/var/lib/kdos/world` lists the packages
somebody installed on purpose. A package of the image has no line there, and `kdos update install`
of a port the image already carries writes none.

- An installed port is **part of the system** when it has no world line, when it is a package of
  the image, or when an installed package depends on it (as `kdos update removable` reads the
  dependency edges). It is updated with the system and has no Remove button. Its page says "Part of
  the KDOS system: it is updated with the system and is not removed on its own", or "Needed by
  <package>" for a world port something needs.
- A world port that is not of the image and that nothing installed depends on is **removable**,
  whatever brought it: LibreWolf installed from the binary host, or a port built here. Its page says
  "Installed on request. Removing it also takes out what it brought that nothing else installed
  needs."

The backend learns which is which at each refresh from `kdos update removable --json`, beside
`kpkg list --json`. When that answer does not come, every port is treated as part of the system.

**Removing a port** goes in two steps, so that you see what will be removed before you are asked
for a password:

1. Remove runs `kdos update remove --dry-run <port>` as the user. A dry run reports what the
   command would do and changes nothing. The dry run refuses without a password when the machine
   changed since the list was read. Its `remove <port>` line becomes Discover's question,
   "Remove?", with
   "**<Name>** is removed from this computer. Discover can install it again." When the dry run
   names N more `remove <pkg>` lines, it reads "**<Name>** is removed from this computer, with N
   packages it brought that nothing else needs. Discover can install it again." Output without the
   port's line fails the removal before the password.
2. Only a yes runs `kdos-ports-helper remove <port>` through `pkexec`, under `io.kdos.ports.remove`
   (an administrator's password, kept for a while). The helper runs `kdos update remove <port>` and
   then the catalogue writer again.

`kdos update remove` refuses a port that is not in the world set or that an installed package
needs. Otherwise it does two things:

- It removes the port with `kpkg remove`, and in the same way each package the install brought
  with it that nothing else installed needs. `kpkg remove` takes a package off the world set and
  the origin record too, so the next update does not bring it back.
- It then clears the downloaded files of every package not installed out of the binhost cache (see
  [Removing a port](../02-user-guide/applications.md#removing-a-port)).

Both resources of an installed port offer Remove and remove the same package by the same steps. One
not installed has nothing to remove.

#### How a port is listed

A package can ship several AppStream components, for example one for each program in it. Discover
shows a port as one resource per package, so the backend lists it by its best component. The order
of preference is:

1. a desktop application, then a console application, then any other kind;
2. one from the package's own metainfo (with a description) before one read from a bare desktop
   entry;
3. one with an icon;
4. the shortest name;
5. the first in the catalogue.

In this list and below, a *bare desktop entry* is a component read from a `.desktop` file alone,
with no metainfo file behind it.

**A suite is named by its face.** A package that is a suite of several applications is listed under
the suite's name, not under one of its applications. The rule applies when the package's
shortest-named application is a bare desktop entry whose name begins the chosen component's name,
as LibreOffice's start centre "LibreOffice" begins "LibreOffice Base". Then:

- The port takes that entry's name, icon and launchable, and the chosen metainfo's licence,
  developer, categories and links.
- Its description is written for the suite: "The suite holds:" and then each of the package's
  metainfo applications in catalogue order, by its name less the suite's and its summary
  ("Writer: …", "Calc: …"). Any one application's description would describe that application under
  the suite's name.
- The entry's own summary is not repeated in the description, because Discover shows the summary as
  the heading above the description.

LibreOffice is therefore listed as "LibreOffice", with The Document Foundation, MPL-2.0 and a page
that lists each application the package ships metainfo for (Writer, Calc, Impress, Draw and Base),
not as one of its applications. Any other bare entry leaves the chosen component as it is, so a
package's minor tool never names it.

The other components still lead to the port. An `appstream://` link to another of its components,
such as LibreOffice Writer, opens the same port. A search finds the port by the name or a keyword
of any of its package's components, so "writer" lists LibreOffice.

**How the catalogue writer fills gaps.** Where the data a package ships has a gap,
`kdos-discover-catalog` repairs the component in these ways:

- **Launchable.** A launchable names the desktop entry that starts the application. A metainfo
  component may have no desktop-id launchable, or one naming only entries its package does not
  install (Audacity's `audacity.desktop`). The writer makes such a component launch one of these:
  - `usr/share/applications/<id>` (or `<id>.desktop`), or an entry it names in another case,
    when its package owns that entry;
  - the package's one desktop entry, when the package has one metainfo (Viking's).

  The writer adds that entry to its launchable and, where the metainfo names none, the entry's icon
  and categories. The entry is not written again as a component of its own. Discover launches the
  first of a component's entries that is installed.
- **Licence and homepage.** A component with no `<project_license>` takes its recipe's `license =`
  as written, an SPDX expression (SPDX is the standard list of short licence names). One with no
  homepage `<url>` takes its recipe's `homepage =`. Both are read from the first `kpkgbuild` of the
  port under `/ports/core`, `/ports/src` or `/kdos/src` in the root it describes (the `70_image`
  chroot binds the build's ports tree at `/ports` and the repository at `/kdos`). So every bare
  desktop entry, `htop`'s among them, shows its recipe's licence, "Licenses:
  GPL-2.0-or-later" and the like.
- **Name and summary.** A component with no untranslated name takes its desktop entry's `Name` (the
  bare entry itself, or the first entry a metainfo component launches). One with no summary takes
  that entry's `Comment`, else a `GenericName` that is not its name compared without case, else the
  recipe's `description =`. So every row of a Discover list has a summary line under its name:
  Contact Theme Editor reads "Theme editors for KMail message headers and KAddressBook contact views
  and printouts" and QMapShack "GPS device mapping utility".
- **Bare-entry mark.** The writer marks each component read from a bare desktop entry with the
  custom value `KDOS::BareEntry=1` and gives no other component the key. In a catalogue with any
  such value, the mark alone is how the backend tells a suite's face from the package's metainfo
  applications. A licence tells nothing, since every component carries its recipe's.

  A catalogue can have no mark anywhere: an older release's binhost catalogue, which a fresh
  machine reads until its own release's catalogue is fetched. The backend reads such a catalogue by
  what a desktop entry lacks. A desktop application whose id is a `.desktop` name and which has no
  description is a bare entry, since the desktop-entry reader writes none. Such a catalogue still
  lists LibreOffice as the suite and names each of its metainfo applications once, beside the bare
  entries of the same ids it also holds.

**Author.** The author comes only from a metainfo file the package installs: its developer's name,
else its project group (a KDE module's `<project_group>KDE</project_group>` reads "KDE"). A recipe
names no author, and a port without either shows "Unknown author". A port whose source carries no
metainfo writes its own in `build.sh` when Discover should name its developer. LibreWolf's does,
with `usr/share/metainfo/librewolf.metainfo.xml` under the id `librewolf.desktop`.

**Where it is filed.** The component's AppStream kind sets where Discover lists the port:

- `addon` under Add-ons;
- `desktop-application` (or no kind) under Applications;
- a console application or any other kind under Application Support, as a technical package.

A desktop application with no category at all is filed under Other, so the All Applications page,
which matches by category, lists it and a search finds it.

**Icons.** A port the binary host offers carries its icon in the binhost's catalogue, so that an
application not yet installed shows its own icon. The icon is stored as base64 (binary data written
as text) in the custom value `KDOS::IconData`, never over 32 KiB.

The writer takes the icon its metainfo names, else the `Icon=` of the desktop entry it launches,
whichever package installs that entry. It looks in this order: the hicolor theme at 64x64, then
48x48, then scalable, then a larger PNG scaled to 64x64, then a smaller one, then
`/usr/share/pixmaps`. Discover writes the icon to `~/.cache/kdos-discover/icons` and draws it.

An installed application whose stock icon the loaded icon theme does not find, as for one Discover
has just installed, is drawn from that icon's file in hicolor or `/usr/share/pixmaps`.

A port whose icon the theme does not have and that carries none (for instance one whose only icon
is an SVG over 32 KiB in its own uninstalled package) shows:

| Kind | Icon |
|---|---|
| Console application | `utilities-terminal` |
| Add-on | `preferences-plugin` |
| Application | its first category's icon |
| Generic component, such as libfprint or pcscd | its category's icon, else `application-x-sharedlib` |
| Service | its category's icon, else `preferences-system-services` |
| Driver or firmware | its category's icon, else `hwinfo` |
| Font | its category's icon, else `preferences-desktop-font` |

The Graphics category's icon is `kcolorchooser`, KColorChooser's colour wheel, in breeze and
breeze-dark alike. The other candidates would not do: Breeze's `applications-graphics` is a plain
sphere and `image-x-generic` a file-type placeholder, and either reads as a missing icon in a list.

#### Prebuilt or built here

A port can reach your machine in two ways: as a ready-made package from the binary host, or
compiled on your computer from its source. Discover offers both for every port the binary host
holds.

Each such port is two resources with one AppStream id, installed or not:
`kdos-backend://port/<id>` and `kdos-backend://port-source/<id>`. Discover lists one application and
offers both origins in its source picker. This page calls the two resources twins.

The built-here twin of an installed port carries the port's state, installed version, notice and
Remove, and a list leaves it out, so an installed port is one row, labelled Prebuilt. Both twins
stay because Discover's application page keeps the most sources it has seen while it is open. A
twin that left with the install would leave the page, after a removal, with one source and no
source picker.

**The origin Discover opens follows `install =`** in `/etc/kdos/update.conf`. That setting is the
[route](../06-reference/glossary.md#route) that System Settings › System Versions sets and
`kdos update install` takes at a terminal. Under `install = source` it is the built-here resource,
otherwise the prebuilt one. How the choice shows depends on where you look:

- **A search or a category** lists only the preferred one, or the binary host's once the port is
  installed. Discover keeps one resource per AppStream id in a list, and which of two equal ones
  survives is not a backend's to decide.
- **The application's link** answers both, preferred first. Discover opens the first resource a
  link answers and fills the source picker from the same link.
- **A list browsed by origin** lists every resource of that origin, and a page of By how it
  installs every resource of its method.

The file is read at every search, so a change on the settings page shows in the next list.

The two routes:

- **Prebuilt** downloads the port and every package it lacks from the binary host and checks each
  against the signed index.
- **Built here** fetches the port's sources and builds it from its recipe, which can take minutes or
  hours. Each dependency the machine lacks is downloaded prebuilt or built too, as `build-deps =` in
  `/etc/kdos/update.conf` says. The builder passes `--build-deps=` to `kdos update install` only
  when it is given one.

Either route keeps two records and then refreshes the catalogue:

- It records each package's route in `/var/lib/kdos/origin`, so the next update takes it the same
  way.
- It adds the port to `/var/lib/kdos/world`, so the next update keeps it.
- Then the helper writes `kdos-ports.xml` again.

Both routes download, and each resource says so. The routes are described in
[The kdos command](kdos-command.md#install-routes-and-groups).

**Why two helper programs.** An install changes the system, so it has to run as root, and the
helpers are the programs that polkit lets Discover run as root. Both helpers check the port's
name and replace the environment with a fixed `PATH` and the C locale before they run anything.
Their shape follows from how pkexec grants permission:

- **They are programs of their own** because pkexec's grant names a program and its first argument,
  never the rest. Granting `/usr/bin/kdos` would grant every subcommand.
- **They are two programs**, one source compiled twice, because pkexec matches the polkit action by
  the program's path and its first argument. A prebuilt install and a build both take the verb
  `install`, so only the path can tell them apart. And a password kept from a prebuilt install must
  not cover a build that runs a recipe's `build.sh` as root.
- **Each of the prebuilt helper's actions names its verb**, `install` or `remove`, since an action
  naming the path alone would match either.

The image's own copy of `kdos-ports.xml` is written by the build, over the finished tree.

#### What Install asks, and how it can be stopped

**Discover says what an install will do before it asks for the password.** Install first runs
`kdos update install --dry-run --prebuilt <port>` (or `--source`) as the user, which needs no root.
Its `total` line becomes the text of Discover's confirmation dialog, titled "Install?". Every
confirmation text opens with the program's name in bold and its label, "**<Name>** (Prebuilt): "
or "**<Name>** (Built from source): ". The name is in the text because the dialog is narrow and
elides a long title where its text wraps.

The `total` line counts every prebuilt package. In bytes, it counts only the files not already in
the binhost cache `/var/lib/kdos/binhost` (and of a cut download only the rest). The cache keeps
every package it downloaded until a removal clears those not installed. After the name, the text
reads:

| Route | Text |
|---|---|
| Prebuilt | "Installs N packages; downloads (size)." or, with nothing to download, "Installs N packages, already downloaded." |
| Built here | "Installs M prebuilt and builds N from source, downloading (size); building can take hours." (or "…, already downloaded; …"), or with nothing prebuilt "Builds N packages from source…", with the packages built here named |

The number and unit of the size never split across lines.

The total also counts the `<pkg> dev <file> <bytes>` lines. Each of those restores the development
files of a package already installed, so that a build here finds its headers. The text says them
apart, "and restores the development files of K installed packages". M is the prebuilt count
without them, and the size stays the whole download.

**Progress.** Proceed runs the helper through `pkexec`, which asks for the password. The install's
status then reads:

- **Waiting** until the helper writes its first line, which it can only once polkit has the
  password;
- **Downloading** from then on. The first line comes as the first download starts,
  `==> downloading <file> (<size>)`, so a slow download reads Downloading, not Waiting;
- **Installing** from the first `==> installing <pkg>` or `==> restoring the development files of
  <pkg>` line, since `kdos update install` fetches everything before it installs or builds
  anything.

**Cancelling.** You can stop an install at three points, and what happens depends on how far it
got.

- **At the confirmation.** Cancel, or closing the confirmation dialog, ends the install with nothing
  run.
- **At the password.** Cancel in the password dialog ends it Cancelled too, with no error on the
  page. Before the helper's first line, pkexec answers for itself, with an exit code (the number a
  program returns when it ends):
  - 126 when its dialog is dismissed;
  - 127 with "Error executing command as another user: Not authorized", which is how KDE's agent
    answers Cancel, and an agent that gives up after wrong passwords.

  Either ends the install Cancelled with nothing said: no message, no error sheet. Every
  `io.kdos.ports` action asks for the administrator password, so polkit never refuses an account
  without showing the dialog first.

  Any other pkexec exit, "No authentication agent found." among them, fails the install with
  pkexec's line, and so does a 126 or 127 the helper itself exits with after its first line.
- **Once the helper runs.** Cancel closes the helper's standard input, the one stop a user can give
  a root process. The helper then:
  1. sends SIGTERM, the signal that asks a program to stop, to the process group it runs
     `kdos update` in, so kpkg, the build and its compilers stop with it;
  2. sends SIGKILL, the signal that ends a program at once, after 60 seconds;
  3. exits 130 without writing the catalogue.

  The packages installed before the stop stay installed, among them the dependencies a source
  install built on the way. Those are not in the world set, so `kdos update remove` refuses them as
  part of the system. Discover disables the cancel button, keeps the status, and ends the install
  Cancelled only when the helper has exited, so the refresh after it never meets a run still
  holding the package lock.

A dry run that refuses, such as a prebuilt install the binary host does not cover, ends the install
there with the dry run's reason, before any password. The reader of the dry run's output is the
model library's `parseInstallPreview`, tested over fixture outputs.

The backend reads `kdos-ports.xml` and `kdos-binhost.xml` itself at every refresh rather than
through the AppStream pool. The pool keys every component of the system catalogue by an id with the
origin `os`, so `org.kde.kate` from the ports and from Debian's catalogue would be one component,
whichever loaded last.

### Locked to one Discover release

The KDOS backend is built for one exact version of Discover and has to be rebuilt whenever Discover
changes. This matters if you update the `discover` port.

libdiscover, the library a backend is written against, is private. Discover installs no header (the
files a C++ program needs to compile against a library) and promises no binary interface. Both
plugin interfaces carry Discover's full version in their identifier
(`org.kde.discover.6.8.4.AbstractResourcesBackendFactory`). Discover skips a plugin whose identifier
differs with nothing but a debug line, so a stale build vanishes from Discover without an error.

The `discover` port therefore copies libdiscover's headers to `/usr/include/discover`, and
`kdos-discover` refuses to configure against any Discover but the version it names. Every Discover
release, point releases included, rebuilds the backend, and its tests run again against the new
headers.

## Nothing downloads on its own

Discover fetches nothing over the network unless you ask it to, with one exception. This section
describes that exception, then lists each path stock Discover has to the network and what closes it
on KDOS.

**The one request.** Opening Discover asks the release server for one thing: its signed indexes.
These are the tree, the binary-host index and the image manifest, or the binary-host index alone on
a machine with one root slot. Discover asks at most once an hour, through the same `CheckNew` call
that **Refresh** makes ([below](#checking-for-an-update)). It downloads no package and no source.

**The closed paths.** Each of Discover's own paths to the network is closed:

| Path | Closed by |
|---|---|
| The Home page's featured list, from `autoconfig.kde.org` | `/usr/share/discover/featuredurlrc` points at `/usr/share/kdos/discover/featured.json` on the machine |
| Application ratings from `odrs.gnome.org`, fetched at every start whose cache is a day old | `odrs-offline.patch` adds `[Software] FetchOdrsRatings`, which `discoverrc` sets to `false`; the Most Popular list is not shown |
| Firmware metadata, refreshed for every enabled download remote at each start | fwupd's LVFS remote is installed switched off ([Firmware](#firmware)) |
| Screenshots | Only a screenshot that is a file on the machine is shown |
| KNewStuff add-ons from `store.kde.org` | The KNewStuff backend is not built, and `ghns=false` in `kdeglobals` turns off every Get New download: the settings pages show no Get New button, the wallpaper dialog's Get New Plugins is greyed, and Add Widgets' Get New menu holds only Install Widget From Local File |

Everything else that reaches the network is something a person starts:

- a store-lane box;
- a host port from the binary host, or the sources of one built here;
- a firmware install;
- a system update.

[Principles](../01-philosophy/principles.md#offline-by-construction) states the rule.

## System updates

This section follows a system update through Discover. It covers the daemon that carries the update
out, how an update is found, what the Updates page says about it, and how the new version is
confirmed after a restart.

An operating-system update on KDOS is a whole release. It is written into the root slot that is not
running, and then booted on trial (a [trial boot](../06-reference/glossary.md#trial-boot)). The
running system is never changed.

Discover shows the update through its SystemdSysupdate backend, built with
`-DBUILD_SystemdSysupdateBackend=ON`. That backend talks to `org.freedesktop.sysupdate1` on the
system bus. (The system bus is the D-Bus message bus that programs use to call system-wide
services, and each service answers there under a name.) `kdos-sysupdated` owns that name, so it is
the program that answers the backend's calls.

The `discover` port's `sysupdate-errors.patch` changes what the backend does with an error reply to
`GetVersion` or `CheckNew`, such as a daemon that cannot be reached. The patched backend shows the
error as a message that lists no update. Upstream's backend would list an update to a version named
after the error.

The update itself, and the three ways a slot can be filled, are described in
[Packaging](../03-architecture/packaging.md#updating-a-machine). This section is how Discover drives
it.

### kdos-sysupdated

`kdos-sysupdated` is the background program that answers Discover's update calls. It is a root
daemon, written in C on basu (the sd-bus library KDOS uses), at `/usr/sbin/kdos-sysupdated`. It
serves the part of systemd's `sysupdate1` interface that Discover 6.8.4 calls:

| Object | Members |
|---|---|
| Manager | `ListTargets` (one target, `host`), `ListJobs`, `ListAppStream`, the signal `JobRemoved` |
| Target | `GetVersion`, `GetAppStream`, `CheckNew`, `List`, `Describe`, `Vacuum`, `Acquire`, `Install` |
| Job | `Id`, `Type`, `Offline`, `Progress`, `Cancel` |

Discover decides the backend is usable by pinging the name, so that needs no patch.

The daemon also serves a second interface, `io.kdos.Slots1`, for the
[System Versions](kdos-settings.md#system-versions) page and the notifier. It reports the slots, the
armed trial, the update channel, the install route and the job in progress. It has the calls `Try`,
`CancelTry`, `SetChannel`, `SetInstallRoute` and `Bless`.

The daemon does no update work itself:

- Every check, download and install is a `kdos update` run.
- Every boot decision is a `kdos-bootctl` run.

Each run is started with an argument vector and read through a progress pipe, while the bus keeps
answering. `kdos update` and `kdos-bootctl` are in [The kdos command](kdos-command.md#kdos-update).

The table shows which call each of Discover's actions makes, and what the daemon runs for it:

| Discover does | The daemon runs |
|---|---|
| Opens, and lists the system | `GetVersion`, the running version and its slot, such as `0.3.1 (slot A)`; the AppStream file `/run/kdos/sysupdate/io.kdos.system.metainfo.xml` |
| Checks for an update | `CheckNew`, which answers from `/var/lib/kdos/update.json`, the document `kdos update check` writes |
| Update, the long part, with progress | `Acquire`: `kdos update apply --acquire --mount --progress 3` |
| Update, the short part | `Install`: `kdos update apply --arm --mount --progress 3`, then a restart is offered |
| Cancel | `Job.Cancel` on an acquire, which stops its child before the slot is armed; an install is the short arm of a slot already filled and is not cancelled |

**Acquire does the work.** Discover shows progress only for `Acquire`, so all the work is there: the
download, writing or installing into the inactive slot, and checking it. `Install` is the quick
part. It does four things:

- it carries this machine's configuration into the slot (the rules are in
  [What the arm carries into the slot](../03-architecture/packaging.md#what-the-arm-carries-into-the-slot));
- it records the slot's version;
- it puts the slot's kernel on the [ESP](../06-reference/glossary.md#esp) (the EFI system
  partition);
- it runs `kdos-bootctl try`.

**An interrupted slot is marked incomplete.** Before its first write into the slot, every lane runs
`kdos-bootctl unfill <slot>`, and only the arm's `deploy` clears that mark. A slot whose acquire
stopped writing, whether it was cancelled or it failed, is therefore incomplete in the boot state.
Four things follow from that:

- `kdos-bootctl try` refuses it ("slot <x> is incomplete — an update stopped while writing it;
  `kdos update apply` writes it again");
- the boot menu has no entry for it until an update writes it again;
- with nothing behind, `kdos update apply --mount` writes it again and deploys it without a trial;
- `kdos-sysupdated`'s `ListSlots` reports it as `incomplete`, and
  [System Versions](kdos-settings.md#system-versions) shows it as incomplete with no Start This
  Version Next Time button.

**Errors reach the person.** `Acquire` is answered only once `kdos update` has said `verified` or
`refused`. The reason is that Discover shows a failed job as nothing more than "failed". By
answering late, the daemon can return a problem as the call's error, with its reason under the
details of Discover's "Update Issue" sheet. These problems reach the person that way:

- an index or image manifest no trusted key signed;
- a package the binary host does not cover;
- a slot that cannot be mounted.

Only an update that can go ahead becomes a job.

A refused or failed update leaves nothing pending. The restart is offered only after `Install` ends
with status 0. The update stays listed on the Updates page, ready to try again
(`update-failed-stays-listed.patch`).

**Nothing is offered during a trial.** While the running boot is itself a trial of the other slot,
the slot an update would fill is the confirmed way back. So `CheckNew` answers empty and `Acquire`
is refused until the trial is confirmed or rolled back.

**A Discover opened during an update takes it up.** Closing Discover does not stop an update:
`kdos-sysupdated` runs it to the end. Discover's SystemdSysupdate backend follows only a job its
own Update button started. So the KDOS backend asks the daemon's `ListJobs` when it starts, and
shows the job it answers as a transaction named "System update", with the job's `Progress` as its
bar. From there:

- **Cancel on an acquire** is `Job.Cancel`. It asks for the update permission, since this Discover
  is not the client that started it.
- **An acquire that ends well** is installed (`Install`, the short arm), as the Update button would
  have done next, and the restart is then offered.
- **An acquire that failed or was cancelled** ends the transaction as failed or cancelled.
- **An install found running** is followed to its end.
- **A job that ends between the `ListJobs` reply and the subscription** leaves no object to follow
  and no `JobRemoved` to come. Its transaction ends, and the next refresh shows the slots as they
  are.

The Updates page does not show a job taken up this way, and offers Update All beside it (see
[Known gaps](../06-reference/known-gaps.md#a-discover-opened-during-an-update-shows-the-update-on-every-page-but-updates)).

**Passwords.** Checking for an update needs no password in the active session. Acquiring and
installing one asks for an administrator's password, kept for a few minutes, so an acquire that
takes longer asks again at `Install`. Every polkit action, the daemon's options and exit statuses,
and how it is started are in [The daemons](daemons.md#kdos-sysupdated).

**No call times out.** The daemon answers `Acquire`, `Install`, `CheckNew` and `Job.Cancel` only
once polkit has decided, which can wait for a person to type a password, and carries the update on
whatever became of the call. A call that gave up first would show "Did not receive a reply" for an
update that succeeds, and D-Bus gives up after 25 seconds unless the caller sets a timeout. So
Discover makes these calls with none: the SystemdSysupdate backend through
`sysupdate-call-timeout.patch`, and the KDOS backend's `Install` and `Cancel` of a job it took up.
KDOS 0.2's Discover waits the 25 seconds (see
[Known gaps](../06-reference/known-gaps.md#kdos-02s-discover-reports-a-failed-update-when-the-second-password-prompt-stays-open)).

### Checking for an update

How Discover learns that an update exists depends on whether the machine has two root slots or one.
With two, the answer comes from `/var/lib/kdos/update.json`, the file `kdos update check` writes.
This page calls it the update document.

**On a machine with two root slots**, two things keep the document current:

- The nightly timer runs `kdos update check --out /var/lib/kdos/update.json`. That command reads
  only the recipe tree, binary-host index and image manifest already on the machine.
- Discover calls `CheckNew` when it opens and when a person presses **Refresh** on its Updates
  page. `CheckNew` fetches the signed tree and the release index, and through that index the
  binary-host index and image manifest, at most once an hour. Then it answers from the document.

A fetch that found no network does not count toward the hour, so the first Refresh once the machine
is online asks again at once. A stick mounted or taken out since the last fetch has the binary-host
index fetched again whatever the hour.

A document belongs to the root that wrote it, because `/var/lib/kdos` is in each slot. One whose
`installed` version is not the running one offers nothing, and the daemon rewrites it at start
without downloading.

**On a machine with one root** (the live medium, or an install with one root), `CheckNew` instead
runs `kdos update fetch --binhost-only`, at most once per `--refresh-after` (an hour). That fetches
only the release's signed binary-host index into `/var/lib/kdos/binhost`. `CheckNew` answers empty
when the fetch ends. There is no slot to install a system update into, so Discover reports the
system up to date.

- The index is what the ports and the native groups are installed from. Refresh is therefore also
  how a live session or a one-root machine gets them without a terminal.
- The hour is counted from the `binhost` line of `/var/lib/kdos/update.state`. A fetch that ended
  `no-network` or `fetch-failed` does not count, so Refresh after connecting asks again at once, and
  a stick mounted or taken out has the index fetched again too.
- The KDOS backend reads the fetched catalogue at its next refresh. A refresh that started before
  the fetch ended reads the catalogue from before it, so new ports are listed after a second
  Refresh.
- `Acquire` and `Install` there are refused with the live-medium or no-slot reason, even while that
  fetch runs, never with "try again".
- An installed machine with one root is updated with `kdos update apply` at a shell.
- The live medium is not updated at all. The system entry Discover shows describes it as the live
  session, and installing KDOS gives a system that can be updated.

**What is offered is what `apply` will take.** `kdos update check` offers one of two things:

- a newer signed slot image, when the release publishes one and the machine has an inactive slot to
  write it into; or else
- the release's packages, only when the signed binary host holds every one of them that is not
  built here, matched to this machine's build. A package whose origin is `source` is built again in
  the slot and counts as covered.

Three rules apply to an offer:

- A slot image carries the base system alone, so the packages installed on purpose follow it into
  the slot from the same release's binary host. An image is refused before the slot is written
  when that binary host does not cover one of them that came prebuilt.
- Either offer is made only beside the cached release index that names it, which is where `apply`
  downloads every file from.
- A machine with a package the binary host does not match is told so before any slot is touched.

### What the update page says

This section goes through each part of the system update's entry on Discover's Updates page, and
says where its text comes from.

**The AppStream file.** The daemon describes the update to Discover in an AppStream file. The file
on `/run` is regenerated whenever `update.json` changes. The copy in `/usr/share/kdos/update/` is
the fallback, which names the system and offers nothing.

The `discover` port's `sysupdate-appstream-after-check.patch` makes the backend ask `GetVersion` and
`CheckNew` before it fetches a target's AppStream, and fetch it only for a target that offers a
version. So the file it reads is the one the check behind that offer wrote, and the first session
that finds an update already shows its size, the signed text and the release notes. A target that
offers nothing, or whose `GetVersion` or `CheckNew` failed, has its AppStream left unread.

**The signed text**, which Discover shows above the release notes, begins "Signed by <key> (ed25519
…), verified on this machine". It then:

- says whether the update is the signed system image or the release's packages;
- names the packages it changes;
- gives its size, "to copy" when that lane's origin is a directory or a `file://` URL (such as a
  USB stick) and "to download" otherwise.

The origin is the update document's `image` for the image and its `binhost` for packages. Those are
set by the `image =` and `binhost =` lines of `/etc/kdos/update.conf`, else the release's https
defaults. The tree's channel does not decide it.

**The release notes** after it are the new tree's `RELEASE` file, turned from Markdown into
AppStream's description markup, so no Markdown mark reaches the page:

- a `#` heading becomes a paragraph of its own;
- a run of `- ` items becomes a bulleted list;
- backticks are dropped.

**Licence and size.** Two more patches of the `discover` port fill these fields:

- **Licence.** The component carries `<project_license>MIT</project_license>` beside its CC0-1.0
  metadata licence. More Info's Licenses field shows it as MIT through `sysupdate-licenses.patch`.
  Upstream's sysupdate resource hands the page bare strings, which it shows as nothing.
- **Size.** The offered release carries its size as the download size of an artifact. The backend
  reads it through `sysupdate-size.patch`, so the Updates list and its total show it. An update
  document with no size, or a size of 0, leaves the artifact out, and the Updates list and its
  total show the size as Unknown. Discover then asks `localhost:3129`, a size service with nothing
  listening, and it shows Unknown for any size of 0 whatever the backend. A size of 0 is an offer
  whose files are all in the cache already; see
  [Known gaps](../06-reference/known-gaps.md#an-update-already-in-the-cache-shows-its-size-as-unknown).

**Warnings.** When the update document records a problem, the KDOS backend puts a warning above the
Updates page's list. It names where the failed step looked and adds what failed (the document's
`detail`) in brackets, such as "Updates could not be fetched from file:///mnt/bh.
(file:///mnt/bh/kdos-ports.tar.xz could not be downloaded)". Without the warning the page would say
"Up to date" about a release nothing could read.

The next check with no problem takes the warning away. The backend reads the document at each
refresh, and a change to `/var/lib/kdos` starts one.

Where the warning says the step looked:

- A tree or image problem names the document's `channel`.
- A `binhost-` problem names the first of these the document has:
  1. its `binhost_base` (the binary host `update.conf`, `$KDOS_UPDATE_BINHOST`, the boot medium or
     the tree's release names);
  2. its `binhost` (where the index in place came from);
  3. "the binary host".

  It never names the channel, which is another place.
- An apply problem whose `detail` begins with a release-index path under `binhost/`, or names the
  binhost index, is about a package the update downloaded from the binary host or the signed index
  it was chosen by. It names the binary host as a `binhost-`
  problem does, in the apply's own sentence: "The last update installed nothing: what it fetched
  from file:///root/bhc does not verify against this computer's keys.
  (binhost/turnstile-0.1.11-2.tar.xz does not match the signed release index)".

The tool's words follow the sentence in brackets only when they add something:

- never for a `no-network` code, whose sentence already says it;
- never when they name the URL the sentence names, so the URL is said once.

A binary host at `/root/bh` that publishes nothing reads "No package index is published at
file:///root/bh." with no detail after it.

How a network failure is recorded:

| Condition | Code and words |
|---|---|
| A name that did not resolve, or a refused or timed-out connection on a machine with no default route | `no-network` |
| A server that refused the connection or did not answer while a default route exists | `fetch-failed`: "the server at `<host:port>` did not answer" |
| A server that answered, then sent less than 1024 bytes a second for 60 seconds | `fetch-failed`: "the download from `<host:port>` stalled: less than 1024 bytes a second arrived for 60 seconds" |

The second row reads on the page as "The release's package index could not be fetched from
https://10.0.2.2:18999. (the server at 10.0.2.2:18999 did not answer)".

Each code `kdos update check` reports has its sentence:

- the fetch's `no-network`, `fetch-failed` and `no-key`;
- the binary-host index's and the slot image's `binhost-` and `image-` codes (`no-network`,
  `fetch-failed`, `no-key`, `unverified`), each naming the package index or the system image, and
  `binhost-absent`, "No package index is published at …", for a named binary host that publishes
  none;
- the last apply's `unverified`, `build-failed`, `no-space` and `needs-source`, said as an update that installed
  nothing;
- the last apply's `slot-check-failed`, said as "The last update was not installed: the new system
  it wrote did not pass its file check, and the next update writes it again.", with `kdos update`'s
  words naming the slot and the damaged packages in brackets.

A bare `no-network` or `fetch-failed` may be the fetch's or the apply's, so its sentence fits
either. Two problems are not said:

- `no-tree`: with no tree, nothing can be behind.
- The fetch's `fetch-failed` whose detail is "the published tree … is older than this machine's".
  That machine is ahead of the release and is still connected to it, so an image the document
  offers is listed with no warning beside it. `kdos update check` ranks that refusal below every
  other problem. It is therefore the document's problem only when nothing else is wrong, and a
  binary-host problem on a tree ahead of the release is still said. The backend knows the refusal
  by those words, as `kdos update`'s own binary-host fallback does.

**Packages the release dropped.** A release can leave out a port that you installed on purpose. The
document's `dropped` names such packages: those installed on purpose that the ports tree has no
port for. When it names any and no problem is recorded, the same place holds a notice instead of a
warning: "gone-app, which you installed, is not part of this release of KDOS: it gets no
updates, and a system update leaves it out." With more than one it counts them and lists them in
brackets.

- A person reads it after Refresh brings the new tree, before pressing Update, and on the new
  release for as long as the world set names them.
- A problem goes before it, since Discover holds one message per backend.
- Only names a package may have are shown.

### Restart, trial and confirmation

A new version is not kept the moment it is installed. It first has to start properly once, and this
section says what counts as starting properly.

After `Install` the other slot is armed for one trial boot. A new version is kept only when that
boot is confirmed ("blessed", in KDOS's term; see [bless](../06-reference/glossary.md#bless)). Two
marks under `/run/kdos/bless/` confirm it, both regular files owned by root:

| Mark | Written when |
|---|---|
| `userspace` | The end of `rcS`: every service started |
| `graphical` | A Plasma session answered on the bus for a minute (`kdos-notice --bless` calls `io.kdos.Slots1.Bless`), or the login screen stayed up for a minute on a machine SDDM does not log in automatically |

When both exist, `kdos-sysupdated` runs `kdos-bootctl mark-good` once and writes
`/run/kdos/bless/confirmed`. Either mark alone confirms nothing, because a system that boots to a
desktop that crashes is the failure a trial exists to catch. polkit grants `io.kdos.slots.bless` to
the active local session alone, with no password.

**When the login screen counts.** The login screen counts only where nobody has logged in to a
graphical session this boot and SDDM (the display manager, which shows the login screen) logs nobody
in automatically. A login screen that came back because a session crashed therefore never confirms
the slot that crashed it. A console login, on a text or serial terminal (an elogind session of type
`tty`), is not a graphical session, so the login screen still confirms the boot after one.

On such a machine the login screen is the graphical check, and a desktop that fails only after a
login is kept. System Settings › System Versions › Start This Version Next Time on the other slot
is the way back from it.

A machine whose `inittab` starts no display manager needs only the first mark.

**When the trial fails.** A trial that is never confirmed uses up its attempts, and the next boot
falls back to the slot that worked. `kdos-notice` then says "Your last update didn't start". How the
slots are chosen at boot is in
[Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection).

## The update notifier

The update notifier is the part that puts a system update in the system tray, so you learn about
one without opening Discover. Discover's tray notifier loads only `discover-notifier` plugins, and
its sysupdate1 backend ships none, so `KdosNotifier.so` is what does this on KDOS. It has three
answers:

| Answer | Read from |
|---|---|
| An update is available | `io.kdos.Slots1`'s `State` field `offer`; `update.json`'s `offer` when the daemon does not answer |
| It is a security update | The offer closes at least one finding of `kdos cve --json`: the finding's port is among the update's packages, at or past its fixed version |
| A restart is needed | A staged update: `State`'s `rebootRequired`, a slot armed and not yet booted, holding a version newer than the running one (`State`'s `version` while its `phase` is `armed`, against the running slot's version from `ListSlots`), followed both ways; `kdos-bootctl status --json` and its `slots` when the daemon does not answer |

It never calls `CheckNew`, which may fetch, so the tray never reaches the network.

**Progress in the tray.** `State` reports a job only for an update the daemon runs, which is one a
sysupdate1 client asked for. `kdos update apply` at a shell runs in place and reports none.

- A job that begins while `org.kde.discover` is not on the session bus gets a job entry of the
  notifier's own in the notification area ("Preparing the system update", N of M), since no
  Discover window reports it. Examples are a job started by unattended updates, or one Discover
  was closed on before it began. (The session bus is the D-Bus message bus of one login session,
  where a running program such as Discover can be found by name.)
- A job that begins while Discover is running is taken for Discover's own and reported by
  Discover's transaction, so the notifier posts none.

The answer is taken when the job begins and kept for its length, and one update leaves one entry in
the notification history. `State` does not say which client started a job, so a job another
sysupdate1 client starts while a Discover window stands idle has no progress entry.

A boot on trial is not the tray's to announce. `kdos-notice` posts that notice
([The Plasma shell](plasma-shell.md#kdos-notice)).

**A version switch is not an update.** A slot can be armed at the running version or an older one,
as "Start This Version Next Time" on the System Versions page arms it. That is a switch between
versions, and the notifier does not report it as a pending restart. Discover would otherwise answer
it with "The system needs to be restarted for the updates to take effect", for an update that does
not exist. System Versions and `kdos-notice`'s trial notice speak for that switch.

**The restart notification.** When an update arms a slot, Discover's notifier posts the persistent
"Restart is required" notification once. It is the `UpdateRestart` event of the
`discoverabstractnotifier` component. It is shown, and sent once, only through the `discover` port's
`notifyrc-update-restart.patch`. Upstream differs in three ways:

- It builds the notification with `KNotification::event()`, which queues a send of its own before
  Discover sends it again.
- It posts it as a default event, which KNotification looks up in `plasma_workspace`, whose
  notifyrc has no such event.
- It misspells the event's group in its own notifyrc.

KNotification shows nothing for an event its component does not declare.

The notification's two buttons, "Restart" and "Shut Down", open the logout prompt's restart and
shut-down pages. The update is already staged in the other slot, so neither installs anything. The
`discover` port's `notifier-restart-labels.patch` gives them those labels in place of upstream's
"Update and Restart" and "Update and Shut Down".

**The restart follows the slot both ways.** The notifier reports when the staged update comes or
goes, and the `discover` port's `notifier-reboot-clears.patch` makes Discover follow it. An open
Discover window's sysupdate1 backend reads `io.kdos.Slots1`'s `State` when it starts and follows it
after.

- **An armed slot** newer than the version the target's `GetVersion` answers (less the `(slot A)`
  that answer carries) puts the restart prompt on its Updates page. So an update applied from a
  terminal (`kdos update apply --mount`) is shown waiting for its restart rather than "Up to date".
- **A disarmed slot** takes it away, so a trial cancelled from System Versions ("Keep KDOS <version>
  (slot A)") withdraws the restart within the session:
  - The tray, asking every backend notifier again, drops its restart title, tooltip and icon and
    its "Install Updates and Restart…" and "Install Updates and Shut Down…" entries, and closes the
    restart notification.
  - The open window's backend drops "Restart and Install Updates" from its Updates page and lists
    the targets again, so the update the disarmed slot held is offered there once more.
  - With that update still offered, the tray shows "Updates available" again at once rather than
    after `RequiredNotificationInterval`, since it showed the update before the install.
- **Arming again** posts one fresh notification, never a second copy.

**How often it speaks.** `/usr/share/kdos/xdg/PlasmaDiscoverUpdates` sets
`UseUnattendedUpdates=false` and `RequiredNotificationInterval=86400`. With those, an update is
never installed unasked, and the "updates available" notification comes at most once a day.

On the live medium, `/usr/share/kdos/xdg-live/PlasmaDiscoverUpdates` sets the interval to `-1`.
Discover's notifier then shows neither the notification nor the tray icon for an available update,
which could not be kept there. The icon still appears while an update job runs or a restart is
pending.

## Firmware

Firmware is the software built into a hardware device. Discover lists firmware updates for this
machine's devices, and it can list them with no network.

Firmware comes from fwupd through Discover's stock fwupd backend. fwupd's LVFS (Linux Vendor
Firmware Service) remote is installed switched off, and firmware is listed from the `kdos-snapshot`
local remote instead. That snapshot is:

- the LVFS metadata as it stood when the release was cut;
- checked against its signature when the release was made;
- installed by the `fwupd-snapshot` port under `/usr/share/fwupd/remotes.d/kdos-snapshot/`.

So Discover's Updates page and `fwupdmgr get-updates` list the firmware that applies to this
machine with no network. Installing an update fetches its cabinet file (the archive a firmware
update is distributed in) from the LVFS, a download the person started. The list is as current as
the release.

`fwupdmgr enable-remote lvfs` turns the live LVFS on. After that the live LVFS outranks the
snapshot, and Discover refreshes its metadata at every start.

## Updating from a terminal

Discover is one way to drive `kdos update`. The command at a terminal is the other. It does
everything Discover does, and two things more:

- `kdos update apply` with no flag acquires and arms in one step. It prefers a slot image and falls
  back to the binary host. The binary host is the one lane a machine with one slot takes, since a
  slot image has nowhere to go there. `--image` and `--binhost` choose a lane by name.
- `kdos update apply --source` builds the release's signed recipe tree on the machine instead. That
  needs no published binary at all and takes as long as the build.

Every lane ends in the same armed trial and the same confirmation. See
[The kdos command](kdos-command.md#kdos-update).

## Testing it

This section is for you if you are changing the daemon, the backend or the notifier. The whole
update flow can be driven without root:

- `kdos-sysupdated --session --root <dir>` serves both its names on the session bus, with every
  file it reads and writes under a fixture root. (A [fixture](../06-reference/glossary.md#fixture)
  is recorded system state that a program can be pointed at instead of the live machine.)
- Discover started with `DISCOVER_TEST_SYSUPDATE=1` looks for `sysupdate1` on the session bus.

`testing/selftest.sh` runs the daemon that way over fixture slots. It compares the daemon's
introspection (the description a D-Bus service gives of its own interfaces) byte for byte with two
things: the `org.freedesktop.sysupdate1.xml` vendored from Discover 6.8.4, and the `io.kdos.Slots1`
contract. The sysupdate1 interface is not stable upstream, so every Discover release replaces the
vendored copy.

The backend's and the notifier's tests read fixtures of every tool's real output. They run under
`testing/plasmatest.sh` in the development container.

## See also

- [Applications](../02-user-guide/applications.md): finding, installing and removing software
- [Administration](../02-user-guide/administration.md): updates, firmware and the update timer
- [Packaging](../03-architecture/packaging.md): the binary host, slot images and updating a
  machine
- [Packs and boxes](../03-architecture/packs-and-boxes.md): what the KDOS backend installs
- [KDOS settings pages](kdos-settings.md): System Versions and Boxes
- [The Plasma shell](plasma-shell.md): the tray, the notices and the confirmed boot
- [kdos-appbox](kdos-appbox.md): the box a catalogue or Debian application runs in
- [The kdos command](kdos-command.md): `kdos update` and `kdos-bootctl`
- [Decisions](../01-philosophy/decisions.md#updates-are-signed-slot-images-with-a-binhost-on-the-way):
  why updates are slot images

<!-- book-nav -->
---

*Part IV — Programs, chapter 24.* Previous: [23. KDOS settings pages](kdos-settings.md) · [Contents](../README.md) · Next: [25. kdos-appbox](kdos-appbox.md)

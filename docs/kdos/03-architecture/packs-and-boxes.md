# Packs and boxes

Many graphical applications on KDOS do not run as native ports, which are the programs KDOS builds
from source and installs on the system itself. Each of these applications runs in a container of
its own instead. A container is an isolated environment that has its own set of files but shares
the kernel of the machine it runs on. KDOS either builds the container from Debian packages or
brings it in as a signed image file.

This chapter explains that machinery:

- how an application is built from the catalogue;
- what a **pack** is, and how a pack is verified, installed and mounted;
- how a box's root filesystem (the directory tree the application sees as `/`) is composed;
- how a **box**, whichever route built it, reaches your desktop.

If you only want to install and use applications, read
[Applications](../02-user-guide/applications.md) first. This chapter is the machinery underneath it,
and it is written for two readers:

- administrators who want to know what happens when an application is installed;
- contributors working on `kdos-appbox` (and `kdos-box`, the same program under a second name),
  `kdos-pack`, `kdos-packd`, `kdos-boxinit` or the catalogue.

Two other places cover neighbouring ground.
[Principles](../01-philosophy/principles.md#applications-bring-their-own-toolkit) explains
which applications are native ports instead, and why. Discover, the software centre, is the
graphical face of everything here. Its KDOS backend lists the catalogue, the boxes, and the packs in
the store and on the boot medium. It installs and removes them through the same commands this
chapter describes.

Seven terms recur throughout the chapter (the [glossary](../06-reference/glossary.md) has them
too):

| Term | Meaning |
|---|---|
| **Box** | A rootless container that one application, or a working environment, runs in. By default it shares your home directory, the removable media and second disks under `/run/media`, `/tmp`, the host's network and IPC namespaces, and `/dev`, and sees a runtime directory of its own at `/run/user/<uid>`. A pack box and a store box have a process namespace of their own, and a development box shares the host's. A box profile can change each of these (see [The box](#the-box)) |
| **Catalogue** | The shipped list of every application KDOS knows how to build, expressed as Debian packages. It is not the [ports catalogue](../06-reference/ports-catalogue.md), which lists the host's own recipes |
| **Pack** | A single file holding a read-only filesystem image (EROFS) with metadata, an icon and signatures appended. Extension `.kpack` |
| **Runtime** | A layer shared by many applications, such as the GTK or Qt libraries, sitting between the base and an application |
| **Data pack** | A pack that carries a dataset rather than a program. It is mounted but never becomes part of a box's root |
| **Lane** | One of the two routes to a box: the store lane builds container images from the catalogue on this machine; the import lane installs packs made elsewhere |
| **Pack store** | `/var/lib/kdos/packs`, where `kdos-packd` keeps installed packs |

Packs and boxes are a separate system from [host packaging](packaging.md) because the two answer
different questions. Host packaging answers *what is installed on this machine*. Packs and boxes
answer *what software can this machine run, and how does it get a piece of it without installing
anything into the system*. [How KDOS differs](../01-philosophy/how-kdos-differs.md#applications)
sets this model beside Flatpak, Snap and the conventional distribution package.

## Two lanes, one box

A box can come from two places, and this section tells you which one you are using and what each
one checks. The two routes are called lanes:

- **The store lane** builds a stack of container images from the catalogue on your machine and
  creates a box from the top one.
- **The import lane** installs signed or unsigned packs somebody else exported, and composes a box
  from an [overlay](../06-reference/glossary.md#overlay) of them, which presents several layers
  as one directory tree.

The lanes differ in where the bytes came from and what vouches for them. From the container root
upward they behave the same. Three names in the table need a word. apt is Debian's package
installer. podman is the container engine KDOS uses. `kdos-packd` is the KDOS daemon that keeps
the pack store; a daemon is a program that runs in the background and serves requests.

| | Store | Import |
|---|---|---|
| Source | The Debian archive, over the network | A `.ktar` or `.kpack` somebody handed you, or a pack on the boot medium |
| Verified by | Nothing KDOS controls: apt checks the archive, and the resulting images are unsigned | `kdos-packd`: the payload hash and the signature, when it installs the pack or first mounts it from the medium |
| Cost | Minutes of apt per application | A copy |
| Stored as | Podman images `kdos/<id>`, one per catalogue row | `.kpack` files in `/var/lib/kdos/packs` |
| Box base | `image:kdos/<id>` | `pack:<id>` |

The store lane is the ordinary route on a machine with a network. The import lane is the route on a
machine without one, and it is the lane that carries a verification KDOS itself performs.

Discover chooses between the lanes for you, and prefers the import lane:

- A catalogue row whose pack is already in the pack store or on the boot medium is installed as a
  box over that pack, offline.
- Only a row with no pack anywhere is built by the store lane. Discover says that this reaches the
  Debian archive before it starts.

A `.ktar` set or a `.kpack` file opens in Discover when you open it from a file manager, or when it
is offered because a stick holding one is mounted. Discover imports it through the same daemon,
`kdos-packd`.

## The catalogue

The catalogue is the list of applications KDOS knows how to build into boxes. You would read or
edit it to see what is on offer, or to add an application.

`src/system/kdos-appbox/catalogue` defines what can be built, and is installed to
`/usr/share/kdos/appstore/catalogue`. The store lane, Discover's KDOS backend, the installer
(`kinstall`) and `kdos app` all read this one file. There is no second copy and no generated index,
so a row added here is offered by every surface.

A row reads `<kind> <id> <parent> <apt packages…>`. The parent is a row id, never an image tag. The
store lane resolves it to the image `kdos/<parent>` that it built for that row. Besides its
application rows, the shipped file has these rows:

- The two bases are `base` (Debian) and `alpine`.
- The eight runtimes are `rt-gtk`, `rt-qt`, `rt-kde` (on top of `rt-qt`), `rt-media`, `rt-sci`,
  `rt-electron`, `rt-gaming` and `rt-wine` (on `rt-gaming`).
- The two data rows are `data.kicad-packages3d` and `data.tesseract-langs`.

Every other line kind decorates a row. The table counts every line kind in the shipped file:

| Line | Declares | In the shipped file |
|---|---|---|
| `base` | A whole root filesystem | 2 |
| `runtime` | A layer over the base or another runtime, shared by many applications | 8 |
| `app` | One application, as a difference over a runtime or the base | 98 |
| `data` | A dataset, mounted but never composed into a container | 2 |
| `image` | A base that names its own container image, `image <base> <ref>` | 2 |
| `snapshot` | Which Debian archive date the packages come from | 1 |
| `env` | An environment variable a row needs, `env <row> NAME=VALUE` | 13 |
| `cmd` | A command a row provides that has no graphical launcher, `cmd <row> <name>` | 24 |
| `deb` | An application Debian does not carry, as its publisher's `.deb`: attached to a GitHub release, `deb <row> github <owner>/<repo> <asset> [<tag-prefix>]`, or at a URL, `deb <row> url <https-url> [<sha256>]` | 12: 9 `github`, 3 `url` |
| `repo` | An application Debian does not carry, from its publisher's apt repository, `repo <row> <uri> <suite> <component\|-> <key-url> <fingerprint>[,…]` | 11 |
| `bin` | An application its publisher ships as an archive, `bin <row> <tar\|zip\|appimage> <url> [<tail>]` or `bin <row> <format> github <owner>/<repo> <asset> [<tag-prefix>]` | 8 |
| `sha256`, `sig` | The checksum, or the signing key's fingerprint and URL, a `bin` download must match | 0 and 1 |
| `entry` | The command and desktop entry written into the image for a download that ships none | 8 |
| `release` | A Debian suite added for a row and every row built on it, `release <row> <suite>` | 1 |
| `grant` | What the row's box is granted when the install makes it, `grant <row> <name>…` | 15 |
| `args` | Arguments a program needs in a box, added to its launchers in place of its browser engine's, `args <row> <program> <flags…>` | 3 |
| `about` | Licence, author, homepage and description for Discover, for a row no Debian component describes, `about <row> <licence>\|<author>\|<homepage>\|<description>`; read in any position, by Discover for the page and by `kdos-appbox catalogue` for the licence alone, which marks the row proprietary when it is `LicenseRef-proprietary` | 31 |
| `needs` | A data row an application is useless without, `needs <app> <data>` | 0 |
| `graft`, `boxgraft` | Where a data row's contents should appear, `graft <data> <path-in-pack> <destination>` | 7 and 1 |
| `group` | A curated bundle that Discover, the installer and `kdos app install` offer as one choice | 15 lines, 6 groups |
| `meta` | Display name, category, size estimate and tagline | 110: one for every `base`, `runtime`, `app` and `data` row |

The paragraphs below explain the rules a person editing the file needs to know. A row's **chain**
is the row itself, its parent, that row's parent and so on down to a base.

**Rows may stand in any order, with one exception.** The whole file is read before any chain is
resolved, and a parent is looked up by id wherever it stands. Two kinds of chain cannot be closed:
one that names a parent the file does not have, and one that runs past 16 rows (which is also where
a cycle ends). The install of that application then stops with a message that a parent is missing
from the catalogue, rather than looping. The exception to the ordering rule is `meta`, which is
applied as it is read. A `meta` line placed above the row it describes is dropped without a message,
and the application presents as its bare id.

**`snapshot` pins the Debian archive, and `image base` the image under it.** Pinning means fixing
the packages to one dated copy of the archive. The shipped values name one date:
`snapshot = 20261123T000000Z` and `image base debian:trixie-20261123-slim`, the dated image Debian
built from that snapshot. With the two on one date, what is installed on top cannot disagree with
the root filesystem under it, and every machine builds what the release tested. The self-test fails
while the two dates differ. The `snapshot` line takes two other values:

- `auto` takes the date from the base image's own sources file at build time instead. If `auto`
  cannot find a date, the build proceeds unpinned and prints a warning saying so, because an
  unpinned build file is otherwise indistinguishable from a pinned one.
- `off` reads the live archive and gives up reproducibility.

**A group is not a category.** A group is a curated bundle offered as one choice. The first `group`
line for a group id is its description and every later one lists members. The six groups are
`development`, `gaming`, `graphics`, `multimedia`, `office` and `science`, and none is preselected:
`kinstall` lists them unticked.

A category is one desktop-entry category (`Office`, `Development`, `AudioVideo` and the like)
recorded in the row's `meta` line, and every application has exactly one. Groups differ: most
applications are in none, and bases and runtimes are in none (they arrive through the parent chain
of whatever is chosen).

A few more rules apply to groups:

- A group id the native groups of `ports/groups` also use is the same group, its boxed half, and
  carries the same title there.
- `imageset.py --check` refuses two titles for one id, a group id that is a port's name, a member
  that is no row, and an `app` row named after a port.
- A word on a member line that does not start with `app.` or `data.` is ignored.
- A member id missing from the file fails on its own at install time (reported as a chain with a
  missing parent) while the other members still install.

**`meta` is optional.** Its form is `meta <id> <name>|<category>|<bytes>|<tagline>`, separated by
pipes because a tagline contains spaces. In the shipped file every row has one. What it is used for
depends on the row:

- On an application or data row it is what the surfaces display.
- On a base or runtime row the size is what Discover adds to an application's estimate while that
  layer is not yet built on the machine.

`kdos app list --all` lists only application and data rows, so it prints 100 entries: the 98
applications and the 2 data rows. A row without a `meta` line presents as its own id, category
`Other`, no tagline and size 0, so adding software is a one-line change. The size is an estimate
and every surface labels it as one, because what apt resolves on the day depends on the snapshot.

**`env` rows set variables for every application on a row's stack.** A runtime that installs a Qt
platform theme declares the variable that selects it (`env rt-qt QT_QPA_PLATFORMTHEME=gtk3`), and
an application may add a line of its own. A store box is given the rows of its whole chain at every
launch, base first, so an application's own row wins a collision with its runtime's. An export
writes the same chain into each pack's metadata. Both routes are described under
[The environment a box is given](#the-environment-a-box-is-given).

### The graphics stack is in the base row

This section explains where the graphics drivers live in the catalogue, which decides whether a
boxed application can use the graphics card.

The graphics drivers sit in the base and not in a runtime. A row's parent chain is a single line
(the browser sits on the GTK runtime, the audio tools on the media one), so drivers placed in
either runtime would reach half the catalogue and no more. The `base` row therefore holds the DRI
drivers, the GL and EGL loaders and the VA-API drivers (`libgl1-mesa-dri`, `libegl1`, `libgl1`,
`libva2`, `va-driver-all`). There they are stored once, and every box built on the base has them.
The audio client libraries (`libpulse0`, `libasound2-plugins`) are in the base for the same reason.

That placement is the difference between a box that draws and decodes video on the graphics card
and one that does both on the CPU. Three things are involved:

- The render nodes, the device files through which a program draws on the graphics card, are bound
  into every box by default (see [the `gpu` key](#the-graphics-card-and-the-two-profile-keys)).
- KWin, the program that puts every window on the screen, offers `linux-dmabuf` wherever there is
  a card. That is the Wayland protocol by which an application hands KWin a picture that is
  already on the card. A box is offered it at version 5, the version Debian 13's GTK 4
  implements, and the host at version 6
  ([What a box may bind](../04-programs/kwin.md#what-a-box-may-bind)).
- What decides whether video is decoded in hardware is `libva` plus a `*_drv_video.so` beside it.

A browser whose stack has neither the library nor a driver beside it reports no hardware decoder
and decodes every frame on the CPU.

## The store lane

The store lane builds an application from the catalogue on your own machine, from packages it
downloads. This section follows one install from the command to the finished box, and then covers
Debian packages outside the catalogue, publishers' own downloads and uninstalling.

`kdos-appbox install <id|group|deb:package>…` (which `kdos app install` runs) builds each chosen
application on this machine. It uses podman to build container images. A chain is built
bottom-up as a **stack of images**, one per catalogue row, each `FROM` the one below (`FROM` is the
line of a container build file that names the image to start from):

| Row | `FROM` |
|---|---|
| A base with an `image` line | That image |
| Any other base | `debian:trixie-slim` (the shipped `base` has an `image` line) |
| A runtime, an application or a data row | `kdos/<parent>` |

This stacking is what makes a second GTK application one apt pass instead of three: the base and
the runtime are already images and are skipped. An install skips only an image that is current,
whose label (below) is its row's digest; it builds again from the first row that is not, so an
application installed over a base the catalogue has moved past does not need an update the moment
it is installed. Each image a build replaced is then offered to `podman rmi`, which keeps what a
box still uses, so an old image nothing stands on does not stay as a nameless image that nothing
removes.

Each image carries the label `io.kdos.row`, which holds its row's digest. A digest is a short
fingerprint computed from data, so that different data gives a different digest. This one is the
SHA-256 of the row below's digest and the row's own build file. Anything that changes what a row's
build does therefore moves its digest and those of every row on it. `kdos app update` builds again
the first row whose label is not its digest and every row on it, and makes the box again over the
new image with its profile kept (see [kdos-appbox](../04-programs/kdos-appbox.md#update)).

A base may name its own container image, which is what makes a second, non-Debian base cost one
line: `image alpine alpine:3.24.1` beside `base alpine -`. Everything the store lane's generated
build file emits below the `FROM` line is apt. A base that uses its image as it stands therefore
declares no packages. It gets no `RUN` line at all, and the image *is* the result.

### The build file

The build file is the list of instructions podman follows to make one image. The store lane
generates it in memory and feeds it to `podman build -f -` with an empty build context
(`/var/empty`), so podman hashes nothing it does not need. A row with packages gets one `ENV` line
and one `RUN` line. The only layer with content over its parent is therefore the `RUN` diff; the
`ENV` line adds no files.

The `RUN` line does five things in order:

1. **Writes the apt sources.** Unless the snapshot is `off`, it writes the Debian sources file for
   the snapshot date, over plain HTTP from `snapshot.debian.org`, with `Check-Valid-Until` off
   because a snapshot's Release file is stale by definition. HTTP is deliberate: the base row is
   the one that installs `ca-certificates`, and an apt repository's integrity comes from the
   archive signature named by `Signed-By`, not from the transport. A `release` row in the chain
   (`rt-gaming`'s `trixie-backports`) adds that suite of the same archive, and the install takes
   its packages from it.
2. **Enables 32-bit packages when needed.** It enables the `i386` architecture when a package name
   ends in `:i386` (`mesa-vulkan-drivers:i386` in `rt-gaming`, `wine32:i386` in `rt-wine`).
3. **Fetches what does not come from Debian.** What it does depends on the kind of row:
   - For a `deb` row, it downloads the publisher's `.deb`. A `github` row's comes from the release
     its `releases/latest` page redirects to, or the newest with its tag prefix, with no call to
     GitHub's API. A `url` row's comes from its URL, checked against its digest when it names one.
     The step checks that the download is a Debian package, and hands it to apt with the rest, so
     its dependencies resolve normally.
   - For a `repo` row, it fetches the publisher's key, requires every pinned fingerprint in it and
     adds the repository under a keyring of those keys alone.
   - A `bin` row downloads its publisher's archive from a direct URL, a GitHub release found the
     same way as a `deb github` row's, or the first URL in a JSON answer, and checks its `sha256`
     or its signature before anything else.
4. **Installs the packages.** It runs `apt-get update` and
   `apt-get install -y --no-install-recommends`, each download tried three times
   (`Acquire::Retries=3`). For a row with a `deb` or `repo` source it then removes what its install
   added to the apt sources, except the row's own file.
5. **Finishes the image.** For a `bin` archive, it unpacks it under `/opt/<id>`, owned by the box's
   user, and writes each `entry` row's command and desktop entry into the image. For an application
   row it records which of its programs run on a browser engine. Then it removes the apt lists and
   the download.

`kdos-appbox install --dry-run` prints the build files instead of running them.

### Space, logs and the finished box

Before building, the install estimates the space the rows it builds will need. It refuses to
start when the filesystem holding podman's images has less free. On a live session that
filesystem is the memory overlay, and the message says so.

Each row's build output goes to `~/.cache/kdos-appbox/build-<id>.log`. When a build fails, its last
lines are printed with the log's path. With `-v` the build prints to the terminal as it runs
instead.

A data row an application `needs` is installed first. Once the chain is built, the box is created
with `kdos-box create <id> base=image:kdos/<id>`, and the user's launchers are regenerated (see
[Reaching the desktop](#reaching-the-desktop)). `kdos-box`, the box manager, is `kdos-appbox` under
a second name (a symlink); its verbs are listed in
[kdos-appbox: kdos-box](../04-programs/kdos-appbox.md#kdos-box).

Nothing rolls back. Six applications where the fourth fails leaves five installed and names the
fourth, because an installed application is not damaged by a later one failing.

### Software from outside the catalogue and from publishers

A Debian package the catalogue does not name can be installed the same way, as
`kdos-appbox install deb:<package>`, which is how Discover's Debian lane installs one. The box is
`deb.<package>` (each `+` written `_`) over an image `kdos/deb.<package>`. That image is the one
package installed on top of the runtime its toolkit needs. To choose the runtime, the install runs
an `apt-get install -s` of the package in the built base (`-s` simulates: it lists what would be
installed and installs nothing), and the result picks:

- `rt-qt` for a KDE Frameworks 5 or Qt program;
- `rt-kde` for a Frameworks 6 one;
- `rt-gtk` for a GTK 3 or 4 one;
- `base` otherwise.

The image's `io.kdos.parent` label records the choice for the launch environment and the uninstall.
The name reaches apt-get's argument list inside the generated build file, so a name outside Debian's
own policy for package names is refused before anything is built.

An application Debian does not carry comes from its publisher, in one of two ways:

- a `deb` row (a GitHub release asset, or a `.deb` URL with an optional digest);
- a `repo` row (the publisher's apt repository, trusted through the key fingerprints the row pins).

A row whose `about` licence is `LicenseRef-proprietary=<terms>` is proprietary software. The machine
that installs it fetches it from its vendor, under the vendor's licence, and the install and
Discover say so first. KDOS hosts none of it.

### Uninstalling

`kdos-appbox uninstall` removes the box, then the application's image, then each runtime image
above the base that no remaining box's chain still names. It asks the catalogue which runtimes are
still named, and does not ask podman, because a dangling-image sweep cannot tell a runtime nothing
uses from one whose only application is mid-install. The base image is never removed.

## A pack is an image with parts appended

A pack is one file that holds an application, a layer under one, or a dataset. This section
describes what is inside the file. You need it when you want to know what a signature on a pack
proves, or when you work on the tools that read and write packs.

The file starts with an [EROFS](../06-reference/glossary.md#erofs) image, a compressed read-only
filesystem that the Linux kernel can mount. Four smaller parts follow it:

```text
+----------------------------+  offset 0
|  EROFS image (zstd)        |  mounted as-is
+----------------------------+  erofs_len
|  metadata blob             |  flat key = value       ≤ 1 MiB
+----------------------------+  meta_off + meta_len
|  icon.png                  |  the application's mark ≤ 4 MiB
+----------------------------+  icon_off + icon_len
|  signature block           |  one line per signature ≤ 64 KiB
+----------------------------+  sig_off + sig_len
|  footer (512 bytes)        |  magic, format, flags, the image's length,
|                            |  three offset/length pairs, payload_sha256
+----------------------------+  end of file
```

The extra parts come after the image and not before it, and that keeps the format simple. EROFS
records the image's extent in its own superblock (the header block that describes a filesystem) and
never reads past it. The file is therefore a mountable filesystem exactly as it sits, whatever
follows the image. A program that wants the other parts seeks to `filesize - 512`, reads the
footer, and finds everything else from there. No offset has to be passed around separately, and the
kernel needs to know nothing about the format.

The footer is packed byte by byte, little-endian (least significant byte first). It is not written
as a C structure, because a pack travels between machines and a structure on disk carries one
compiler's padding:

| Offset | Size | Field |
|---|---|---|
| 0 | 8 | Magic, `KDOSPACK` |
| 8 | 4 | `format` |
| 12 | 4 | `flags` |
| 16 | 8 | `erofs_len` |
| 24 | 16 | `meta_off`, `meta_len` |
| 40 | 16 | `icon_off`, `icon_len` |
| 56 | 16 | `sig_off`, `sig_len` |
| 72 | 32 | `payload_sha256` |
| 104 | 408 | Zero |

Three file extensions belong to the format:

| Extension | What it is |
|---|---|
| `.kpack` | One pack |
| `.kdelta` | The difference between two packs (`zstd --patch-from`) |
| `.ktar` | An exported set of packs in one tar file, to hand to another machine |

### Rules the format keeps

A pack is read by a daemon that runs as root, before anything about the file has been proved
genuine. The rules below keep a damaged or hostile file from misleading that daemon. Two words
recur. A **hash** (or digest) is a short fingerprint computed from data, so that changed data gives
a different hash. A **signature** is proof, made with a private key and checked with the matching
public key, that the key's holder vouched for some data.

**A pack that does not parse whole is absent, never partial.** Each of these answers "there is no
pack here", and none hands back half a description:

- a short footer;
- a wrong magic number;
- a format from the future;
- an offset past the end of the file;
- a section that starts before the one ahead of it ends.

**Each section has a size limit of its own**, as well as the file's length: metadata 1 MiB, icon
4 MiB, signature block 64 KiB. A root daemon reads all three whole into memory before anything
about the pack is authenticated. If the only limit were "it fits in the file", an attacker would
set the budget, and nothing would bound it.

**The signature block ends exactly where the footer begins.** Any gap there would make a later
`kdos-pack sign` silently do nothing. The command appends its line at `sig_off + sig_len` and
writes a new footer straight after, which would land in the middle of the file. The old footer at
the end, still naming the old `sig_len`, is the one a reader finds. A footer that leaves a gap is
therefore rejected as not a pack.

**The payload hash is checked before the signature means anything.** The signature covers a small
subject, `kdos-pack-1\n<id>\n<payload sha256>\n`. This has two effects. Verification never holds a
several-hundred-megabyte file in memory. And because the subject names the pack's id as well as its
bytes, a signature cannot be lifted onto the same content under another id. The signature is bound
to the bytes *only* because the bytes were hashed first. The two failures are reported separately,
because a person told "bad signature" when the truth is "bad hash" goes looking for a key problem
that does not exist.

**From format 2 the hash covers the footer too**, with `payload_sha256` and `sig_len` zeroed. The
footer says where the filesystem, the metadata and the icon are. A format 1 pack's digest stops at
`sig_off` and covers nothing after it. A hash that stops there lets those offsets be re-pointed (for
example, `meta_off` into the payload) while the signature still verifies, because it is over bytes
nobody moved. For a format 1 pack, only the `C:` hash of a signed index (see
[The index](#the-index)) covers the footer, since that hash is over the whole file. The two zeroed
fields are the two written after the hash is taken: the digest itself, and the length that grows
each time another key signs an already-signed pack.

**The format number says which span the digest covers**, and it is read from the pack and never
assumed. Format 1 covers `[0, sig_off)`; format 2 covers that plus the footer. Every format from
the oldest one still read (1, `KPK_FORMAT_MIN`) up to the current one is verified the way it
declares, so a pack published under an older format still mounts. A pack written by this tree
declares format 2 (`KPK_FORMAT`).

This rule protects every pack already in use. Suppose the covered span were widened without a new
format number. Every existing pack would answer `HASH`, `kdos-packd` would mount nothing, no box
would compose, and every application in them would stop opening, which is indistinguishable from
corruption.

`kdos-pack restamp <pack>…` is both the repair and the upgrade. It raises the footer to
`KPK_FORMAT`, takes the digest over that format's span, and drops the signature block, since the
block names the digest it replaced. The pack is then signed and its directory indexed again. A pack
already at the current format with an agreeing digest is left alone, signature included.

**Nothing in the pack library mounts, executes or writes outside the file it was given.** A root
daemon links `libkpack`, so every line of it runs as root. The library links `libkbase`, `libksig`
and `libkpkg` and nothing else.

### The metadata blob

The metadata describes the pack: its name, its kind, what it sits on and what it offers. It is flat
`key = value` text, the same shape as a port recipe, so a person can read a pack's description with
`tail -c` and a pager. Three rules govern how it is read:

- Repeatable keys appear once per value.
- An unknown key is ignored, so a pack written by a newer KDOS stays readable.
- A line longer than 1023 bytes is dropped and not cut in half.

`kdos-pack extract-meta` prints the canonical rendering, which parses back to the same values.

| Key | Repeats | Meaning |
|---|---|---|
| `id` | no | The pack's identity: `[A-Za-z0-9._-]`, not starting with `.` or `-`, under 64 bytes. It becomes a filename in the pack store, so this rule is about safety |
| `kind` | no | `base`, `runtime`, `app` or `data` |
| `name`, `summary`, `description`, `category`, `licence` | `description` only | What Discover and `kdos-pack info` show |
| `version`, `release`, `arch` | no | `version` is required; `release` defaults to `1` and `arch` to `x86_64` |
| `requires` | yes | Another pack this one sits on: `rt-gtk`, or `rt-gtk >= 1` with `>=`, `>`, `=`, `<=` or `<` |
| `provides` | yes | A name a `requires` line may name instead of an id |
| `desktop`, `mime`, `command` | yes | What the application offers, for a program that lists a pack without mounting it |
| `needs` | yes | A data pack the application is useless without |
| `graft`, `boxgraft` | yes, up to 8 | Data packs only: where the contents should appear (see [Grafts and data packs](#grafts-and-data-packs)) |
| `env` | yes, up to 8 | `NAME=VALUE` exported into a box whose stack includes this pack; `NAME` must be letters, digits and `_` |
| `size`, `installed`, `launch_cold`, `recommended` | no | The pack file's size and its unpacked size in bytes, a measured cold-launch time in milliseconds, and whether an installer preselects it |

`kdos-pack build` refuses metadata that fails validation. Any of these is a failure:

- a bad id;
- an unknown kind;
- no version;
- a `requires` name that is not a valid id;
- a data pack declaring a desktop entry or a command (a data pack is mounted `noexec`, which
  forbids running programs from it, so either would name something that can never run);
- a `graft` on a pack that is not data;
- a graft path containing `..`;
- a `graft` destination starting with `/`;
- a `boxgraft` destination that is neither an id nor a `~/` path.

### Signature outcomes

When a pack is checked, the result is one of five outcomes. The table says what each means and
whether the pack is accepted.

| Outcome | Meaning | Accepted |
|---|---|---|
| `GOOD` | Verified against a trusted key | yes |
| `NONE` | No signature block at all | yes, unless `KDOS_REQUIRE_SIG` is set |
| `HASH` | The payload hash does not match | no |
| `BAD` | Signed, and no trusted key verifies the signature | no |
| `NOKEY` | Signed, and this machine holds no pack key at all | no |

Trusted pack keys are the `*.pub` files in `/etc/kdos/keys/packs`. KDOS ships one there,
`kdos-packs.pub`. The directory is separate from `/etc/kdos/keys`, the host package ring, which is
the set of keys trusted for host packages. A keyring is a flat read of `*.pub`, so every key in a
directory is trusted for whatever that directory is for. Keeping two directories means a key that
vouches for a set of packs does not thereby vouch for a package repository. The `KDOS_KEYS`
environment variable points `kdos-pack` at another directory.

`NOKEY` is its own outcome and is not reported as a forgery. It is decided before the signature
block is even read. With an empty keyring every signature fails and every failure looks the same,
so this answer names the *machine* and not the file. Reporting it as tampering would send you to
inspect the pack instead of the key directory. A signature that no key in a non-empty keyring
verifies is `BAD`.

This leaves an asymmetry. An unsigned pack is accepted, so a pack that is signed but cannot be
checked is treated more harshly than the same pack with no signature at all. `KDOS_REQUIRE_SIG=1`
in the environment of `kdos-packd` (at install) or `kdos-pack verify` makes `NONE` a refusal too.

### The index

An index is a list of the packs in one directory, so that a program can see what is there without
opening each pack.

`kdos-pack index <dir>` writes `PACKAGES`, an index of every `.kpack` and `.kdelta` in a directory.
It uses the same single-letter shape `kpkg` uses for the host
[binhost](packaging.md#the-binary-host): one stanza (a block of lines) per pack, with a blank line
between. The stanzas are sorted by id, so the same set of packs always produces the same bytes.

| Field | Meaning |
|---|---|
| `P:` | The id |
| `V:` | `version-release` |
| `A:`, `K:` | Architecture and kind |
| `S:` | The pack file's size |
| `C:` | The sha256 of the whole pack file |
| `F:` | The file name, relative to the index |
| `O:` | On a delta only: the pack file it patches |
| `R:` | `yes` when the pack asks to be preselected |
| `T:` | The pack's one-line summary |

The index also carries each pack's display name (`N:`), category (`G:`) and the names of the packs
it requires (`D:`). A reader that links no pack library can therefore present and plan a selection
from one flat file.

With `--sign key`, one signature in `PACKAGES.sig` covers the index, and through each `C:` hash
every pack in it. That is why a pack in a signed index needs no signature of its own. An index
holds at most 512 entries; past that it warns that the rest are not indexed.

## Building a pack

`kdos-pack` is the command you use to make a pack and to examine one. It builds, inspects, signs,
indexes and diffs packs. It is installed on every KDOS machine (`/usr/bin/kdos-pack`), because
capturing a working box as a pack is something you do on the machine you are working on.

To do its work it runs two other programs, `mkfs.erofs` and `zstd`. It executes them through an
argument vector, a list of separate arguments, and never through a shell, so no shell interprets
the names it passes.

| Command | Does |
|---|---|
| `build <dir> <meta> <out.kpack> [--icon FILE]` | Make the filesystem image from a directory and wrap it |
| `assemble <image> <meta> <out.kpack> [--icon FILE]` | Wrap an image somebody else already made |
| `image <pack> <out.erofs>` | Extract the filesystem image alone |
| `info <pack>` | Print the metadata, sizes and signature state |
| `imagehash <pack>` | Hash the image portion alone |
| `uuid <id>` | Print the image UUID derived from a pack id |
| `extract-meta <pack> [--icon]` | Write the metadata blob, or the icon, to standard output |
| `sign <pack> <key>` | Append a signature |
| `verify <pack> [--keys DIR]` | Check the hash and the signatures against `/etc/kdos/keys/packs`, or the keys in `DIR` (`--keys` stands on either side of the pack); exits 2 on `HASH`, `BAD` or `NOKEY`, and on `NONE` when `KDOS_REQUIRE_SIG` is set |
| `restamp <pack>…` | Raise the footer format and re-take the digest |
| `index <dir> [--sign key]` | Write the `PACKAGES` index for a directory of packs |
| `delta <old> <new> [out.kdelta]` | Write the difference between two packs |
| `apply <old> <delta> <out.kpack>` | Rebuild a pack from a delta |
| `keygen <name>` | Make an Ed25519 key pair, `<name>.key` (mode `0600`) and `<name>.pub` |
| `help` | Print the usage on standard output and exit 0; so do `--help` and `-h` |

When the command line is wrong, `kdos-pack` follows the convention of every KDOS program
([The kdos command](../04-programs/kdos-command.md#synopsis)):

- A usage error, a missing operand or a bare `kdos-pack`, prints the usage on standard error and
  exits 2.
- An unknown command prints one line,
  `kdos-pack: unknown command '<word>' — try: kdos-pack help`, and exits 2 too.

The icon must be a PNG. Anything else is refused at build time, because an unusable picture would
still take the icon slot and the launcher would never fall back to its glyph. The signature block
is empty when a pack is built: signing is a separate act, often on a separate machine.

`build` and `assemble` are separate commands because they need different rights. Making the
filesystem image of a container layer must run as root, because only root preserves the overlay
deletion markers and `trusted.overlay.*` extended attributes that layer depends on. (A deletion
marker is how a layer records that a file in a layer below it was deleted.) Wrapping an
existing image, which is what `assemble` does, is an ordinary file operation anyone can do.

### Reproducibility

A reproducible build gives the same bytes from the same inputs, whoever runs it and wherever. Four
`mkfs.erofs` settings make a pack depend on its inputs alone and not on whoever ran the build (the
full command is `mkfs.erofs -zzstd -b 4096 -T <epoch> --all-time --force-uid=1000
--force-gid=1000 -U <uuid>`):

| Setting | Without it |
|---|---|
| `-T $SOURCE_DATE_EPOCH --all-time` | Every inode carries the second it was packed. The epoch defaults to `1735689600`, the value the build phases export |
| `--force-uid=1000 --force-gid=1000` | The builder's own user id rides along |
| `-b 4096` | The block size follows the page size, so the same tree on a machine with larger pages gives a different image |
| `-U <derived from the pack id>` | The UUID is random per build |

The UUID is the identifier a filesystem image carries. Here it is derived by hashing the pack id
alone; the version is not part of it. The UUID lands in the filesystem superblock. A UUID that
changed with the version would make every rebuild a different image even when no file inside had
moved. `imagehash`, which is how you ask whether a rebuild changed anything, could then never
answer "unchanged". The self-test (`testing/selftest.sh`) packs the same tree under two versions
and fails if the two hashes differ. Two versions of one pack therefore share a UUID, which costs
nothing, because nothing mounts a pack by UUID.

`imagehash` covers the image and not the metadata, so it answers only half the question. A metadata
line changes what the pack *declares* without changing a byte of its filesystem. Anything deciding
whether to keep an existing pack has to compare both, or it will keep a pack on which a newly
declared command does not exist.

### Deltas

A delta is a file that holds only the difference between two packs, so that the newer pack can be
rebuilt from the older one and the delta.

`kdos-pack delta` runs `zstd -19 --patch-from=<old>` over two packs and prints how much smaller the
delta is than the pack. It works although a pack is already compressed, because EROFS compresses
per cluster: blocks whose contents did not change come out as identical compressed bytes.

With no output name, a delta is called `<new>--from--<old>.kdelta`. `kdos-pack index` parses that
form back into an `O:` stanza whose id and version are those of the pack it reconstructs.

A delta carries no signature of its own. `kdos-pack apply` rebuilds the pack and does not check it.
It prints a reminder to compare the result with the `C:` hash in the signed index, and a tampered
delta produces a pack that fails that comparison. Nothing in the tree applies deltas automatically.

## Where a pack comes from

This section says how packs are made, how they are brought onto a machine, and what the
installation [medium](../06-reference/glossary.md#medium) carries.

No applications are baked onto the installation medium. The ISO, the disc image KDOS is installed
from, carries the catalogue. The only pack it can carry is the opt-in KDOS base pack described
below.

The packaging step `script/phases/70_image/100_packs.sh` creates the pack store's two directories:

- `/var/lib/kdos/packs/staging` at mode `01777`, a mode that lets every user create files in the
  directory. Staging is the one place an unprivileged write may land.
- `/var/lib/kdos/packs/mnt`, under which packs are mounted.

The mode of the staging directory is set at build time as well as by the daemon. A first boot
therefore does not refuse an import because `kdos-packd` has not yet run.

Packs are made in these ways:

| Route | Makes |
|---|---|
| `kdos-appbox export <file.ktar> <id\|group>…` | One flattened pack per chosen application or data row that this machine has built, tarred into one file to hand over |
| `kdos-box freeze <name> [out.kpack]` | A box's writable upper layer: only what you changed, which by construction holds nothing its base already has |
| `KDOS_PACK_KDOS=1` at build time | The KDOS root filesystem itself as the base pack `kdos`, so `kdos-box create ports base=pack:kdos` gives a running KDOS a clean KDOS to build ports in |

And they are brought in with:

| Command | Takes |
|---|---|
| `kdos-appbox import <file.ktar> [<id>…]` | An exported set, or the named members of one |
| `kdos-box import <file.kpack> [as <name>]` | One pack; with `as <name>`, also creates a box on it |

Both commands copy the file into staging and ask `kdos-packd` to install it, because verification
happens in the daemon and not in the client. `kdos-appbox import` then creates one box per imported
pack with `kdos-box create <id> base=pack:<id>`. A member the daemon refuses is named and skipped,
and the rest of the archive still imports.

### What an export holds

An export is flattened. For each application:

1. a container is created over the built image;
2. `podman export` writes its whole merged filesystem;
3. `kdos-pack build` wraps that.

An exported pack therefore contains its base and runtime as well as the application. It carries no
`requires` line. It also carries no deletion markers of any kind (a
[whiteout](../06-reference/glossary.md#whiteout) is how a layer records that a file below it was
deleted), so nothing has to agree about how a deletion is spelled and no step needs root.

The metadata of an exported pack holds:

- the id, the kind, a version equal to the export time in seconds, the display name and the
  tagline;
- the catalogue rows the pack lane cannot otherwise see. For an application these are an `env =`
  line for each `env` row of its chain, a `command =` line for each `cmd` row and a `needs =` line
  for each `needs` row. For a data row they are its `graft =` and `boxgraft =` lines.

Beside the packs, the archive also contains:

- A `SELECTION` file, one id per line, with a `group` line recording each group that was picked
  above the ids it held. This is what `import` reads when no ids are named.
- A `PACKAGES` index. It is signed when the `KDOS_PACK_KEY` environment variable names a key file
  that exists. Otherwise it is unsigned, and a message says so.

An import stages a signed index beside the packs, so each pack it lists is accepted on that
signature (step 2 of [Installing a pack](#installing-a-pack)). A pack the export built carries no
signature block of its own, so a set exported without a key installs as unsigned.

### What a frozen box holds

A frozen box requires its base. `kdos-box freeze` writes metadata with the id `box.<name>`,
kind `app`, and a `requires` line naming the box's base pack when the base is a pack. An import
then composes the frozen layer over the same base, and does not produce a box that is missing its
own libraries. A box running with an ephemeral upper (see [Composition](#composition)) is frozen
from that upper, with a warning.

### The opt-in base pack

The root-filesystem pack is opt-in because it costs a second `mkfs.erofs` over the whole tree on
every build, for a base most machines will never use. The flag is passed by the `Makefile` and named
in `script/chroot/exec.sh`.

The pack takes this path from the build to a booted machine:

1. It is written to `build/kdos-base/` and not into the pack store. The pack store is *inside* the
   root filesystem, so a pack written there would be squashed into `system.sfs` and the medium
   would carry the tree twice.
2. `script/phases/70_image/110_iso.sh` copies it to `/packs/kdos.kpack` on the ISO9660 filesystem
   (the standard filesystem of a disc image), beside `system.sfs`.
3. A booted medium appears at `/mnt/iso` (see
   [The live medium and persistence](boot-and-init.md#the-live-medium-and-persistence)), and
   `kdos-packd` scans `/mnt/iso/packs` for `*.kpack`, so the pack is usable with nothing installed.

The copy needs the flag as well as the file. `100_packs.sh` also deletes `build/kdos-base/` at the
start of every run, before it decides whether to make a new one, so a pack left by an earlier
opt-in build does not reach later images.

### Building the root-filesystem pack

Three rules govern how the root-filesystem pack is built. The first two are about excluding paths.
Breaking either one wastes real disk space or leaves a base that cannot start. The third is about
ownership. None of the three produces an error that names its cause.

**A base pack must keep its mount points.** Excluding a *directory* removes it. A container root
with no `/proc`, `/sys`, `/dev`, `/tmp` or `/run` to mount onto cannot start at all: the container
engine reports a missing mount point for a container that was created without complaint. The
exclusions are therefore a pattern matching everything *inside* those directories
(`--exclude-regex='^(proc|sys|dev|tmp|run|mnt|media|var/cache|var/log)/'`), not the directories
themselves.

What is excluded by path is what should not be there at all:

- the repository bind mounts `kdos`, `ports` and `build` (a bind mount makes a directory appear at
  a second path);
- the pack store `var/lib/kdos/packs`, because installed packs and their mount points do not
  belong in a clean base;
- podman's own store under `home/kdos/.local/share/containers`.

**A path exclusion is relative to the tree and has no leading slash.** It matches an exact literal,
so a leading slash matches nothing, is not an error, and excludes nothing. The packaging step
therefore tests the flags against a throwaway tree first, with nested and top-level paths. It
refuses to pack at all if a 2 MB directory it excluded comes back.

**A hand-made image must still force ownership.** A box runs with `--userns keep-id`, so the
process inside it is uid 1000 (a uid is the number the kernel knows a user by). Every pack
`kdos-pack build` makes forces uid and gid 1000 so that user owns the tree. The root-filesystem
pack passes the same flags directly, with its UUID from `kdos-pack uuid kdos`. Packed with its
*real* ownership from a root-owned tree, the container user can create nothing anywhere in it. The
box then fails in two stages (permission denied on `/etc/mtab`, then a missing bind destination for
`kdos-boxinit`), and neither message mentions ownership.

## Installing a pack

This section follows a pack from the staging directory into the pack store, and says what is
checked on the way.

`kdos-packd` is the only program on the system that installs or mounts a pack. See
[The daemons: kdos-packd](../04-programs/daemons.md#kdos-packd) for its full interface. In short:

- It runs as root under the service supervisor (`/etc/init.d/59_packd.sh`; see
  [rcS and the service scripts](boot-and-init.md#rcs-and-the-service-scripts)).
- It answers `/run/kdos-packd.sock`, a socket, which is a file that programs connect to when they
  want to talk to the daemon.
- It accepts requests from root and members of `wheel`, the administrators' group. It checks this
  by the peer's credentials rather than by the socket's mode (`0666`).

The client never names a path. Every verb (a request word such as `install`) takes an id out of a
list the daemon itself published. `install` takes a *filename* in the staging directory: no slash,
no `..`, only `[A-Za-z0-9._-]`. The reason is that the daemon acts as root. A daemon reachable from
`wheel` that accepted a path would be `mount /dev/sda2 /etc` from any shell.

`install <file> [<index>]` then goes through six steps:

1. It copies the staged file into a private root-owned file in the pack store. When the request
   names a staged index, it copies that index and its `<index>.sig` the same way. It works on those
   copies from then on, because the staged file belongs to whoever put it in a directory every user
   may write and could be rewritten after a check on it passed. A staged name that is a symlink or
   anything but a regular file is refused. It then opens the copy and validates its metadata.
2. If the request named an index whose signature verifies `GOOD` and which names this id, it
   compares the file's sha256 with the index's `C:` hash and accepts or refuses on that alone.
3. Otherwise it verifies the pack itself. It accepts `GOOD` and `NONE` (unless `KDOS_REQUIRE_SIG`
   is set) and refuses `HASH`, `BAD` and `NOKEY`.
4. If the copy of the same id already in the pack store is mounted, it unmounts it. It refuses the
   install when a box is composed over that copy, so that no later composition puts a new
   application over an old runtime's bytes.
5. It renames the version already installed to `<id>-<version>.kpack`, and renames the private copy
   into place as `<id>.kpack`. The copy was made inside the pack store, so this final step is a
   rename on one filesystem, and installation has no half-finished state. The staged file is
   removed once it has worked.
6. It deletes superseded copies beyond the `retain` setting in `/etc/kdos/packd.conf`, keeping the
   newest by version comparison. The default is `1` and the most is 8. `KDOS_PACK_RETAIN` in the
   daemon's environment overrides the file, and a value below 0 from either counts as 0. The sweep
   runs only after an install.

### Which index an import is judged on

`kdos-appbox import` stages the archive's `PACKAGES` and `PACKAGES.sig` as `<tag>.PACKAGES` and
`<tag>.PACKAGES.sig` when both exist, `<tag>` being the name of the import's own unpack directory, and names that index in every `install` it sends. A set
exported with `KDOS_PACK_KEY` and signed by a key the machine trusts is therefore accepted on step
2. Without both files a pack is accepted on step 3: its own payload hash and its own signature
block.

The index is named by the request and never found by the daemon. Two imports at once, or an import
beside a `kdos-box import`, therefore each judge their packs on their own index. The import removes
its index when it ends.

### Kept versions, rollback and removal

The store's row for an id is `<id>.kpack`. A kept `<id>-<version>.kpack` is never listed or
mounted, and counts as a kept version of an id only when its own metadata names that id.

Two verbs work on installed packs:

- `rollback <id>` swaps the installed pack with the newest kept `<id>-<version>.kpack`, by the
  same version comparison the retain sweep uses.
- `remove <id>` deletes an installed pack.

Both refuse while a box is composed over the pack. Neither has a command-line wrapper; they are
reached by writing the verb to the socket.

## Mounting

Before a box can use a pack, `kdos-packd` mounts it, which makes the files inside the pack appear
under a directory. This section says where packs are mounted from, when they are checked, and how
the mount is made.

Packs live in two places, and each is verified where it can be changed:

| Origin | Path | Verified |
|---|---|---|
| The pack store | `/var/lib/kdos/packs` | At install; not re-hashed on mount |
| The medium | `/mnt/iso/packs` | Hashed and signature-checked the first time it is mounted |

A pack in the pack store was hashed when root wrote it, and only root can write there, so it is not
re-hashed. Re-hashing a several-hundred-megabyte base on every mount would cost a full read of a
file the kernel is about to read lazily anyway.

A pack on the medium has never been verified, and it is mounted straight off the medium with no
copy. It is therefore checked on first mount, which on a slow USB medium costs seconds.
`KDOS_REQUIRE_SIG` is consulted at install only.

That is also why the pack store must be owned by root. If the desktop user could replace a pack in
the pack store, the daemon would mount it unverified, because "it was hashed when root wrote it" is
exactly the reasoning that skips the check.

The daemon re-reads both directories on every request, so a medium pulled out between two
requests is not offered by the second. When one id is in both, the installed copy wins. A pack
you updated is therefore the one that runs, even while the older one is still on the medium.

### How a pack is mounted

Every pack is mounted read-only, `nosuid` and `nodev` under `/var/lib/kdos/packs/mnt/<id>`; a data
pack is also `noexec`. These are standard mount options: `nosuid` stops a file in the pack from
running with its owner's rights, `nodev` stops device files in it from working, and `noexec` stops
anything in it from being run as a program.

There are two routes to the mount. `kdos-appbox status` prints the one in use (`route`) from the
daemon's `status` reply:

- **`file-backed`.** Where the kernel has `CONFIG_EROFS_FS_BACKED_BY_FILE`, it takes the regular
  file as the filesystem source and no loop device is needed.
- **A loop device.** Where the kernel answers `ENOTBLK` or `EINVAL`, the pack goes through a
  read-only loop device, which presents a file as a disk. The daemon sets it up directly with
  three `ioctl` calls (requests made straight to the kernel) rather than by running `losetup`,
  because this is a root daemon and every process it starts runs as root.

Mounts are reference counted: the daemon counts the users of each mount. Taking a box apart does
not unmount. Two boxes often share a runtime. Unmounting it because one stopped would pull the
layer out from under the other, and every path in a running application would vanish. A pack nobody
is using costs a mount entry and no memory, because its pages belong to the page cache, the memory
the kernel uses to hold file contents and reclaims when it is needed elsewhere.

At startup the daemon rebuilds its mount table from `/proc/mounts`. It can be restarted while boxes
are running, and a daemon that forgot a mount would unmount a live box's own root.

## Composition

Composition is how the packs an imported application needs become the one directory tree its box
runs in. This section says how the daemon chooses the packs, where your changes inside the box are
kept, and why each application has a box of its own.

A store-built box has nothing to compose. Its root is a container image built on this machine, so
the container engine assembles the layers itself and `kdos-packd` is not involved. Everything in
this section is the import lane.

An imported application's container root is an [overlay](../06-reference/glossary.md#overlay) of
the packs its stack resolves to, with a writable upper layer on top. The packs are read-only, so
the upper layer is where everything written inside the box lands.

The client asks `compose <box> <id>` and the daemon solves the stack:

1. It follows each pack's `requires` lines, matching an id or a `provides` name.
2. When several packs match, it chooses the newest provider. It compares versions with the same
   routine `kpkg` uses.
3. It mounts the result dependencies first.

The daemon solves the stack because a client that worked out its own could ask for one whose
requirements are not met. The application would then start in a root missing the library it needs.

What the stack holds depends on the pack:

- An exported pack requires nothing, so its stack is itself.
- A frozen box's stack is its layer over its base.
- A data pack in a stack is refused: it is grafted, never composed.

The overlay's `lowerdir` option lists the highest layer first, so the solved order is reversed. The
other way round, the base would shadow the application.

The daemon places the upper layer by asking the filesystem that holds your home directory:

| Where `$HOME` is | Upper layer | Survives a reboot |
|---|---|---|
| ext4, btrfs, XFS or F2FS | `~/.local/share/kdos/boxes/<box>/upper` | Yes |
| tmpfs | `~/.local/share/kdos/boxes/<box>/upper`, on that tmpfs | No: tmpfs is emptied at every boot |
| Anything else, including an overlay (a live session) | `$XDG_RUNTIME_DIR/kdos/boxes/<box>/upper`, on tmpfs | No |

A tmpfs is a filesystem held in memory. The last row exists because the kernel refuses to stack an
upper layer on overlayfs, and a live session's `$HOME` is on the boot overlay. A filesystem the
daemon has not been shown to work on is treated the same way rather than guessed at.

The daemon's `status` reply marks each composed box `persistent` or `ephemeral`, so losing your
work is never silent. `persistent` means the upper layer is in your home directory. A home on tmpfs
is marked `persistent` and still loses the layer at the next boot.

The merged root is mounted at `$XDG_RUNTIME_DIR/kdos/boxes/<box>/root`. The daemon composes at most
32 boxes, each a stack of at most 32 packs.

Every directory the daemon makes for a box under your home or runtime directory is yours, the box's
own directory `~/.local/share/kdos/boxes/<box>` and each one above it included. It walks the path
one component at a time and refuses a symbolic link anywhere in it. The overlay is then mounted
through the descriptors that walk took, for the root, the upper and the work directory alike, and
the unmount walks to the box's directory the same way and does not follow its `root`: the tree is
yours, and a directory swapped for a link between the walk and the mount would otherwise move the
mount, or the kernel's emptying of the work directory, anywhere on the machine. In the mount table
the root appears by its path, and the upper and work directory as `/proc/self/fd/<n>`; a restart
finds a box's upper from where the box's layer belongs, not from those names.

The overlay is mounted with `index=off,metacopy=off,redirect_dir=follow`, against the KDOS
kernel's defaults, so the upper holds nothing that only overlayfs's `trusted.*` attributes make whole.
`kdos-box` snapshots, rolls back and clones the upper with `podman unshare cp -a`, which can read
no `trusted.*` attribute, and a rollback swaps the copy in for the upper directory itself. With
`index` on, the work directory records the upper's file handle and refuses the next mount over the
swapped-in copy as stale; with `metacopy` on, a changed mode or owner of a pack's file is an empty
upper file that reads as zeros once copied; with `redirect_dir` on, a renamed pack directory is an
empty upper one. With none of them made, a changed mode copies the whole file up and renaming a
pack's directory fails with `EXDEV`, which `mv` answers by copying it; a redirect already in a
layer is still followed. A layer made under the kernel's defaults, which is every layer a KDOS v0.2
box wrote, can hold metadata-only files, which a `metacopy=off` mount refuses to look up: the box
would get `EPERM` on each pack file whose mode, owner, times or name it changed. Before it mounts a
box, the daemon walks the upper, without following a link, for files marked
`trusted.overlay.metacopy`; when there are any, it mounts the layer once more with `metacopy` on,
detached where nothing else can see it, and opens each marked file for writing through it, which
copies its data up and drops the mark. That copy-up stamps the file with the moment of the
conversion, so the daemon sets its access and modification times back to the ones it showed
before. It logs how many it copied, and how many it could not
because their pack data is gone. The one marker a copy still loses,
the opaque mark on a directory deleted and made again, is a
[known gap](../06-reference/known-gaps.md#a-boxs-snapshot-does-not-keep-the-directories-it-replaced).

`kdos-appbox` makes the box's private
`bin` and `home` in that directory as you; a box whose `bin` or `home` cannot be made is not
created, because without its own `~/.local/bin` a command it wrote there would land on your
`PATH`, and a container that was made without one is made again at its next start.

There is one box per application, named after the pack. One box composing every installed
application would hit two limits at once:

- An overlay cannot gain a layer while it is mounted, so installing an application would restart a
  container other applications are running in.
- A hundred lower layers do not fit in the 4096 bytes the kernel allows a mount's option string.

Per application, a stack is a few layers, and installing one application disturbs nothing else. The
pages of a shared runtime are shared between boxes because the pack is mounted once. The cost is
one container monitor process per running application.

The merged overlay lives under the runtime directory, a temporary filesystem, so after a reboot the
container's root is gone while the container itself still exists. A box is therefore recomposed
every time before it is started. Composing is idempotent because mounts are reference counted:
composing a box twice gives the same result as composing it once. A box already composed therefore
costs one round trip to the daemon. Without this, a box would work until the first reboot
and then fail to start, with nothing wrong in the box itself.

## The box

A box is the container an application runs in. This section says how a box is created, what it
shares with the rest of your session, and what runs inside it before the application starts. Its
subsections cover how the desktop recognises a box's windows, throwaway boxes, the graphics card
and the environment variables a box is given.

Both lanes create their containers the same way, with `podman create`, and differ only in what the
root is:

- **A store box** (base `image:kdos/<id>`) is created over the image the store lane built for its
  catalogue row, and keeps its own writes in the container.
- **A pack box** (base `pack:<id>`) is created by `podman create --rootfs` over the merged overlay
  directly, with no image. A box composed on first launch records `base=pack:<id>` in its profile,
  so every tool that asks what a box is made of gets the pack rather than an image name.

Both are labelled `manager=kdos-box`, run `--userns keep-id` and use `kdos-boxinit` as their init,
the first process a container starts.

A third kind exists only when somebody asks for it. `kdos-box create <name> base=image:<ref>` over
any other container image is a distrobox container. (distrobox is a tool that runs another
distribution in a container that shares your home directory.) The container is created and
initialised by distrobox's own init, and it shares the session's runtime directory as distrobox
does.

In every case podman handles the hard parts of a container: user-namespace mapping, seccomp (the
kernel's filter on the system calls a process may make), cgroups (the kernel's way of grouping
processes so that they can be counted and limited together), and the `conmon` monitor process that
KDOS tools identify a box by. A launch also waits for the same readiness marker in every case. The
marker is the line `container_setup_done` in the box's log for the container's current start, read
whole. How the check bounds that start, and its fallback for a log podman cannot read, are in
[the launch path](../04-programs/kdos-appbox.md#the-launch-path), step 8.

A box is created with the flag set distrobox uses for the same job, so an application behaves the
same whatever its box is made of, and two things distrobox does not do. What the box shares with
you follows from those flags:

- It shares a user namespace with you (`--userns keep-id`), so the files in your home belong to the
  same user inside and out.
- It shares the host's network and IPC namespaces unless its profile asks for its own. (A
  namespace is the kernel's way of giving a group of processes its own view of one kind of
  resource.)
- It has a process namespace of its own, and so cannot see your processes, unless its profile
  says `processes = shared`.
- `/tmp` and `$HOME` are bound in, and so is `/dev/shm` while it shares the host's IPC namespace;
  with `ipc = private` its `/dev/shm` is its own.
- `/run/media` is bound in, `rslave`, with a shared home: every USB stick and second disk udisks
  mounts there is readable and writable inside the box, including one mounted after the box
  started. A pack box or a store box with `home = private`, and a throwaway box, do not get it;
  a development box always has it, since distrobox binds it in at every start.

Its `/run/user/<uid>` is **its own runtime directory**, `$XDG_RUNTIME_DIR/kdos/box/<box>` on the
host, which holds only:

| Entry | What it is |
|---|---|
| `wl[.<stem>]@<display>` | The box's tagged Wayland sockets, one per launcher, held by `kdos-boxsock` |
| `dbus-proxy` | Its filtered session bus, an `xdg-dbus-proxy` the box's keeper runs; the [keeper](../04-programs/kdos-appbox.md#the-keeper) is a helper process a launch starts for the box |
| `pipewire-0`, `pulse/native` | Hard links (second names for the same file) to the session's audio sockets: a socket's inode is what a `connect()` reaches, so the link is the same socket and the session's directory stays out of the box |
| `at-spi/` | The accessibility bus, linked the same way, only while assistive technology is in use or the user created `~/.config/kdos/a11y` |
| `Xauthority` | The session's X11 cookie, only for a box whose `x11` key resolves to yes |

The session's own Wayland socket (`wayland-1`) and `bus` are never in it. `bus` is the socket of
the session bus, over which the programs of your login session send each other messages. KWin's tag
filters only what reaches the tagged socket. A box that could open `wayland-1` would therefore be
one `connect()` from every interface the tag denies. That is why `kdos-appbox` has no fallback to
the session's socket: a launch whose `kdos-boxsock` fails does not start its application, and the
reason is printed; the box, already started, keeps running.

The box profiles directory is bound read-only over the shared home. KWin reads each box's `grant`
key there, and a box that could write its own profile would grant itself the desktop.

Two more choices apply to every box:

- The box runs with SELinux labelling disabled and AppArmor unconfined. Both are kernel
  access-control systems. The host runs neither, and a profile that is not loaded is a denial
  rather than a policy.
- `/run` and `/run/lock` are tmpfs, because a pack is read-only and `/run` must be writable.

The exact flag set, and what each flag is for, is in
[kdos-appbox: What a pack box is created with](../04-programs/kdos-appbox.md#what-a-pack-box-is-created-with).

The container runs with your own user identity mapped in, so applications see a real non-root
account; many applications refuse to run as root. Ownership grants nothing either way, because
packs are mounted `nosuid`.

**`kdos-boxinit`** is the program that prepares a box before anything else runs in it. It is
installed at `/usr/libexec/kdos/kdos-boxinit` and bind-mounted read-only into every box KDOS
creates at `/usr/libexec/kdos-boxinit`, where it runs as process 1. It:

1. writes records for a user and group matching yours into `/etc/group` and `/etc/passwd`, and a
   locked password into `/etc/shadow`, since nothing logs in to a box;
2. creates your home directory if it is missing, which only happens for a box with a private home;
3. writes `/usr/local/bin/xdg-open`, which hands links and files to the host's OpenURI
   [portal](../06-reference/glossary.md#portal) over the box's session bus (a file by descriptor,
   through `OpenFile`), and links `x-www-browser` and `sensible-browser` to it;
4. writes `/etc/asound.conf` where the PulseAudio ALSA plugin exists, so ALSA's `default` in the box
   is the host's sound server;
5. sets a search path that includes `/usr/games`, and `HOME` to your home directory;
6. prints `container_setup_done`, which the launcher waits for, only after the records above exist;
7. stays alive, reaping exited processes, until it is told to stop.

A launch is a separate `podman exec` and does not inherit that environment, so the launcher sets the
same search path and `HOME` again for every application it starts.

In a box with a PID namespace of its own, the default for a pack box and a store box, the same
program also starts each application. The launch runs `kdos-boxinit --launch` as the box's root,
which makes the application's process with `clone3()` at the first free one of the box's four
*tray pids*, then becomes you in it and runs the application. A tray icon's bus name holds its
pid: `org.freedesktop.StatusNotifierItem-<pid>-<n>` for Chromium and every Electron application.
The box's bus proxy can own only names spelled out in full, so it is given those of the tray pids.
The reason the pids are what they are, and the capability the box's root holds so that it may
choose one, are in [The tray pids](../04-programs/kdos-appbox.md#the-tray-pids).

`kdos-boxinit` is statically linked, which means the libraries it needs are built into the program
file. It runs in a container whose libraries are Debian's, where a binary linked against the host's
C library would look for its loader, the program that loads a binary's shared libraries when it
starts, and not find it.

`kdos-boxinit` replaces a pack's existing record for your user rather than keeping it. A base pack
shipping an account whose home directory is `/` would otherwise give every application `HOME=/`.
No application would then read any configuration in your real home. A boxed application would come
up in its toolkit's default theme rather than the desktop's, with the settings sitting correctly in
a home it never looked at.

### The box's identity on the desktop

This section explains how the desktop tells which box a window belongs to. That decides the
window's icon, its place in the Task Manager and what the box is allowed to do.

Every window a box opens is known to the desktop by the box's **launcher id**: `<box>` for a box
with one launcher, `<box>.<stem>` for each launcher of a box with several.

The program that gives a window this id is `kdos-boxsock`. One `kdos-boxsock` process runs per
launcher, started by the first launch in a session. It binds the launcher's Wayland socket in the
box's runtime directory. (A Wayland socket is the file an application connects to when it wants to
show windows.) It then registers the socket with KWin, the window manager, through the
[security-context](../06-reference/glossary.md#security-context-v1) protocol, with three values:

- the launcher id as the app id;
- the box as the instance id;
- `io.kdos.appbox` plus the state of the box's boundary as the sandbox engine.

A socket registered this way is tagged: every client that connects on it carries those three
values, which it can neither see nor change.

KWin replaces the window's own application id with that app id. The Task Manager, the window rules
and the window's icon therefore all look for a desktop entry of exactly that name, which is what
[the launchers](#reaching-the-desktop) are called. The instance id is what KWin reads the box's
`grant` by, and what the title bar's box glyph and the Task Manager's tooltip name.

The engine carries one of two states, and `kdos-appbox` records which in
`$XDG_RUNTIME_DIR/kdos/boxes/<box>.state`:

| State | Means |
|---|---|
| `confined` (engine `io.kdos.appbox+private`) | The box's own runtime directory with no session Wayland socket and no `bus`, a filtered bus, and no X11 display |
| `tagged` (engine `io.kdos.appbox+tagged`) | The tag holds for clients on the tagged socket, and the box has a way past it: the session's runtime directory (a distrobox box), or an X11 display, through which Xwayland, one client to KWin, draws untagged |

Each box's title bars are drawn in the colour scheme of its accent, by a KWin window rule
`kdos-appbox` writes per box; see
[Window rules KDOS writes](window-model.md#window-rules-kdos-writes).

A pack box runs in a cgroup scope named the way an application's scope is named elsewhere,
`app-kdos-<box>-<n>.scope`. The scope sits under the login session's `delegated` subtree, which
[elogind](../06-reference/glossary.md#elogind) creates because KDOS sets
`DelegateSessionCgroups=yes`. Both parts matter:

- The name is the shape System Monitor and the desktop portal read an application id out of.
- The subtree is the one place rootless podman can apply the profile's `memory`, `cpus` and `pids`.

The scope is used only when the user can write both the `delegated` directory and the session
cgroup's own `cgroup.procs`. The reason is that cgroup v2 refuses to move a process between two
cgroups unless the mover can write the `cgroup.procs` of their common ancestor.

The user can in the graphical session and the session of the user's services, whose cgroups
elogind hands the user, and cannot in a login of root's. Where it cannot, and for every store box,
the box is created under podman's own default instead: started in a login the user owns, it runs
in a cgroup `crun` makes beside the login's `session` cgroup, where the kernel holds it to the same
limits. A scope stays in the login that created it, so a stopped pack box started from another
login, or after that login has ended, is made again in the login the start comes from, and one
made where no scope could be held gets one at its next start from a login that can (see
[Known gaps](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns)).

### Throwaway boxes

`kdos-appbox throwaway [--pack <id>] <file>`, which Dolphin's "Open in a throwaway box" runs,
opens one file in a box made for it and removed when the application exits. The box is a copy of
the boxed handler of the file's type (or of `--pack`). It is named `<launcher-id>.tw<pid>` so its
windows keep the application's launcher id, icon and colour.

The box is sealed. It has:

- no network but loopback;
- an empty private home;
- a writable layer destroyed with the container;
- private devices, processes, IPC and `/tmp`;
- a profile that grants nothing;
- the one file bound read-only at its own path with nothing beside it.

A throwaway is refused while the same single-instance application runs in its own box, because the
file would be handed to that copy over the bus.

### The graphics card and the two profile keys

This section matters when a boxed application should, or should not, draw on the graphics card.

The graphics card reaches a box as device nodes, the files under `/dev` through which programs
talk to hardware. The box profile's two keys govern different halves of it. (A box profile is
`~/.config/kdos/boxes/<name>.conf`; see
[kdos-appbox: Box profiles](../04-programs/kdos-appbox.md#box-profiles).)

`gpu` is the device nodes. A box that shares the host's `/dev` has them, and nothing can be
subtracted from that; a box with a private `/dev` gets `/dev/dri` bound back by this key alone.

`render` is who draws. Its values are:

- `auto`, the default, is resolved against the machine by opening a render node
  (`/dev/dri/renderD*`), not by checking that one exists. A session outside the `render` group
  reaches the same dead end as a machine with no card.
- `software` (or `pixman`, `no`, `off`, `0`, `false`) is a refusal honoured whatever is plugged in.

A box with a private `/dev` and `gpu` turned off resolves to software as well, because it has no
render node to open. A launch that resolves to software gets `LIBGL_ALWAYS_SOFTWARE=1`.

The `render` key is advisory, an environment variable the application may unset, and it governs GL
and EGL only. VA-API (video decoding) and Vulkan (3D drawing) find the render node their own way,
which is why that is the `gpu` key's job.

A boxed client draws with its own Mesa, the open-source graphics drivers installed in the box, and
connects to KWin as an ordinary Wayland client on the tagged socket named in `WAYLAND_DISPLAY`.
Both keys default to the card, because the nodes and the drivers are already there and a box
drawing in software on a machine with a render node gains nothing.

What the tag refuses a boxed client, and the `grant` vocabulary that opens named interfaces again
for one box, are in [The security model: Sandboxed clients](security-model.md#sandboxed-clients).

### The environment a box is given

An application in a box is started with a set of environment variables, the named settings a
program inherits when it starts. This section says where those variables come from. The source
depends on what the box is built on.

**A box with a pack.** Every launch exports the `env =` lines from pack metadata. `kdos-appbox`
asks `kdos-packd` for the metadata of one pack and walks outward from it along `requires`, up to
eight packs. The nearest pack wins, and a value from further out is dropped rather than exported,
so each variable is set once and an application can override its runtime. The pack asked for is the
one named by the box's `pack:` base or, for any other box, the pack whose id is the box's name.

**A store box** (`base=image:kdos/<id>`) has no such pack and no vendor label, so it asks the
catalogue instead. The box is named after its catalogue row, and every launch exports the `env`
rows of that row's whole chain, base first. An application's own row is therefore exported last and
wins a collision with its runtime's. A store box whose chain declares no `env` row gets none.

**Any other box with no pack** gets `QT_QPA_PLATFORMTHEME` from its image's labels: `kde` when the
image carries `kdos.qt-kde-theme`, `gtk3` otherwise, with `QT_STYLE_OVERRIDE=Fusion` added when it
carries `kdos.qt-gtk-theme`.

The full list of what a box receives is in
[kdos-appbox: The environment a box gets](../04-programs/kdos-appbox.md#the-environment-a-box-gets).

A value beginning with `$HOME` has it replaced by your home directory, because a pack cannot know
your user name.

## Grafts and data packs

Some applications need a dataset that is not a program. This section says how such a dataset is
delivered as a pack and how programs find it.

A **data pack** carries a dataset rather than a program, such as KiCad's 3D models or Tesseract's
language files. It is mounted read-only, `nosuid`, `nodev` and `noexec` (a data pack that ships
a binary cannot run it), and it is never composed into a container root.

What makes a data pack findable is its **grafts**: declared placements that the daemon carries out
when asked `graft <id>`. A pack contains no scripts, and no shell runs near one. Each placement is
a symlink, a file that points at another path. There are two graft namespaces, because the
host's data directories are invisible inside a box:

| Key | Lands | For |
|---|---|---|
| `graft` | A symlink under `/usr/share` | Programs on the host |
| `boxgraft` | A symlink under `~/.local/share/kdos/packs/<name>` | Boxed applications, which share your home |

A `boxgraft` destination beginning with `~/` lands at that place in your home instead, for a program
that reads its own fixed directory and takes no variable. A graft's source, the first path, is a
file or a directory inside the pack. The shipped catalogue declares a host graft for the KiCad
models, where the natively built KiCad looks, and both kinds for the Tesseract languages:

```text
graft    data.kicad-packages3d  usr/share/kicad/3dmodels  kicad/3dmodels
graft    data.tesseract-langs   usr/share/tesseract-ocr/5/tessdata/deu.traineddata      tessdata/deu.traineddata
graft    data.tesseract-langs   usr/share/tesseract-ocr/5/tessdata/fra.traineddata      tessdata/fra.traineddata
graft    data.tesseract-langs   usr/share/tesseract-ocr/5/tessdata/spa.traineddata      tessdata/spa.traineddata
graft    data.tesseract-langs   usr/share/tesseract-ocr/5/tessdata/hin.traineddata      tessdata/hin.traineddata
graft    data.tesseract-langs   usr/share/tesseract-ocr/5/tessdata/chi_sim.traineddata  tessdata/chi_sim.traineddata
graft    data.tesseract-langs   usr/share/tesseract-ocr/5/tessdata/jpn.traineddata      tessdata/jpn.traineddata
boxgraft data.tesseract-langs   usr/share/tesseract-ocr/5/tessdata  tessdata
```

The pack is built from Debian's packages, which keep the language files in
`/usr/share/tesseract-ocr/5/tessdata`. KDOS's own `tesseract` reads `/usr/share/tessdata`, a real
directory that `tessdata-eng` installs with the English and script-detection models in it. A graft
cannot replace that directory, so the host rows link each language file into it, one row per file,
and leave out `eng.traineddata`, which is already there. The boxed tesseract is Debian's and gets
the whole directory. A pack's metadata keeps eight `graft` lines and eight `boxgraft` lines
(`KPK_GRAFT_MAX`) and drops the rest; `catcheck.py` fails a catalogue row that declares more.

A graft never replaces something that is not a symlink: an existing real file or directory at the
destination is left alone and logged. The destination's parent directories are made where the root
lacks them, as `/usr/share/kicad` is on a root without the native KiCad, and they stay when the
link is removed.

A box graft is written as root into your home, which is yours to rearrange, so it is made the way a
box's layer directory is. The daemon walks from the home one directory at a time and follows no
link. It makes each missing directory, gives every directory it owns to you and your primary group,
and makes, checks and replaces the link through the directory it opened, then gives the link to you
as well. If `~/.local/share/kdos/packs`, or any directory above it, has been replaced with a link,
the graft stops there with an error, so a root-owned link and a chown never land in the directory
the link points at. An `ungraft` reaches a box graft the same way. It follows a link on the way
only out of a directory that root owns and nobody else may write. Once below your home it follows
none, not even out of a directory that root owns there, so a link of the same name that a swapped
directory now leads to is left in place.

Every graft made is recorded in `pack-manifest` inside the pack store,
`/var/lib/kdos/packs/pack-manifest`, one `<id><TAB><path>` line each and never the same line twice.
The record is what lets `ungraft <id>` remove exactly what was added. Only a symlink is removed,
because a real directory at that path belongs to someone else. Each change rewrites the file whole,
to a temporary name renamed over it, under an `flock` (a file lock) of `pack-manifest.lock` beside
it.

The next paragraphs concern machines with two root slots, called A/B machines (see
[root slot](../06-reference/glossary.md#root-slot)). The record is the store's and not a root's.
On an A/B machine the store is `/home/.kdos/packs`, bound onto `/var/lib/kdos/packs` in both slots,
while a host graft is a link in the `/usr/share` of the root the daemon ran in. The daemon
therefore repairs the links of the root it starts in:

- **Missing grafts are made.** When the daemon starts, before its first request, it makes every
  host graft the record names for a data pack in the store and this root lacks, mounting the pack
  first. A data pack grafted while the other slot was being filled and armed is therefore in place
  in that slot after the switch.
- **Dropped grafts are removed.** An `ungraft` removes the links of the root it runs in and puts
  the paths it dropped on `pack-manifest.ungrafted` beside the record. At start, before regrafting,
  the daemon unlinks each of those paths the record does not name, and only while it is a symlink
  into the store's mountpoints. The other slot's link therefore goes when that slot starts. A later
  `graft` of the same path takes it off the list.

A box graft is under `$HOME`, which both slots share, and needs nothing.

The catalogue's grafts travel with an exported pack:

- `kdos-appbox export` writes a data row's `graft` and `boxgraft` rows into its pack's metadata.
- `kdos-appbox import` reads each pack's kind back from the daemon after installing it. For a data
  pack it sends `graft <id>` instead of creating a box, so the host grafts land under `/usr/share`
  and the box grafts in the importing user's home. The import prints the daemon's
  `<id>: N graft(s)`.

Nothing sends `ungraft`.

In the store lane a data row is built as an image and becomes a box of its own like any other row,
and that image is grafted nowhere. A data set built by `kdos app install` reaches its application
only once it has been exported and imported as a pack.

## What an install carries

This section says what the installer does about boxed applications, and when the ones you chose
are built.

The installer (`kinstall`) installs no boxed applications: the medium carries none to copy, and
nothing is built during the install. What it is given is a set of groups and single applications
(the Applications page ticks groups, and an answer file's `apps` may also name applications by
id), which the installer records for the installed system to build after its first login:

| Route | When | What the install does |
|---|---|---|
| Nothing chosen | No group or application chosen | Makes the pack store's directories and stops |
| At first login | Any group or application chosen | Makes the pack store's directories and writes the chosen group ids, then the ids of the applications chosen alone, to `/var/lib/kdos/apps-pending` on the new system, one a line. It builds and imports nothing |

Nothing is built or imported during the install because `kdos-appbox` works on the running
system and has no way to target another root. A build or an import run from the installer would
land in the live session's pack store and container storage and be lost when the live medium is
shut down. The page shows which route applies before the install starts, so nobody discovers at
first boot that the applications they ticked are not there yet.

After the first login, a pending selection is offered rather than built behind your back:

- Discover lists the applications under "Selected during install".
- A notice says so once for each version of the list, and is withdrawn when the list names
  nothing.
- `kdos app install --pending` builds them from the command line. It tries to remove the file
  after a clean run and keeps it after a partial one, so a partial run loses nothing. It runs as
  you, and the file is root's in a root-owned directory, so even after a clean run the file stays
  until root removes it.

## Reaching the desktop

This section says what is written on the host so that a boxed application can be started from the
desktop and from a terminal.

`kdos-appbox genlaunchers` makes installed applications appear in the application menu, KRunner,
the Task Manager and "Open With", and on your command line. It has four forms:

| Form | Reads | Writes |
|---|---|---|
| `genlaunchers --packs --user` | Every installed or mounted app pack, mounted through the daemon, and every store box | Your own tree |
| `genlaunchers --packs <fs-root>` | Every installed or mounted app pack | The system tree under `<fs-root>` |
| `genlaunchers --packs-dir <dir> <fs-root>` | One extracted pack per subdirectory of `<dir>`, named after the pack | The system tree under `<fs-root>` |
| `genlaunchers <desktop-dir> <fs-root>` | One directory of desktop entries | The system tree under `<fs-root>` |

The two trees the table names are these:

- **The system tree** is `/etc/skel/.local/share/applications`, `/etc/skel/.local/share/icons`,
  `/etc/skel/.config/kwinrulesrc`, `/usr/share/kdos/alien-apps` and `/usr/local/bin`. The build's
  `script/phases/70_image/030_launchers.sh` runs the `--packs-dir` form, which with no packs on
  the medium clears any stale launchers. Its place in the build is in
  [How KDOS is built](../05-developer/how-kdos-is-built.md#packaging-70_image).
- **Your own tree** is the same set under `$XDG_DATA_HOME` (`~/.local/share` when the variable is
  unset), `~/.config` and `~/.local/bin`. Every reader consults it first.

A desktop entry is the `.desktop` file that describes an application to the desktop: its name, its
icon and the command that starts it. The pack forms parse the application's own desktop entries. A
pack carries the real ones, so the existing parser is reused rather than reimplemented against the
metadata. Only `app` packs are read, and only installed or already-mounted ones, so a regeneration
never mounts every pack on the medium.

Store boxes have no pack for the daemon to mount, so they are read another way.
`genlaunchers --packs --user`, and every store install, uninstall or import, does three things in
one run:

1. It copies `/usr/share/applications` out of every store box's image with `podman cp` and reads
   those in the `--packs-dir` shape.
2. It walks the installed app packs.
3. It writes your tree from both.

Your tree is written whole, so a run that read only one source would delete the other's launchers.

A store box's catalogue `cmd` rows become shims and name-to-command rows as well. (A
[shim](../06-reference/glossary.md#shim) is the command on the host that starts the program in its
box.) A command-only application such as `gmic` therefore reaches your prompt with no desktop
entry. With no catalogue to read, or no answer from `podman`, the run is the pack walk alone.

`kdos-box export <box> <app>` adds a launcher for one application in any box.

Each run writes its whole set, because the table, the cache and the shims are written whole, and
dropping any output breaks something visible:

| Output | Without it |
|---|---|
| A desktop entry per application, named by its [launcher id](#the-boxs-identity-on-the-desktop) and carrying `StartupWMClass`, `X-KDOS-Box` and `X-KDOS-Alien=true` | No launcher; and under upstream's own desktop-file id, every boxed window would show a generic icon beside a pin that never lights, because KWin names the window by its launcher id |
| A pack application's icon, copied out of the pack under the launcher id into `hicolor` | The pack's icons are inside the box, where nothing on the host reads them, so `Icon=` would find nothing |
| A MIME cache (`mimeinfo.cache`) beside the entries | File-type associations are never consulted, so no boxed application appears in "Open With" or can be a default handler |
| A name-to-command table (`alien-apps`), with each row's pack and launcher id | The shim cannot find what to run or in which box |
| A shim per application in the binary directory | The application is not a command |
| A window rule per box in `kwinrulesrc` | The box's windows do not wear its colour |

A launcher whose box is gone is removed in the same run.

After writing the user's tree, the run starts `kbuildsycoca6`, the program that rebuilds KDE's
application cache. The menu, KRunner and the Task Manager read that cache, so they see the new
launchers before the command returns.

The details (entry naming, quoting, field codes, the tables that skip or rename entries) are in
[kdos-appbox: Launcher generation](../04-programs/kdos-appbox.md#launcher-generation).

## See also

- [Applications](../02-user-guide/applications.md) — installing and using applications
- [kdos-appbox](../04-programs/kdos-appbox.md) — the launcher, the store lane and the box manager
- [Discover](../04-programs/discover.md) — the software centre's KDOS backend over the catalogue, the packs and the boxes
- [The daemons](../04-programs/daemons.md) — `kdos-packd`'s verbs, files and environment
- [The security model](security-model.md) — mount options, signing and the sandbox
- [Packaging](packaging.md) — the host's separate packaging system
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#applications) — this model compared with
  Flatpak, Snap and distribution packages
- [How KDOS is built](../05-developer/how-kdos-is-built.md#packaging-70_image) — the packaging
  phase that writes launchers and, on request, the base pack
- [The ports catalogue](../06-reference/ports-catalogue.md) — the host's recipes, which this
  catalogue is not
- [Glossary](../06-reference/glossary.md) — pack, box, graft, runtime and the other terms

<!-- book-nav -->
---

*Part III — Architecture, chapter 16.* Previous: [15. Packaging](packaging.md) · [Contents](../README.md) · Next: [17. The security model](security-model.md)

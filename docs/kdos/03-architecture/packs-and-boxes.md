# Packs and boxes

Many graphical applications on KDOS are not installed on the system itself. Each one runs in a
container of its own, called a **box**. KDOS builds the box from Debian packages, or puts it together
from a signed image file, called a **pack**.

This chapter is the machinery behind that. To install and use applications, read
[Applications](../02-user-guide/applications.md). For the commands, read
[kdos-appbox](../04-programs/kdos-appbox.md).

| Term | Meaning |
|---|---|
| Box | A container, run without root, that holds one application or a working environment |
| Catalogue | The list of applications KDOS knows how to build, written as Debian packages |
| Pack | One `.kpack` file: a read-only filesystem image with its description, icon and signatures |
| Runtime | A layer many applications share, such as the GTK or Qt libraries |
| Data pack | A pack that carries files for a program to read, and no program |
| Pack store | `/var/lib/kdos/packs`, where the daemon `kdos-packd` keeps installed packs |

## Two lanes, one box

A box comes by one of two routes:

| | Store lane | Import lane |
|---|---|---|
| Source | The Debian archive and publishers' sites, over the network | A `.ktar` or `.kpack` file, or a pack on the boot medium |
| Verified by | apt. The images built from it carry no KDOS signature | `kdos-packd`, which checks the hash and the signature |
| Time | Minutes of apt for each application | A copy |
| Stored as | podman images named `kdos/<id>` | `.kpack` files in the pack store |
| The box's `base` | `image:kdos/<id>` | `pack:<id>` |

Use the store lane on a machine with a network, and the import lane on one without. After that the
two boxes behave the same.

[Discover](../04-programs/discover.md) chooses for you. If the application's pack is in the pack store
or on the boot medium, Discover uses it, offline. Otherwise it says that it has to reach the Debian
archive, and builds.

## The catalogue

`/usr/share/kdos/appstore/catalogue` lists what can be built. Its source is
`src/system/kdos-appbox/catalogue`. Discover, the installer, `kdos app` and the store lane all read
this one file, so a row you add appears in each of them.

Four kinds of line are rows, and a row reads `<kind> <id> <parent> <apt packages…>`:

| Row | Is |
|---|---|
| `base` | A whole root filesystem. There are two: `base`, which is Debian, and `alpine` |
| `runtime` | A layer over a base or another runtime: `rt-gtk`, `rt-qt`, `rt-kde` (on `rt-qt`), `rt-media`, `rt-sci`, `rt-electron`, `rt-appimage` (on `rt-electron`), `rt-gaming`, `rt-wine` (on `rt-gaming`) |
| `app` | One application, over a runtime or a base |
| `data` | A set of files. There are two: `data.kicad-packages3d` and `data.tesseract-langs` |

A row, its parent, and so on down to the base are the row's **chain**. The other lines add something
to a row:

| Line | Says |
|---|---|
| `image <base> <ref>` | The container image a base starts from |
| `snapshot = <date>` | The date of the Debian archive that packages come from |
| `release <row> <suite>` | A further Debian suite, for this row and the rows on it |
| `env <row> NAME=VALUE` | An environment variable, for every application whose chain has this row |
| `cmd <row> <name>` | A command the row provides that has no graphical launcher |
| `deb <row> github <owner>/<repo> <asset> [<tag-prefix>]`, `deb <row> url <https-url> [<sha256>]` | A publisher's `.deb` |
| `repo <row> <uri> <suite> <component\|-> <key-url> <fingerprint>[,…]` | A publisher's apt repository |
| `bin <row> <tar\|zip\|appimage> <url> [<tail>]`, `bin <row> <format> github <owner>/<repo> <asset> [<tag-prefix>]` | A publisher's archive |
| `sha256`, `sig` | The checksum a `bin` download must match, or the fingerprint and URL of the key that signs it |
| `entry` | The command and desktop entry for a download that has none |
| `grant <row> <name>…` | What the box is allowed from the start |
| `args <row> <program> <flags…>` | Arguments a program needs in a box |
| `about <row> <licence>\|<author>\|<homepage>\|<description>` | Discover's text for a row Debian does not describe. The licence `LicenseRef-proprietary` marks it proprietary |
| `needs <app> <data>` | A data row the application is useless without |
| `graft`, `boxgraft` | Where a data row's files should appear (see [Grafts and data packs](#grafts-and-data-packs)) |
| `group <id> …` | A bundle offered as one choice. The first line of an id is its title, and the others list members |
| `meta <id> <name>\|<category>\|<bytes>\|<tagline>` | The name, the one desktop category, the estimated size and a short description |

Rules for editing it:

- A `meta` line must stand below the row it describes. Above it, the line is dropped without a
  message and the application shows its bare id. Other rows may stand in any order.
- A chain may be 16 rows long at most. A longer one, or a parent that is missing, stops the install
  with a message.
- A group may only name rows that exist and an `app` row may not have the name of a port.
  `imageset.py --check` refuses both.
- Graphics and sound libraries go in the `base` row. In a runtime they would reach only the
  applications on that runtime, and the others would draw and decode video on the CPU.

`snapshot` and `image base` name the same date, so that every machine builds what the release tested.
The self-test fails while they differ. `snapshot = auto` takes the date from the base image instead,
with a warning when it finds none. `snapshot = off` uses the live archive, and then two builds can
differ.

## The store lane

```sh
kdos app install <id|group|deb:package>...
kdos-appbox install --dry-run <id>     # print the build files and stop
```

The install builds one podman image for each row of the chain, from the base up, and then makes the
box. A second application on the same runtime builds only its own image.

Each image is labelled `io.kdos.row` with a digest of its build file and of the row below it. When a
row changes, `kdos app update` sees the difference, builds that row and every row on it again, and
makes the box again with its profile kept
([update](../04-programs/kdos-appbox.md#update)).

Before it starts, the install checks that the disk has room, and refuses if it does not. On a live
session that room is memory. The output of each build goes to
`~/.cache/kdos-appbox/build-<id>.log`, or to the terminal with `-v`. If one application of several
fails, the others stay installed.

### What is checked

| Source | Checked against |
|---|---|
| Debian packages | The archive's own signature, by apt. They travel over plain HTTP from `snapshot.debian.org` |
| `repo` | Only keys with the fingerprints the row names are trusted |
| `deb … url` | The row's sha256, when it has one |
| `deb … github` | That it is a Debian package. The address is the newest release's |
| `bin` | The row's sha256 or signature, before it is unpacked |

A proprietary application is fetched from its vendor by the machine that installs it, under the
vendor's licence, and the install says so first. KDOS hosts none of them.

### A Debian package outside the catalogue

```sh
kdos-appbox install deb:<package>
```

This makes a box named `deb.<package>`, with each `+` written `_`. A trial run of apt chooses what it
stands on: `rt-kde` for KDE Frameworks 6, `rt-qt` for other Qt programs, `rt-gtk` for GTK 3 or 4, and
`base` for the rest.

### An AppImage

```sh
kdos-appbox install appimage:<path>
```

This makes a box named `appimage.<id>` on `rt-appimage`. The file is unpacked into `/opt` of an image, in a
build step with no network. The image's labels hold the name, the version and the SHA-256. See
[AppImages](../04-programs/kdos-appbox.md#appimages).

### Uninstalling

`kdos-appbox uninstall` removes the box, the application's image, and each runtime that no remaining
box uses. It never removes the base image.

## A pack is an image with parts appended

A pack starts with an [EROFS](../06-reference/glossary.md#erofs) image, which the kernel can mount as
it stands. The other parts follow it, and a footer at the end says where they are:

```text
+----------------------------+  offset 0
|  EROFS image (zstd)        |
+----------------------------+  erofs_len
|  metadata, key = value     |  at most 1 MiB
+----------------------------+
|  icon.png                  |  at most 4 MiB
+----------------------------+
|  signatures, one a line    |  at most 64 KiB
+----------------------------+
|  footer, 512 bytes         |
+----------------------------+  end of file
```

The footer is little-endian:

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

A `.kpack` is one pack, a `.kdelta` is the difference between two, and a `.ktar` is an exported set.

### Rules the format keeps

A root daemon reads a pack before anything about it is proved, so the format is strict:

- **A pack that does not parse whole is no pack.** A wrong magic number, an unknown format, an offset
  past the end or sections out of order all give that answer.
- **The signature block ends where the footer begins.** With a gap there, a later signature would
  not be seen, so such a file is refused.
- **The hash is checked before the signature.** The signature covers the pack's id and its hash, so it
  cannot be moved to other content, or to the same content under another id. The text that is signed
  is `kdos-pack-1\n<id>\n<payload sha256>\n`.
- **The format number says what the hash covers.** Format 1 covers everything before the signatures.
  Format 2, which KDOS writes, covers the footer too, with `payload_sha256` and `sig_len` counted as
  zero. Both are still read. Never change what a format covers without a new number, or every pack in
  use stops opening.

`kdos-pack restamp <pack>…` raises a pack to the current format and takes the hash again. That drops
its signatures, so sign it and index its directory again afterwards. A pack that is already current
is left alone.

### The metadata

The metadata is `key = value` text. A key that repeats appears once for each value, an unknown key is
ignored, and a line over 1023 bytes is dropped.

| Key | Repeats | Meaning |
|---|---|---|
| `id` | no | The pack's name: `A-Z a-z 0-9 . _ -`, not starting with `.` or `-`, under 64 bytes |
| `kind` | no | `base`, `runtime`, `app` or `data` |
| `name`, `summary`, `description`, `category`, `licence` | `description` only | What Discover and `kdos-pack info` show |
| `version`, `release`, `arch` | no | `version` is required. The others default to `1` and `x86_64` |
| `requires` | yes | A pack this one stands on, as `rt-gtk` or `rt-gtk >= 1`. `>`, `=`, `<=` and `<` work too |
| `provides` | yes | Another name a `requires` line may use for this pack |
| `desktop`, `mime`, `command` | yes | What the application offers |
| `needs` | yes | A data pack the application is useless without |
| `graft`, `boxgraft` | up to 8 | Data packs only: where the files should appear |
| `env` | up to 8 | `NAME=VALUE` for every box that includes this pack |
| `size`, `installed`, `launch_cold`, `recommended` | no | Packed and unpacked bytes, a cold start in milliseconds, and whether an installer preselects it |

`kdos-pack build` refuses metadata that breaks these rules. It also refuses a data pack with a
desktop entry or a command, a graft on any other kind, and a graft path with `..` in it.

### Signature outcomes

| Outcome | Meaning | Accepted |
|---|---|---|
| `GOOD` | A trusted key signed it | yes |
| `NONE` | It has no signature | yes, unless `KDOS_REQUIRE_SIG` is set |
| `HASH` | The content does not match its hash | no |
| `BAD` | It is signed, and no trusted key verifies it | no |
| `NOKEY` | It is signed, and this machine has no pack key at all | no |

An unsigned pack is accepted by default. To refuse those too, set `KDOS_REQUIRE_SIG=1` in the
environment of `kdos-packd`, or of `kdos-pack verify`.

Every `*.pub` file in `/etc/kdos/keys/packs` is a trusted pack key. KDOS ships `kdos-packs.pub` there.
These keys are separate from the ones for host packages in `/etc/kdos/keys`. `KDOS_KEYS` points
`kdos-pack` at another directory.

### The index

`kdos-pack index <dir> --sign <key>` writes `PACKAGES`, a list of the packs and deltas in a
directory, and signs it as `PACKAGES.sig`. One signature then covers every pack listed, through its
hash, so a pack in a signed index needs none of its own. An index holds at most 512 entries.

| Field | Meaning |
|---|---|
| `P:`, `V:`, `A:`, `K:` | The id, `version-release`, architecture and kind |
| `N:`, `T:`, `G:` | The display name, summary and category |
| `S:`, `C:`, `F:` | The file's size, its sha256 and its name |
| `D:` | The packs it requires |
| `O:` | On a delta: the pack file it starts from |
| `R:` | `yes` when the pack asks to be preselected |

## Building a pack

`kdos-pack` makes, checks and signs packs. It is on every KDOS machine.

| Command | Does |
|---|---|
| `build <dir> <meta> <out.kpack> [--icon FILE]` | Make a pack from a directory |
| `assemble <image> <meta> <out.kpack> [--icon FILE]` | Make a pack from an EROFS image you already have |
| `image <pack> <out.erofs>` | Extract the filesystem image |
| `info <pack>` | Print the metadata, sizes and signature state |
| `imagehash <pack>` | Print the hash of the filesystem image alone |
| `uuid <id>` | Print the image UUID that belongs to a pack id |
| `extract-meta <pack> [--icon]` | Write the metadata, or the icon, to standard output |
| `sign <pack> <key>` | Add a signature |
| `verify <pack> [--keys DIR]` | Check the hash and the signatures. Exits 2 when the pack is not accepted |
| `restamp <pack>…` | Raise the format and take the hash again |
| `index <dir> [--sign key]` | Write the index of a directory |
| `delta <old> <new> [out.kdelta]` | Write the difference between two packs |
| `apply <old> <delta> <out.kpack>` | Rebuild the newer pack from a delta |
| `keygen <name>` | Make a key pair, `<name>.key` and `<name>.pub` |
| `help` | Print the usage |

A usage error or an unknown command exits 2. The icon must be a PNG. Build a container layer as root:
only root keeps the marks by which a layer records deleted files.

### Reproducibility

The same directory and metadata give the same pack on every machine. `kdos-pack` passes these to
`mkfs.erofs`, and an image you make yourself for `assemble` needs them too:

| Setting | Fixes |
|---|---|
| `-T $SOURCE_DATE_EPOCH --all-time` | Every file's time. The default is `1735689600` |
| `--force-uid=1000 --force-gid=1000` | The owner |
| `-b 4096` | The block size, which otherwise follows the machine's page size |
| `-U`, with the UUID from `kdos-pack uuid <id>` | The UUID, which otherwise is random |

The UUID depends on the id alone, so two versions with the same files have the same `imagehash`. That
hash leaves the metadata out. To decide whether a pack has changed, compare both.

### Deltas

`kdos-pack delta` uses `zstd -19 --patch-from`. Without an output name the file is
`<new>--from--<old>.kdelta`. A delta has no signature, and `apply` does not check the pack it
rebuilds, so compare the result with the `C:` hash in a signed index. Nothing in KDOS applies deltas
by itself.

## Where a pack comes from

The installation medium carries the catalogue and no applications. You make packs on a machine that
has the applications, and bring them in on another:

| Command | Does |
|---|---|
| `kdos-appbox export <file.ktar> <id\|group>…` | Packs applications this machine has built into one file |
| `kdos-box freeze <name> [out.kpack]` | Packs only what you changed in a box. It warns when that layer is `ephemeral` |
| `kdos-appbox import <file.ktar> [<id>…]` | Installs an exported set, or the members you name, and makes a box for each |
| `kdos-box import <file.kpack> [as <name>]` | Installs one pack; with `as`, makes a box on it too |

You can also open a `.ktar` or `.kpack` file in Discover. An import skips a pack that is refused, says
so, and goes on with the rest.

An exported pack is whole: it holds its base and its runtime, and requires nothing else. The `.ktar`
also holds `SELECTION`, the ids and groups you picked, and a `PACKAGES` index. The index is signed
when `KDOS_PACK_KEY` names a key file. Without a key the set installs as unsigned.

A frozen box is not whole. It requires the pack it was made on, so that pack has to be installed
first. Its id is `box.<name>`.

### The KDOS base pack

`KDOS_PACK_KDOS=1` on the build command packs KDOS's own root filesystem as the pack `kdos`. The build
leaves it in `build/kdos-base/` and copies it to `/packs/kdos.kpack` on the ISO. Booted from that
medium, a machine can make a clean KDOS box to build ports in:

```sh
kdos-box create ports base=pack:kdos
```

It is off by default, because it costs a second pass over the whole tree and few machines need it.

### Building the root-filesystem pack

`script/phases/70_image/100_packs.sh` makes that pack. Keep three rules when you change it:

- **Exclude what is inside a mount point, never the mount point.** A root without `/proc`, `/sys`,
  `/dev`, `/tmp` or `/run` cannot start as a container.
- **Write a path to exclude with no leading slash.** With one it matches nothing, and gives no error.
  The script tests its exclusions on a small tree first and refuses to pack if one does not work.
- **Force the owner to 1000.** With root as the owner, the box's user can write nothing, and the error
  it gives does not mention ownership.

## Installing a pack

Only [`kdos-packd`](../04-programs/daemons.md#kdos-packd) installs and mounts packs. It runs as root
and answers root and members of `wheel` on `/run/kdos-packd.sock`. A client puts a file in
`/var/lib/kdos/packs/staging`, which anyone may write to, and names it. The daemon takes file names
in that directory and pack ids, and never a path.

To install a pack, the daemon:

1. copies the staged file to a place only root can write, and works on the copy;
2. if the request names a signed index that lists the pack, compares the pack with the index and
   decides on that alone;
3. otherwise checks the pack's own hash and signatures;
4. refuses if a box is using the version already installed;
5. puts the pack in place as `<id>.kpack` and keeps the old one as `<id>-<version>.kpack`;
6. deletes old versions beyond `retain` in `/etc/kdos/packd.conf`. The default is 1, and 8 is the
   most.

An import names the index that came in its own archive. A set that was exported with a key this
machine trusts is therefore accepted on that one signature.

The daemon can also put the newest kept version back (`rollback <id>`) and delete a pack
(`remove <id>`). Both refuse while a box uses the pack. Neither has a command of its own, so an account
in `wheel` writes the request to the daemon's socket:

```sh
echo 'rollback app.scribus' | socat - UNIX-CONNECT:/run/kdos-packd.sock
```

## Mounting

| Packs in | Checked |
|---|---|
| The pack store, `/var/lib/kdos/packs` | When installed, and not again |
| The boot medium, `/mnt/iso/packs` | The first time they are mounted, which takes seconds on a slow stick |

Only root may be able to write to the pack store, because a pack there is mounted without another
check. When both places have a pack, the installed one is used.

A pack is mounted read-only under `/var/lib/kdos/packs/mnt/<id>`, with `nosuid` and `nodev`, and a
data pack also with `noexec`. The kernel reads the file directly (`CONFIG_EROFS_FS_BACKED_BY_FILE`),
or through a loop device where it cannot. `kdos-appbox status` says which.

A pack stays mounted when its box stops, because another box may share it. That costs no memory. You
can restart the daemon while boxes run: it finds its mounts again.

## Composition

A store box's root is a container image, and podman puts its layers together. This section is about
boxes made from packs.

The daemon follows the pack's `requires` lines, mounts each pack it finds, and lays them over each
other as an [overlay](../06-reference/glossary.md#overlay) with a writable layer on top. When several
packs match, it takes the newest. A data pack is never part of the stack. What you change inside the
box is written to the top layer:

| Your home is on | The writable layer is | Survives a reboot |
|---|---|---|
| ext4, btrfs, XFS or F2FS | `~/.local/share/kdos/boxes/<box>/upper` | Yes |
| tmpfs | The same place | No |
| Anything else, a live session included | `$XDG_RUNTIME_DIR/kdos/boxes/<box>/upper` | No |

`kdos-appbox status` marks a box `persistent` when its layer is in your home and `ephemeral` when it
is not. A home on tmpfs is marked `persistent` too, although it is emptied at every boot.

The finished root is at `$XDG_RUNTIME_DIR/kdos/boxes/<box>/root`. It is made again before each start,
because a reboot empties that directory. The daemon composes at most 32 boxes, each of at most 32
packs.

Each application has a box of its own. An overlay cannot gain a layer while it is mounted, so one box
for all applications would have to restart every time you installed one.

The overlay is mounted so that a plain copy of the writable layer is complete, because that is how
`kdos-box` makes snapshots and clones. Two things follow. Renaming a directory that came from a pack
copies it, and a snapshot can lose one thing, described in
[Known gaps](../06-reference/known-gaps.md#a-boxs-snapshot-does-not-keep-the-directories-it-replaced).

## The box

| Kind | `base` in its profile | Its root | Its first process |
|---|---|---|---|
| Store box | `image:kdos/<id>` | The image the store lane built | `kdos-boxinit` |
| Pack box | `pack:<id>` | The composed packs | `kdos-boxinit` |
| Development box | `image:<ref>`, any other image | That image, through distrobox | distrobox's own |

What a box shares with you, unless its [profile](../04-programs/kdos-appbox.md#box-profiles) says
otherwise:

- It runs as you, so files in your home have the same owner inside and outside.
- It sees your home directory, `/tmp`, `/dev` and, under `/run/media`, your USB sticks and second
  disks. A pack box or store box with a private home does not see `/run/media`. A development box
  always does.
- It uses the host's network and its IPC namespace, `/dev/shm` included.
- It does not see your processes. A development box does.

In a pack box or store box, `/run/user/<uid>` is a directory of the box's own. On the host it is
`$XDG_RUNTIME_DIR/kdos/box/<box>`. It holds only:

| Entry | What it is |
|---|---|
| `wl[.<stem>]@<display>` | The box's own Wayland sockets, one for each launcher |
| `dbus-proxy` | A filtered session bus, kept by the box's [keeper](../04-programs/kdos-appbox.md#the-keeper) |
| `pipewire-0`, `pulse/native` | The session's sound |
| `at-spi/` | The accessibility bus, only while assistive technology is in use or `~/.config/kdos/a11y` exists |
| `Xauthority` | The X11 cookie, only for a box whose `x11` key allows it |

The session's own Wayland socket and bus are never there, because a box that could open them would
get round every restriction. For the same reason a launch whose tagged socket cannot be made fails,
with the reason printed, and does not fall back to the session's. The directory of box profiles is
read-only inside every box, so a box cannot give itself more rights.

The full list of flags is under
[What a pack box is created with](../04-programs/kdos-appbox.md#what-a-pack-box-is-created-with). What
a box may ask the desktop for is under
[Sandboxed clients](security-model.md#sandboxed-clients).

### kdos-boxinit

`kdos-boxinit` prepares the box and stays as its first process. It adds your user and group, makes
your home directory if the box has a private one, sends links and files to the host through
`/usr/local/bin/xdg-open`, points ALSA at the host's sound server, and sets `HOME` and the search
path. Then it prints `container_setup_done`, which the launch waits for. In a pack or store box it
also starts each application, in a way that lets a tray icon work
([The tray pids](../04-programs/kdos-appbox.md#the-tray-pids)).

Its file is `/usr/libexec/kdos/kdos-boxinit`, linked statically because a box has another C library.

### The box's identity on the desktop

Each launcher of a box has a **launcher id**: `<box>` when the box has one launcher, and
`<box>.<stem>` for each launcher of a box with several.

[`kdos-boxsock`](../04-programs/daemons.md#kdos-boxsock) makes one Wayland socket for each launcher
and registers it with KWin under that id. Every window opened through the socket carries the id, and
the application cannot change it. KWin uses it to find the window's icon and its place in the Task
Manager, and uses the box's name to find what the box is allowed.

`kdos-appbox` records how closed the box is in `$XDG_RUNTIME_DIR/kdos/boxes/<box>.state`:

| State | Means |
|---|---|
| `confined` | The box has its own runtime directory and a filtered bus, and no X11 display |
| `tagged` | The box has a way round its tag: an X11 display, or the session's runtime directory, as a development box has |

Each box's title bars have the box's colour, by
[a window rule](window-model.md#window-rules-kdos-writes).

A pack box runs in a cgroup scope named `app-kdos-<box>-<n>.scope`, which is the name System Monitor looks
for, in a place where the profile's `memory`, `cpus` and `pids` limits work. Those limits need a login you
own, and not one of root's; see
[Known gaps](../06-reference/known-gaps.md#boxes-are-measured-by-their-processes-and-their-limits-hold-only-in-a-login-the-user-owns).
A store box's bus proxy gets a scope of its own, `app-kdosbus-<box>-<n>.scope`, in such a login. It measures
and limits nothing. It gives the portals the box's name.

### Throwaway boxes

`kdos-appbox throwaway [--pack <id>] <file>` opens one file in a box that is removed when the
application exits. In Dolphin it is "Open in a throwaway box". The box has no network, an empty home,
private devices and `/tmp`, no rights on the desktop, and the one file, read-only.

It is refused while the same application is running in its own box and accepts only one copy of
itself, because the file would then open in that copy.

### The graphics card

Two profile keys decide what a box does with the graphics card:

- `gpu` decides whether the box has the card's device files. It matters only for a box with a private
  `/dev`, which gets `/dev/dri` from this key. A box that shares the host's `/dev` always has them.
- `render` decides who draws. `auto`, the default, uses the card when your session can open it.
  `software` draws on the CPU by setting `LIBGL_ALWAYS_SOFTWARE=1`. An application can ignore it, and
  Vulkan and video decoding do.

### The environment a box is given

Every launch sets the variables the box's layers declare: the `env` rows of the catalogue chain for a
store box, and the `env` lines of the packs for a pack box. The application's own value wins over its
runtime's. `$HOME` at the start of a value becomes your home directory. The full list is under
[The environment a box gets](../04-programs/kdos-appbox.md#the-environment-a-box-gets).

## Grafts and data packs

A data pack carries files such as KiCad's 3D models or Tesseract's languages. It is mounted and never
becomes part of a box. Its **grafts** are symlinks that put the files where programs look:

| Key | The link is in | For |
|---|---|---|
| `graft` | `/usr/share` | Programs on the host |
| `boxgraft` | `~/.local/share/kdos/packs/<name>`, or the `~/` path the line gives | Applications in boxes, which see your home |

For example, this row puts KiCad's models where the host's KiCad reads them:

```text
graft    data.kicad-packages3d  usr/share/kicad/3dmodels  kicad/3dmodels
```

Tesseract's languages are linked one file at a time, because the host's `/usr/share/tessdata` is a real
directory with the English model in it. A graft cannot replace it.

Importing a data pack makes its grafts. Nothing in KDOS asks for them to be removed. To remove them, write
`ungraft <id>` to the daemon's socket, as shown for `rollback` under
[Installing a pack](#installing-a-pack).

- A graft never replaces a real file or directory. It leaves it and writes a line to the log.
- In your home the daemon follows no symlink on the way to a graft. If a directory above it has been
  replaced with a link, the graft fails.
- A pack keeps at most eight `graft` and eight `boxgraft` lines.
- On a machine with two root slots, a graft made in one slot appears in the other when that slot next
  starts, and one that was removed disappears there.

The links are recorded in `/var/lib/kdos/packs/pack-manifest`.

A data row built by the store lane is an image, and is grafted nowhere. Its application sees the files
only after you export the row and import it as a pack.

## What an install carries

The installer builds no boxed applications, because it cannot build into another system. It writes the
groups and applications you chose to `/var/lib/kdos/apps-pending`, one a line, and the new system
offers to build them after your first login:

- a notification says that they are waiting;
- Discover lists them under "Selected during install";
- `kdos app install --pending` builds them from the command line.

The file belongs to root, so it stays after they are built, until root removes it. If some of them fail,
run the command again.

## Reaching the desktop

`kdos-appbox genlaunchers` puts the installed applications in the menu, KRunner, "Open With" and on
your command line. An install, an uninstall and an import run it for you. By hand it is:

```sh
kdos-appbox genlaunchers --packs --user
```

It reads every pack box and store box, writes the whole set again, and removes the launchers of boxes
that are gone:

| Written | In |
|---|---|
| A desktop entry for each launcher, named by its launcher id | `~/.local/share/applications` |
| The cache that puts them in "Open With" | `mimeinfo.cache`, beside the entries |
| The pack's icons | `~/.local/share/icons` |
| [File types](../04-programs/kdos-appbox.md#file-types) that only the box knows | `~/.local/share/mime/packages` |
| A [shim](../06-reference/glossary.md#shim) for each command | `~/.local/bin` |
| The box colours, as window rules | `~/.config/kwinrulesrc` |

To add a launcher for one application of any box, use `kdos-box export <box> <app>`. The other forms
of `genlaunchers`, which the build uses, and the naming rules are under
[Launcher generation](../04-programs/kdos-appbox.md#launcher-generation).

## See also

- [Applications](../02-user-guide/applications.md) — installing and using applications
- [kdos-appbox](../04-programs/kdos-appbox.md) — the commands and the box profiles
- [Discover](../04-programs/discover.md) — the same things in a window
- [The daemons](../04-programs/daemons.md#kdos-packd) — what `kdos-packd` answers
- [The security model](security-model.md) — signing and the sandbox
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#applications) — this model beside Flatpak and
  Snap
- [Packaging](packaging.md) — the host's own packages, which are a separate system

<!-- book-nav -->
---

*Part III — Architecture, chapter 16.* Previous: [15. Packaging](packaging.md) · [Contents](../README.md) · Next: [17. The security model](security-model.md)

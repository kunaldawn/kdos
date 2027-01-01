## About

`kdos-tools` is one binary with many names. Most of the KDOS commands a person types are this
port. It is installed once, as `/usr/sbin/ksvc`, and under its different names it is

- the service supervisor, `ksvc`, and `service` for the conventional name;
- the `kdos` command and its subcommands;
- the console getty wrapper `kdos-getty` (a getty is the program that puts a login prompt on a
  terminal);
- the A/B [slot](../../../docs/kdos/06-reference/glossary.md#slot) tool `kdos-bootctl`;
- the small tools `kdos-banner`, `kdos-shot`, `kdos-sfx`, `kdos-mpctl`, `kdos-share`,
  `kdos-fetch-app` and `kdos-fetch-static`.

`main.c` picks the tool from the name the binary was started under. Every other name is a symbolic
link that `build.sh` makes. When the binary is run as `kdos-tools`, the first argument names the
tool. The names, where each is installed and where each is documented are in
[`ksvc` — 12 names](../../../docs/kdos/04-programs/README.md#ksvc--12-names)
and [The kdos command](../../../docs/kdos/04-programs/kdos-command.md).
`/usr/sbin/service` and `/usr/local/sbin/kdos-getty` come from this package, not from `fs/`.

The package also carries data and desktop entries the commands use:

| File | What it is for |
|---|---|
| `/usr/share/kdos/reasons/` | The reasons corpus that `kdos why` and `kdos explain` browse |
| `/usr/share/kdos/secdb.txt` | The vulnerability database `kdos cve` matches installed packages against |
| `/usr/share/kdos/bundled.txt` | The list of libraries ports compile in from vendored crates, for `kdos cve` |
| `/usr/share/applications/kdos-help.desktop` | The *KDOS Help* menu entry, which runs `kdos help --pager` in a terminal |
| `/usr/share/kglobalaccel/org.kdos.tiling.desktop` | Binds Meta+Shift+T to `kdos tiling toggle` |
| `/usr/share/kglobalaccel/org.kdos.nightlight.desktop` | Binds Meta+Ctrl+Shift+N to `kdos toggle night-light` |
| `/etc/xdg/autostart/kdos-mpris.desktop` | Starts `kdos-mpctl mpris` at a Plasma login where mpd is installed, so Plasma's media keys, Media Player applet and lock screen reach mpd over MPRIS |
| `/etc/xdg/autostart/kdos-speech-sync.desktop` | Runs `kdos speech sync` at a Plasma login, which offers Klipper's Read Aloud action while a voice is installed and takes it away when none is |
| `/usr/share/kio/servicemenus/kdos-share.desktop` | Dolphin's **Send with a Code Word** action, which runs `kdos-share` on the selection |
| `/usr/share/kio/servicemenus/kdos-verify.desktop` | The **Verify** action on every file, which runs `kdos verify --notify` on the selection |
| `/usr/share/knotifications6/kdos.notifyrc` | The notification events the commands post |

`kdos verify` links nothing new. Its SHA-512 is Monocypher's, which is already linked through
`libksig` for signatures.

The `depends` line is mostly programs the binary runs rather than libraries it links:

- `setfont` and `loadkeys` from [kbd](#port-kbd), for `kdos-getty`;
- `ps` and `pkill` from [procps-ng](#port-procps-ng);
- `aplay` from [alsa-utils](#port-alsa-utils), for `kdos-sfx`;
- [croc](#port-croc) and [qrencode](#port-qrencode), for `kdos-share`;
- [curl](#port-curl) and [zstd](#port-zstd), for `kdos update` and `kdos image`, which download
  over HTTPS and read and write zstd streams through the two programs rather than linking either;
- `wl-copy` and `wl-paste` from [wl-clipboard](#port-wl-clipboard), for the clipboard of
  `kdos-shot` and `kdos-share`;
- the PCI and USB name lists of [hwdata](#port-hwdata), files that `kdos hardware` reads for a
  device's vendor and product.

[kdos-pack](#port-kdos-pack) is there for the `kdos app` verbs. They reach it through
`kdos-appbox` when they build, export or import a box.

[basu](#port-basu) provides libbasu, the library every Plasma-facing verb uses to talk over the
session and system bus, the channels through which programs send each other messages. It is opened
at run time and not linked (see Notes).

This port is built in the `42_graphics` phase and not with the other `src/system` programs in
`41_system`. The reason is kbd: it depends on [libxkbcommon](#port-libxkbcommon), which is a
`42_graphics` port.

Some verbs run Plasma programs: `kwriteconfig6`, `plasma-apply-lookandfeel`, `spectacle`,
`kdialog` and `kscreen-doctor`. These are built in later phases and are not in `depends`. Each verb
that needs one finds it on `PATH` when it runs and says so when it is missing.

## Flags

- `"$PORT_SRC"/*.c` — Compile every C file in the port directory into the binary, so a new tool's
  source is compiled without a change to `build.sh`. Its name still has to be added to the table
  in `main.c` and given a link in `build.sh`.
- `-I"$LIBS/libkbase"`, `-I"$LIBS/libkcolor"`, `-I"$LIBS/libkpkg"`, `-I"$LIBS/libkxdg"`,
  `-I"$LIBS/libkproc"`, `-I"$LIBS/libksig"`, `-I"$LIBS/libkpack"`, `-I"$LIBS/libkbuild"`,
  `-I"$PORT_SRC"` — Tell the compiler where to find the headers of the libraries the program is
  built from, and of the program itself. `$LIBS` is `src/libs`.
- `"$LIBS"/libkbase/*.c`, `"$LIBS"/libkcolor/*.c`, `"$LIBS"/libkpkg/*.c`, `"$LIBS"/libkxdg/*.c`,
  `"$LIBS"/libkproc/*.c`, `"$LIBS"/libksig/*.c`, `"$LIBS"/libkpack/*.c` — Compile those libraries'
  own source files into the binary. Every `libk*` library is used this way; see
  [How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).
- `"$LIBS"/libkbuild/kb_json.c` — Compile in libkbuild's JSON reader alone. `kdos privacy` needs
  it to read the document `pw-dump` writes. The rest of libkbuild belongs to the build system and
  is not compiled in.
- `"$LIBS"/libksig/monocypher/*.c` — Compile in Monocypher, the Ed25519 code that verifies
  signatures. It is vendored under libksig, which means a copy of its source is kept there. It is
  the `BSD-2-Clause OR CC0-1.0` in the licence line.
- `-std=gnu11`, `-D_GNU_SOURCE` — `-std=gnu11` selects the C dialect, which the tree's `CFLAGS`
  already names. `-D_GNU_SOURCE` defines the macro that exposes the C library's GNU and POSIX
  extensions.
- `-O2`, `-Wall`, `-Wextra` — `-O2` is the tree's optimisation level, named again. `-Wall` and
  `-Wextra` turn on the compiler's common and extra warnings.

## Notes
`kdos firmware sync` and `kdos hardware` read the firmware map, the kernel log and a module's
aliases through one set of functions, `firmware.h`. The two must agree on which package a file
belongs to, or the report would name a package that the sync does not install.

The table in `main.c` and the links `build.sh` installs have to agree. A name in the table with no
link is a tool nothing can start. A link with no name in the table makes the binary print the
names it knows and exit with status 1.

The bus library is libbasu. It is not linked: `bus.c` opens it with `dlopen`, the call that loads a
library into a running program, when a verb first needs it. The reason is the
[initramfs](../../../docs/kdos/06-reference/glossary.md#initramfs). `kdos-bootctl` is in the
initramfs, and the image step copies it through its link, so what lands there is this whole binary
with its linked closure, meaning every library it needs before it can start. A linked libbasu
would be one more library the initramfs has to carry for a command that never uses a bus there.
See
[`kdos-bootctl`](../../../docs/kdos/03-architecture/boot-and-init.md#kdos-bootctl).

libbasu provides the sd-bus API, the set of functions a program calls to use a bus. A
development host has the same API in libsystemd, which `bus.c` opens when there is no libbasu.
The self-test can therefore drive the Plasma-facing verbs against a private bus on any host.

`elogind/90-kdos-hibernate` is a script elogind runs around every sleep, installed in
`/usr/lib/elogind/system-sleep`. It hands a hibernation to `kdos-bootctl hibernate` and ignores a
suspend. elogind ignores its exit status, so a refusal is made through the kernel; see
[Hibernation](../../../docs/kdos/03-architecture/boot-and-init.md#hibernation).

`kdos hey` and `kdos appid` read KWin's window list over the Wayland wire protocol. `windows.c`
speaks that protocol itself, with a registry, one bind and a request per window. It does not use a
client generated from the protocol file, for two reasons:

- the file comes from [plasma-wayland-protocols](#port-plasma-wayland-protocols), a `43_toolkits`
  port built a phase after this one;
- the generated client would put libwayland-client under the binary the initramfs carries.

The opcodes are those of `plasma-window-management.xml` at interface version 21. No version above
that is bound, so an event KWin adds later is never sent.

`kdos image` (`image.c`) both makes a release's whole-slot image and writes one into the inactive
slot, so the format has one reader and one writer. An image is

- a signed text manifest of every directory, file, link and hard link, with its mode, owner, time
  and SHA-256;
- one full zstd bundle of file contents, cut into parts under the 2 GiB a release asset may be;
- one delta bundle per earlier release. It holds the contents that release lacks, each whole or as
  a `zstd --patch-from` difference against the file the same path held in that release. It also
  holds every file under `/etc` and `/var` whether it changed or not. A running machine has edited
  those, so its copy is seldom the release's. A file that neither the running root nor the delta
  holds sends the machine to the full image.

The difference is taken per file and not over the whole slot. `--patch-from` needs a window
covering its reference, and the window stops at 2 GiB, which one slot with Plasma and the Gear
applications exceeds several times over.

A bundle is never signed. Every object is checked against the manifest's hash before it is kept,
so a tampered bundle costs a download and never a file.

A slot is written by synchronising it, not formatting it: what it or the running root already
holds with the right hash is copied. The slot therefore keeps the filesystem and UUID the
installer gave it, whichever of the four that is. The format refuses a file capability or an ACL
rather than dropping it.

Under `/var/log`, `/var/cache` and `/var/tmp` an image holds the directories and none of the
files. Packages own directories there (`/var/log/cups`), and a slot without them fails
`kpkg check` and is never armed.

`secdb/secdb.txt` is generated by `secdb/vendor.py` from Alpine's security database, on a
development host with network, and committed. The build only installs it. Three more rules apply to
the files under `secdb/`:

- `secdb/corrections.txt` names the rows Alpine recorded under a version upstream never released,
  each with the right version or `drop`. `vendor.py` applies it whenever it writes the table, and
  `vendor.py --corrections` applies it to the committed table offline.
- A match in the table is keyed to Alpine's package names, so a port whose name differs from
  Alpine's carries `secdb =` in its recipe.
- `bundled.txt` is kept by hand: a port whose version bump moves a vendored crate changes its row
  in the same change.

# KDOS settings pages

System Settings is the program where you configure a KDOS machine. Almost every page in it is
KDE's own. KDOS adds six pages for the things only KDOS has:
[boxes](../06-reference/glossary.md#box), the firewall, encrypted DNS, the health check, the
[accent](../06-reference/glossary.md#accent) and the two system slots. It also gives one KDE
page, Backups, a backend of its own.

One more piece works out of sight. KDE's own pages for the machine's name, clock, time zone,
language and keyboard save their settings through three system interfaces. On KDOS the program
that answers those interfaces is `kdos-settingsd`, a root daemon: a program that runs in the
background with the administrator's rights.

This chapter is for you if you use one of these pages and want to know exactly what a switch
does, or if you are changing a page. For each page it says:

- where the page is in System Settings;
- what it shows;
- what it changes, and through which program or bus name;
- what it refuses.

Everyday administration (users, networks, printers, updates) is in
[Administration](../02-user-guide/administration.md). Each page's Help button opens its section
of this chapter (see [Help](#help)).

The table lists the pages. The Port column names the [port](../06-reference/glossary.md#port)
that builds each page. The system bus is the machine-wide D-Bus message channel that programs use
to call the root daemons.

| Page | Where in System Settings | Port | Changes things through |
|---|---|---|---|
| [Boxes](#boxes) | Security & Privacy → Application Permissions | `kcm-kdos-boxes` | `kdos-box` and `kdos-appbox`, as the user |
| [Firewall](#firewall) | Networking | `kcm-kdos-firewall` | `io.kdos.Power1` on the system bus, served by `kdos-powerd` |
| [Encrypted DNS](#encrypted-dns) | Networking | `kcm-kdos-firewall` | `io.kdos.Dns1` on the system bus, served by `kdos-settingsd` |
| [Health](#health) | System, and Info Center | `kcm-kdos-health` | nothing; it runs `kdos doctor --json` and `kdos hardware --json`, and `kdos report` when asked |
| [KDOS Look](#kdos-look) | Appearance & Style → Colors & Themes | `kcm-kdos-look` | `kdos theme` and `kdos phosphor`, as the user |
| [System Versions](#system-versions) | System | `kcm-kdos-system` | `io.kdos.Slots1` on the system bus, served by `kdos-sysupdated` |
| [Backups](#backups) | System | `kup`, with a KDOS backend | Kup's daemon, as the user |

The first six are KDOS's own code. Each is a Qt Quick page, which is the part you see, over a
small C++ controller, which does the work. They are built with CMake against KCMUtils, the KDE
Frameworks library for settings pages. Three rules hold for all of them:

- **No shell.** Every command a page runs is an argument list handed to `QProcess`, Qt's class for
  starting another program. No shell reads the command.
- **No file of its own.** A page never writes the setting it shows; the program that owns the
  setting writes it. So the page, the command line and
  [KRunner](../06-reference/glossary.md#krunner) can never disagree.
- **No privilege.** A page runs with your rights and no more. When it changes a system-wide
  setting it asks a root daemon. The daemon asks polkit, the service that decides whether you may
  make the change, and the [Plasma](../06-reference/glossary.md#plasma) session's polkit agent
  shows the password prompt.

## Boxes

A box is a container an application or a person works in, kept apart from the rest of the
system. The Boxes page shows every box you have and lets you decide what each one may reach.

The list on the left is what `kdos-box list --json` reports. That command lists your boxes in a
form a program can read. The list holds two kinds of box:

- **An application's box** is listed under the application's name and icon. It is either a pack
  box over the application's own [pack](../06-reference/glossary.md#pack), or a store box over
  the image built for it. If the application is gone, the box keeps its id without the `app.`
  prefix.
- **Any other box**, such as a development box made with
  `kdos-box create <name> base=image:<ref>`, keeps its own name and takes the icon of the first
  launcher it exports. Its subtitle names the programs `kdos-box export` put in the menu, two by
  name and an ellipsis for the rest ("Box for Galculator, gedit").

Until you choose a box, the column beside the list is titled Box Settings, says "Choose a box to see
what it may reach", and Defaults is disabled. Once a box is open, the column takes the box's name
and Defaults acts on that box's profile, the file that holds the box's settings. Its values are
`kdos-box`'s defaults for that kind of box: the process list is private for a pack box and a store
box and shared with the host for a development box, as `kdos-box` reads a profile that does not
name it.

You can also open the page on one box directly. Running
`systemsettings kcm_kdos_boxes --args <box>` does that, and Discover's "Runs in a box" badge links
to the page this way.

For the open box the page shows these groups:

| Group | What it holds |
|---|---|
| Lifecycle | The state and how much the box has written to disk, and Start, Stop, Restart, Open Terminal, Recreate, Remove and Export as Archive (a `.ktar` set); Create and Delete Settings for a box with no container |
| Colour | The title-bar colour [KWin](../06-reference/glossary.md#kwin) gives the box's windows: one swatch per installed KDOS colour scheme, and Neutral, the default. Each swatch is a small title bar in its scheme's own colours: the background, a sample of the title text and a stripe of the scheme's accent. A profile naming an accent no swatch shows has Neutral selected, which is the colour KWin then paints |
| Network | Shared with this computer, its own network with internet access, or no network |
| Files | The home folder, and what the box writes |
| Devices and Graphics | Whether the box gets this computer's devices, the graphics card and sound, and how it draws (on the graphics card or the processor) |
| Resources | Memory, processor and process limits, and how long the box may sit idle before it stops |
| Display and Desktop | Whether its windows show, when it may use the X11 display, and which desktop-wide Wayland and bus grants it holds |
| Isolation | Whether it has its own shared memory and message queues, its own process list and an init process |

While the box runs, a banner at the top of the page says how its windows are confined, and why
(see [Confinement](#confinement)).

**Typing a limit.** You type a limit with its unit (`512m`, `1.5g`, `2 cores`, `90m`).

- The page takes the limit when you press Return or leave the field, and then shows it in its own
  spelling.
- Reset and Defaults put a typed limit back as they do any other setting.
- A memory limit under 6 MiB is raised to 6 MiB. That is the floor of podman, the program that
  runs the box's container.
- The mouse wheel scrolls the page over a list or a limit and never changes it. The arrow keys
  step a limit.

**What `kdos-box` says about each setting.** The page reads the box's profile,
`~/.config/kdos/boxes/<box>.conf`. Beside each control it shows what `kdos-box profile <box>`
reports enforces that key. The report can also carry `!` lines. A `!` line is a warning about a
value the box cannot be given. The page places the warnings, and one note, like this:

- Every `!` line is shown beside its key, all of one key's lines in one warning.
- A `!` line that names the profile file, an unknown key or a value its key does not take sits at
  the top of the page, under no control.
- The note on what holds the limits, which is about all of them, sits once under the first limit
  the profile sets, in the order memory, processor, process.

The words are `kdos-box`'s own. The page only sets them as sentences, with a capital first word
and each quoted word or `key=value` in code.

**How a change is made.** A change runs `kdos-box profile <box> key=value` for each key that
changed. The lifecycle buttons run `kdos-box` and `kdos-appbox` the same way, as you and without
root. The page never calls podman itself. A command that fails says so, with the last line it
printed as the reason, or with no reason when it printed nothing. While a command runs, the busy
line shows only that command's output.

### Lifecycle and the states of a box with no container

A box can have a profile and no container. Such a box reads one of two states:

- **Removed — settings kept**: `kdos-box remove` kept its profile. The profile then opens with the
  line `# kept by kdos-box remove`.
- **Not created**: the box was described and never made, including when a create failed.

Neither offers Start, because `kdos-box start` refuses a box with no container. Both offer
**Create**, which runs `kdos-box create <box>` over the profile, and **Delete Settings**, which
runs `kdos-box remove <box> --purge`.

The one exception is a box on a store image whose application is uninstalled. That is either the
application's own box, or one made with `base=image:kdos/<id>`. `kdos-box list --json` reports
its `image` as `absent`. Its image is built only by installing the application, and
`kdos-box create` cannot stand in for that. So the page offers neither Create nor Export as
Archive (which flattens that image). It says instead: "Its application is not installed.
Installing it again from Discover makes this box with these settings; Delete Settings removes
them." Only a box that had a container when its application was removed keeps its settings; the
removal of an application whose box had none (never started, or removed with its settings kept)
deletes the settings too, and the box leaves the list.

A box with a container offers **Open Terminal**, which runs `kdos-box enter <box> --window`. That
opens a window of Konsole, KDE's terminal program, in the box's colours with a shell inside it. It
is the same window KRunner's `box enter` opens.

The page asks before it removes or recreates a box. The confirmations name the box itself, never
a program exported from it: "Remove the box ubu?" and "Create ubu again?". Each says what goes
and what stays:

- **Goes:** the container, every package installed in it (except in a pack box), and the
  launchers exported from it, by name.
- **Stays:** the files in the home folder, the settings (on a remove), and a pack box's writable
  layer, snapshots and home.

After a remove, the page says what happens next. An application's box is said to be created again
the next time its application starts. Any other box is said to keep its settings for Create to
make it again.

Every profile key is in [kdos-appbox](kdos-appbox.md). The desktop-wide grants, which KWin reads
from the same file, are in [KWin](kwin.md#what-a-box-may-bind).

### What takes effect when

Some settings apply at once and others only when the box is made again, and the page tells you
which.

The colour and the grants apply to the next window the box opens. Most other settings cannot
change on a running container: a namespace, a volume or a podman limit is fixed when the container
is made. (A namespace is the kernel feature that gives a container its own view of something,
such as the network; a volume is a folder shared into it; an init process is the first process
in a container, the parent of every other.) So a change to the network, the home
folder, what the box writes, devices, the graphics card, the init process or a limit, on a box
that has a container, is written at once but takes effect only when the box is created again.

Until then a **Recreate banner** lists the settings that differ, after "Changed since the box was
created" (for example "network and shared memory"). Recreate stops, removes and creates the box.
The page learns which settings differ from two places:

- the changes made on the page itself, which it remembers in
  `$XDG_STATE_HOME/kcm_kdos_boxesstaterc`;
- the `!` line `kdos-box profile` prints for a profile written after its container was made, which
  names the keys that differ, so changes made with `kdos-box profile <box> key=value` in a terminal
  are listed too.

When you put a setting back to what the container was made with, it leaves the list, since
`kdos-box profile` then says it "is what the box was created with". How far the report can be
trusted depends on the container:

- A container labelled with what it was made from reports `created = matches` or
  `created = differs`, and the report is the whole truth. Each time the page reads it, a
  remembered setting the `!` line does not name leaves the list. A setting put back in a terminal
  is gone the next time the box is opened.
- A container with no label, such as one `distrobox create` made by itself, reports
  `created = unrecorded`. (distrobox is the tool, a wrapper around podman, that makes a container
  to work in.) A remembered setting then stays listed until the box is made again,
  because the page's memory of its own change is all there is to go on.

While the banner shows, the matching `!` line is not shown beside it, since the two say the same
thing. After a recreate, create or remove, the page reads the report again.

Only a pack box keeps its writes outside its container. Any other box keeps them inside it, so
recreating or removing one deletes them, and the confirmation says so.

### Confinement

Confinement is how firmly a box's windows are held apart from the rest of your session. A boxed
program reaches the screen through a Wayland socket and other programs through a bus. Wayland is
the protocol a program uses to show its windows, and X11 is the older protocol for the same job.
The states below say what the box can reach by each route. `xdg-dbus-proxy`, which they name, is
a program that stands between a box and the session bus and forwards only what the box is allowed.

At every launch, `kdos-appbox` records which boundary held for the box in
`$XDG_RUNTIME_DIR/kdos/boxes/<box>.state`. The banner at the top of the page shows it as one of
these:

| State | Means |
|---|---|
| Confined | The box's Wayland socket is tagged, its private runtime folder has no session Wayland socket and no `bus`, its bus goes through `xdg-dbus-proxy`, and no X11 display is within its reach |
| Tagged | KWin's restrictions apply to the tagged socket, but the box can reach past it: through a runtime folder shared with the session, an unfiltered bus or an X11 display. The reason is shown |
| Not confined | Its last launch had no tagged socket, so nothing marks its windows as a box's |
| Not confined, a distrobox | A running container whose `manager` label is `distrobox`, with no profile under `~/.config/kdos/boxes`, such as the one `kdos-fetch-app` makes and `distrobox enter` starts. The reason reads "It is a distrobox, which shares your home and the session's runtime directory, display and bus." A record, when a launch wrote one, takes its place |

The banner gives the verdict and its reason as two sentences. The reason `kdos-appbox` records
gets a capital first word, unless it opens with a program name, a path or a profile key, and a
full stop.

The distrobox label comes from `kdos-box list --json`'s `manager` field. `kdos-box` makes its own
boxes with `distrobox create` too, so they carry the same label. Each of them has a profile,
though, which may unshare what a distrobox shares, so such a box with no record reads as unknown.

Some boxes have no verdict to show:

- A box that is not running shows no confinement banner, since nothing is held for it.
- Any box with no record reads as unknown, never as confined.
- A running box with no record shows an information banner, with no security level: "Nothing has
  been launched in this box through KDOS yet (an exported launcher or kdos-box run), so how its
  windows are confined is not recorded." Only those launches write the record; a box started by
  `kdos-box start` or entered with `kdos-box enter` has none.

The same state draws the [sandbox badge](kwin.md#the-sandbox-badge) in the box's title bars.

## Firewall

The Firewall page decides which of this computer's services may be reached from the network. It
lists the named services KDOS's firewall knows (`ssh`, `http`, `smb`, `kiwix` and the rest), each
with a switch. For each closed service it also shows how many connection attempts the firewall
has turned away.

The page never shows a port number. The firewall is a table of named services, and opening a port
by number and protocol is refused by design.

When you apply a change, `kdos-powerd` rewrites the file `/etc/nftables.d/50-kdos-services.nft`
whole (the page's note says so). Rules you write by hand belong in another file in that folder,
which is never read or changed.

Above the list the page states the policy:

> Nothing arriving from the network gets in unless its service is open below. Always let in:
> replies to connections this computer made, ping and the error messages networking depends on,
> discovery on the local network (mDNS, and NetBIOS and WS-Discovery replies), file transfers sent
> with kdos share from the local network (UDP 9999 and TCP 9009 to 9013), DHCPv6 replies,
> addresses and name lookups for devices joined to this computer's Wi-Fi hotspot, and name lookups
> from containers run as root.

Each item is a rule of the input chain in `/etc/nftables.conf`, the rule file of nftables, the
Linux kernel's firewall. The input chain is the list of rules applied to everything that arrives
at this computer. The rules let in:

- established and related replies;
- the ICMP and ICMPv6 echo, error and neighbour-discovery types;
- mDNS (UDP 5353);
- NetBIOS name replies (UDP 137 to 137);
- WS-Discovery replies (UDP 3702 from private and link-local addresses);
- `kdos share`'s croc: its announcement (UDP 9999) and its connections (TCP 9009 to 9013), from
  private and link-local addresses;
- DHCPv6 replies (UDP 546);
- DHCP and DNS from `10.42.0.0/16`, NetworkManager's shared pool for hotspot clients;
- from `/etc/nftables.d/40-podman.nft`, DNS on `podman*` interfaces, for rootful podman bridges.
  Rootless boxes share the host's network and need none of them.

The firewall itself is described in [The daemons](daemons.md#firewall) and
[The security model](../03-architecture/security-model.md).

**How the page talks to the firewall.** Both the list and every change go to `kdos-powerd` over
its system-bus interface, `io.kdos.Power1`:

- The page reads `ListFirewallServices` and `ListFirewallKnocks`.
- It holds the switches until Apply. Then it sends one `SetFirewallService(name, open)` per
  changed row, in order, stopping at the first refusal.
- While an apply runs, Reset does nothing, so a reply from the daemon is never matched to the
  wrong request.
- The page follows the daemon's `FirewallServicesChanged` signal, from the owner of
  `io.kdos.Power1` only, and reloads when it holds no unsaved change of its own.

**When the switches are locked.** The page asks polkit, without interaction, whether its own
connection may use `io.kdos.firewall.set`, the same question the daemon asks. If the answer is no,
the page is read-only. If the answer is "yes after a password", the switches stay live and the
daemon raises the password prompt when the change is applied.

### Allow on this network?

Sometimes a program you run, such as KDE Connect, needs to be reached from the network and the
firewall is turning it away. A notification then offers to let it in. It comes from
`/usr/libexec/kdos/kdos-fwask`, started at login by an autostart entry in
`/usr/share/kdos/xdg/autostart`.

Every ten seconds it asks `kdos-powerd` for the knock counts, which count only packets from another
machine. It posts one notification, with **Allow** and **Not on This Network**, when all of these
hold:

- the count rose for KDE Connect, krdp, krfb or kiwix-serve;
- the program behind it is running as the session's user;
- that user has not been asked about it on the current NetworkManager connection.

It asks only about services a session program serves. A rising count on `http` with no web server
running is a scan, and asking about it would teach people to click Allow.

Allow opens the service on every network, because the firewall is one table for the whole machine.
What is remembered per network is the question. It is kept in `$XDG_STATE_HOME/kdos/fwask`, one
line per network and service, so if you declined at a café you are asked again at home. If the
service is opened some other way while its notification is up, the notification is withdrawn, and
that counts as the answer.

An administrator turns the notification off for everyone with a `kdos-fwask.desktop` carrying
`Hidden=true` in `/etc/xdg/autostart`.

It stops on SIGTERM or SIGINT, as at logout. A signal that arrives while it waits on a daemon's
answer takes effect when the answer comes or the two seconds it waits run out.

## Encrypted DNS

The Encrypted DNS page decides who answers this computer's name lookups: the network you are on, or
a service asked over an encrypted connection. It holds one choice, Off, Automatic or one service,
until you press Apply. What each choice means for you, and what to do on a network with a sign-in
page, is in [Encrypted DNS](../02-user-guide/administration.md#encrypted-dns) in the user guide.

**How the page works.** It reads `Provider`, `Unavailable` and `ListProviders` from `kdos-settingsd`
over `io.kdos.Dns1`, and Apply sends one `SetProvider`. After the answer, a refusal included, it
reads the state back and shows that. A service that did not start is therefore never shown as
chosen. A change made elsewhere is shown at once, unless the page holds a choice you have not
applied.

**When it is locked.** The page asks polkit, without interaction, about `io.kdos.dns.set`, as the
[Firewall](#firewall) page does about its own action. Where `dnscrypt-proxy` is not installed or
NetworkManager is turned off, the page says so instead of offering the choices. When encrypted DNS is
already on, the choices stay, because Off is then the way back.

The daemon's half is in [The daemons](daemons.md#encrypted-dns).

## Health

The Health page tells you whether anything on this machine needs attention. It runs
`kdos doctor --json`, the KDOS command that checks the machine, and shows one row per check, under
doctor's own section headings. Then it runs
[`kdos hardware --json`](kdos-command.md#kdos-hardware) and adds a last section, **Devices**, with
one row per device: what it is and whether it works. Each row is one of:

- **passed**;
- **not checked on this machine**, a grey row that does not count toward "checks need attention".
  On the live [medium](../06-reference/glossary.md#medium) the Boxes check is one, since a `$HOME`
  on [overlayfs](../06-reference/glossary.md#overlay) keeps a box's writes only until the session
  ends;
- **a note**, for a device that works in part or is switched off, which is no fault;
- **needs attention**, in the negative colour and named "Needs attention" to a screen reader.

When a device lacks firmware, a message above the list says how to get it. The page runs as you,
who cannot read the kernel log; `sudo kdos hardware` in a terminal reads it too.

The page has four controls:

- **Check Again** (F5) runs both again.
- **Copy to Clipboard** copies the checks as `kdos doctor` prints them in a terminal, and the
  devices under them.
- A filter narrows the rows.
- **Save Bug Report** runs [`kdos report`](kdos-command.md#kdos-report), which writes one redacted
  file into your home to attach to an issue. A message names the file, with Show in Folder, or
  says why it could not be written.

The page changes nothing on the machine, so it has no Apply.

Doctor exits 1 when a check warned, and the page shows that as a report like any other. It shows an
error only for another exit status, output that is not a report, or a `kdos` command that cannot
be started. Devices that could not be read are one row saying why, and never hide the checks.
What doctor checks is in [The kdos command](kdos-command.md#kdos-doctor).

### About this System

The same port adds six KDOS rows to System Settings' About this System page. The rows are named in
`/usr/share/kdos/xdg/kcm-about-distrorc`. Each is a shell script in `/usr/libexec/kdos`:

| Script | Row | Shows | From |
|---|---|---|---|
| `about-slot` | System slot | The A/B slot, its version and state, with the previous slot; `One root` on a single-slot install; `Live medium` on the live system | `/run/kdos/slot.json`, or the boot entry's `kdos_slot=`, `/etc/os-release` for the version, and an overlay root in `/proc/mounts` |
| `about-update` | Update key | The key that verified the last update offered, and when | `/var/lib/kdos/update.json` |
| `about-tree` | Ports tree | The commit and date of the recipe tree | `/ports/TREE` |
| `about-accent` | Accent | Your KDOS accent, and the login screen's when it differs | `~/.config/kdos/accent` or Plasma's colour scheme, and `/etc/kdos/accent` |
| `about-libc` | C library | musl's version | kpkg's record, `/var/lib/kpkg/db/musl` |
| `about-boxes` | Boxes | How many box profiles you have | `~/.config/kdos/boxes` |

These scripts follow strict rules, because of how Info Center runs them. Info Center runs each
script twice on its interface thread, the one that also draws its window, and it ends System
Settings when one prints fewer than two lines. So:

- every script prints a label (ending in a colon, like Info Center's own) and a value on every
  machine and on every error, `Unknown` when it knows nothing;
- each reads only small state files, never asks podman, the
  [ESP](../06-reference/glossary.md#esp) or the network, and sets its own `PATH`.

`testing/aboutcheck.sh` runs each on a booted image and asserts the two lines and a run under
100 ms.

## KDOS Look

The KDOS Look page does the two things the stock appearance pages cannot. It carries an accent
past Plasma to the rest of the machine, and it switches
[Phosphor mode](../06-reference/glossary.md#phosphor-mode). The eight accents themselves are also
colour schemes and global themes on the Colors and Global Theme pages; this page reaches
everything else.

**The accent.** Clicking a swatch runs `kdos theme <accent>`. That command sets the global theme
and also repaints open Konsole windows, the Qt 5 palette, the lock and login screens, the splash,
the boot menu and the text consoles. They change at different times:

| What | Changes |
|---|---|
| Plasma, open terminals, the lock screen | At once |
| The login screen | The next time it is shown |
| The text console | At a virtual terminal's next login prompt, when `kdos-getty` loads the `/etc/vtrgb` that `kdos-bootctl theme` rewrote |
| The splash, and the boot menu where `/boot/efi` exists | At the next boot |

The hint under the swatches says the same.

The list of swatches is the one `kdos theme list` prints, so the page offers no accent the command
would refuse. Each swatch is painted from its own `KDOS<Title>.colors`, the colour scheme file of
that accent. An accent whose scheme is not installed is listed but cannot be picked. A frame marks
the current accent, and a ring in the focus colour outside it marks the swatch the keyboard is on.

There is no Apply, because setting an accent is a command that repaints the machine, and one runs
at a time:

- A second click while one is running is refused rather than queued.
- So is any click while [kded-kdos](plasma-shell.md#kded-kdos) is running `kdos theme`, because
  two runs at once would write the same files in an order nobody chose.
- A refused press is announced to a screen reader as "Not applied:" followed by what is running.

What setting an accent changes is in [The kdos command](kdos-command.md#kdos-theme).

**Using the swatches from the keyboard.** The swatches are one radio group:

- a screen reader hears each as a radio button, checked where it is the current accent;
- Tab stops once in the group, on the current accent (a swatch that holds the focus when the accent
  changes elsewhere keeps its stop until the focus leaves it);
- the arrow keys move the focus between swatches, wrapping and skipping one that cannot be picked,
  without applying anything;
- Space or Enter applies the focused swatch, as a click does.

The swatches stay enabled while a run goes, with the busy line under them saying so. The focus
stays on the swatch a key applied, and a screen reader hears no state change on the other seven.

When the run ends and `kdos theme list` reports the new current accent, the swatches update in
place, so the focus stays where it was. A refresh that finds the list unchanged leaves the swatches
as they are. A list that adds, drops or reorders an accent rebuilds them, and the focus goes to the
swatch in the same place, so it stays in the group.

**Where the accent is held.** An accent lives in three places, and below the swatches the page
compares them:

- Plasma's colour scheme, `kdeglobals [General] ColorScheme`;
- the KDOS accent the terminals and command-line tools wear, `~/.config/kdos/accent`;
- `/etc/kdos/accent`, which the screens before login wear.

The line under the swatches names what each surface wears. Two details shape it:

- The login screen wears the [greeter](../06-reference/glossary.md#greeter) set under
  `/usr/share/kdos/greeter/<accent>/`, which for the light `paper` accent is its dark partner
  `bone`, so the line names the partner.
- The boot menu is named only where `/boot/efi` exists, so a live medium, whose menu cannot be
  recoloured, is not told its menu changes.

Plasma's accent can get ahead of the rest of the machine. When it does, **Repaint Everything**
runs `kdos theme --from-plasma <Plasma's accent>`, the same command kded-kdos runs, so Plasma's
choice is kept and not applied twice.

The page follows kded-kdos over `io.kdos.Kded1`:

- while the module is carrying an accent down, the page is busy and starts nothing;
- when its last run failed while the accents still disagree, the reason is shown above Repaint
  Everything.

The page asks the module with D-Bus activation off. Activation is the bus starting a program
that is not running when something calls it. With it off, a page opened outside a session never
starts a second kded.

**Phosphor mode.** This section reads `kdos phosphor status --json` and holds:

| Control | Runs |
|---|---|
| Phosphor mode on or off | `kdos phosphor on` or `kdos phosphor off` |
| Preset: Subtle (a soft glow and vignette) or Retro (scanlines and a curved screen, which lowers contrast) | `kdos phosphor preset subtle` or `preset retro` |
| Draw over fullscreen windows | `kdos phosphor fullscreen on` or `off` |
| Terminus in Konsole and for fixed-width text | `kdos phosphor terminus on` or `off` |

Fine-tune… opens the CRT effect's own settings, where strength, scanlines and curvature are set by
hand. The page then shows the preset as Custom, and picking a preset replaces the tuning.

The page also carries two notes:

- turning the mode on with the Bone or Paper accent switches to Phosphor, and turning it off puts
  the accent back;
- when animations are off, the power-on, degauss and power-off motions stay still.

Under software rendering, where the processor draws the screen in place of a graphics card, the
switch and every option are disabled together. The mode can never come on there, and an option
recorded for it would wait for an `on` that is refused. A mode already on keeps them, so it can
still be changed and turned off. A sentence says why, from the status record's `refusal`: the mode
needs GPU rendering, or a running Plasma session. A `kdos` command without the `phosphor` verb
leaves the section saying the mode is not available. What the mode does is in
[KWin](kwin.md#phosphor-mode).

The page never writes `kwinrc`, `kdeglobals` or a Konsole profile itself.

## System Versions

System Versions shows the versions of KDOS kept on this computer and which one is running. A
computer installed with two [slots](../06-reference/glossary.md#root-slot), A and B, keeps two
whole systems: an update goes into the one not in use, and the computer can go back to the other.

Each slot has a form with its version, the date it was built, its kernel and its state, in these
words:

| The page says | What it means |
|---|---|
| Running now · Confirmed: the version this computer starts | This is the version in use, and the one every restart starts. |
| On trial: kept once this session is confirmed | A new version is running for the first time; it is kept once a session has run for a minute, or, on a computer that logs nobody in automatically, once the login screen has. |
| Starts once at the next restart | The next restart tries this version once. |
| Running for this boot only: the computer starts slot A next time | This version was picked at the boot menu; the next restart goes back to the version named. |
| Set aside: you started the other version from the boot menu | A version waiting to be tried was skipped by picking the other at the boot menu. Nothing went wrong with it. |
| Did not start: the computer went back to the other version | A version on trial did not start properly, and the computer went back by itself. A banner above the forms says so. |
| Incomplete | An update stopped while writing this slot; the line below the state says how to write it again. |
| Installed, not in use / Empty | The slot holds a version nobody is running, or nothing. |

**Going back to the other version.** Where there are two versions, the one that is not running
carries the page's one button, **Start This Version Next Time**. The button is absent when that
version is already set to start next or an update left it incomplete. It starts that version once
at the next restart: the previous version after an update, or the new one again after going back.

The page asks first. It tells you:

- that the version is kept when a session runs for a minute (or, without automatic login, when the
  login screen does);
- that a version that does not get that far is undone by itself;
- that programs installed and settings changed in one version are not in the other, but everything
  under `/home` is the same in both.

Once you agree, a banner offers **Restart Now**, or **Keep** followed by the current version's name
to call the restart off.

**Updates.** Under Updates the page says where updates come from (the KDOS releases, a folder or
removable medium, or another address), whether one is available or ready to install, and why the
last one stopped. Updates are installed from Discover, and the page's Discover button opens it. On
a computer installed with one version the page has no Discover button, and the Updates section
names the terminal commands that install an update instead. Installing software chooses whether
programs are downloaded prebuilt or built on this computer (see below).

### How the page works

The rest of this section is the detail behind the page: its states, its prompts and the calls it
makes.

**Slot states.** The page shows KDOS's root slots: the version, build date, tree commit and kernel
each holds, and the state each is in. The states are confirmed, on trial, visiting, failed, set
aside (`abandoned`), installed, incomplete and empty.

- **Visiting.** A slot that is running but neither confirmed nor on trial was picked at the boot
  menu. It reads "Running for this boot only: the computer starts slot A next time" (naming the
  other slot), whatever state the server sends for it. Visiting ranks ahead of failed, set aside
  and incomplete, as in [`kdos-bootctl status`](kdos-command.md), because it is the root in use.
  `kdos-bootctl`'s `visiting` state reaches `ListSlots` as the state "visiting".
- **Running now** is put in front of the confirmed state alone, since every other running slot is
  on trial or visiting.
- **Failed.** Only a trial that ended unconfirmed is reported as a version that did not start
  properly.
- **Set aside.** A trial skipped by picking the confirmed version at the boot menu is not a
  failure. `kdos-sysupdated` passes `kdos-bootctl`'s `abandoned` state on in `ListSlots`
  (`abandoned` true, `state` "abandoned"), and the page reads it as "Set aside: you started the
  other version from the boot menu", in the ordinary text colour, with no banner.

A machine installed with two slots shows both, A and B. One installed with a single slot shows
that one, under "This computer has one version of KDOS" (below). Only where there are two does the
page carry Start This Version Next Time, which arms a one-boot trial of the other slot through
`Try`.

**Starting other programs.** The update source shown is the `tree =` line `kdos update` reads. The
Discover buttons and Install KDOS start their program through
[KIO](../06-reference/glossary.md#kio) under its desktop name (`org.kde.discover`,
`kdos-installer`), so its window comes to the front, including a Discover window that is already
open.

**The Start Next Time prompt.** Start This Version Next Time asks first, in a prompt titled "Start
Next Time?", at most 24 grid units wide. It names the version the next restart starts once, and
says:

- that the version is kept when a session runs for a minute, or, on a computer
  [SDDM](../06-reference/glossary.md#sddm) does not log in automatically, when the login screen
  does;
- that a version that does not start goes back to the confirmed one by itself;
- that programs installed and settings changed in the confirmed version since the last update are
  not in the other, because each slot is a whole system, while what is under `/home` is the same
  in both.

The prompt is a dialog window of System Settings, and it behaves like this:

- It is modal to the whole program, which means the rest of System Settings waits for it. KWin
  keeps it above the System Settings window.
- It has no taskbar entry of its own and no maximise button, since it is held at its own size.
- Minimising it minimises System Settings with it, and restoring System Settings brings the prompt
  back.
- Until it is answered, the whole window takes no input: a click on the sidebar or the footer
  neither changes the page nor dismisses the prompt.

How the prompt looks:

- Where KWin runs its compositing effects, its Dialog Parent effect dims the whole System Settings
  window while the prompt is open.
- Under software rendering (a virtual machine's llvmpipe) that effect does not load and nothing is
  dimmed. The prompt draws no dim of its own, which would darken the page alone and leave the
  sidebar looking live.
- The prompt has the view's background, square corners and an edge drawn halfway between that
  background and the view's text, so it stands apart from the page on a dark colour scheme as well
  as a light one.
- On a platform with no second window it falls back to a sheet with rounded corners inside the
  page, which fades the page toward the window's background and blocks only the page.

**Refusals.** The system versions service can refuse Start Next Time or Keep: no administrator's
password was given, or `kdos-bootctl` refused. The refusal is then shown above the page until the
trial it was about changes. Once a trial is armed or called off by any route, the refusal is
cleared and the banner says what the next restart does.

**One slot, or none.** A machine with no boot state shows no slot forms.

A machine installed with a single system slot shows "This computer has one version of KDOS" and
says there is no previous version to go back to. The running slot's form stays below it, and the
absent slot has none. Its Updates help says that an update is installed from a terminal:

- `sudo kdos update fetch` downloads it;
- `sudo kdos update apply` installs it, written over the running system and taking effect after a
  restart, with no previous version to go back to.

`sudo` runs one command with the administrator's rights. The fetch comes first, because `apply`
on its own installs nothing newer than the tree already in `/ports`. On such a machine
`kdos-sysupdated` fetches only the [binary-host](../06-reference/glossary.md#binhost) index of the
tree in place and prepares no update, so Discover installs none and the page shows no Discover
button.

A machine with two slots is told instead: "It goes into the slot not in use and starts after a
restart. It is kept when a session runs for a minute, or, on a computer that logs nobody in
automatically, when the login screen does; a version that does not get that far is undone by
itself."

**An incomplete slot.** A slot an update began writing and did not finish is incomplete.
`kdos-sysupdated` passes `kdos-bootctl`'s `incomplete` state on in `ListSlots` (`incomplete` true,
`state` "incomplete", `bootable` false). Its form:

- is titled "Slot B" (or "Slot A"), and its State reads "Incomplete";
- has no Version, Built, Tree commit, Kernel or Encryption rows, because the version its record
  names is the system the update began overwriting;
- has no Start This Version Next Time button;
- says below the State: "An update stopped while writing this slot. The next update writes it
  again; to write it at once, run kdos update apply --mount as root."

The page shows that sentence whatever `reason` the server sends, since it names the command that
refills the slot when no newer release is coming. It is plain text, without code quoting, and names
no `sudo`, because an account the installer made outside `wheel` runs it with `su -c`.

**The live medium.** On the live medium (`Live` on `io.kdos.Slots1`) the page names the live
session: it runs from the installation medium, keeps no versions and is not updated. The page shows
neither the update source, the Installing software section nor the Discover button, and its one
button, Install KDOS, starts `kdos-installer-gui`.

**Installing software.** This section decides how a program you install arrives: downloaded ready
to run, or built from its source on this computer. Its two choices are the `install =` and
`build-deps =` lines of `/etc/kdos/update.conf`, read from `io.kdos.Slots1`'s `InstallRoute` and
`BuildDeps`:

| Choice | Options | Line |
|---|---|---|
| Install programs: | Download them prebuilt; Build them on this computer | `install = prebuilt\|source` |
| When building, what a program needs: | Download it prebuilt; Build it too | `build-deps = prebuilt\|source` |

They are what [`kdos update install`](kdos-command.md#install-routes-and-groups) does from a
terminal when no flag names a route, and what a build gets for each dependency the machine lacks.
Discover offers both routes for every program the binary host holds, labelled "Prebuilt" and
"Built from source", and opens the one the first choice names
([Discover](discover.md#host-software)). A program keeps the route it came by at every update.
Apply sends both with `SetInstallRoute`, and Defaults sets both to prebuilt.

**Privilege.** The page holds no privilege and touches no file of the boot state. Every change is a
call to `io.kdos.Slots1` on the system bus, served by `kdos-sysupdated`, which asks polkit before it
acts:

| Call | Polkit action | Default for the active session |
|---|---|---|
| `Try`, `CancelTry` | `io.kdos.slots.try` | an administrator's password, kept for a while |
| `SetChannel` | `io.kdos.slots.channel` | an administrator's password, kept for a while |
| `SetInstallRoute` | `io.kdos.slots.install-route` | an administrator's password, kept for a while |

`Try` runs `kdos-bootctl try <slot> 1`, and a refusal from `kdos-bootctl` is shown in its own words.

**The update source.** A location is written whole into the `tree =` line of
`/etc/kdos/update.conf`, so a path or address holding a space or a control character is refused
before it is sent.

Another address must be an `https://` or `file://` one, because `kdos update` fetches only with
curl's `--proto =https,file`. The page handles an `http://` address like this:

- It shows "Updates are read from an https or file address." under the field.
- Apply refuses it with the same sentence without calling the service.
- The edit stays unsaved, so Reset brings back the saved source and the window title keeps its `*`.
  System Settings enables Apply and Reset from one unsaved-changes flag, so Apply stays enabled
  beside the error.
- `SetChannel` itself also refuses such an address with `InvalidArgs`
  ("not an update channel: <value>").

The channel names where the recipe tree comes from; the binary host and the slot image keep their
own `binhost =` and `image =` lines.

The interface is `io.kdos.Slots1.xml` beside the page's sources, and both sides are held to it: the
page's tests generate their fake server from it, and `kdos-sysupdated` serves the same members. How
slots are chosen at boot is in [Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection),
and how an update fills one in [Discover](discover.md#system-updates).

## Backups

The Backups page is where you set up backup plans. The page is Kup's, from Plasma. KDOS builds
Kup with a backend for restic, a backup program that encrypts what it stores. The backend is
carried as a patch written for upstream. With it a plan can be an
**Encrypted Versioned Backup** beside Kup's own rsync and bup types. A restic plan:

- initialises an empty destination, checks the repository when asked, and saves a snapshot tagged
  `kup`;
- keeps the password in the session's wallet, in the folder Kup, keyed by the repository's location,
  and never shows it back. The password reaches restic through a pipe on file descriptor 3, never as
  an argument or an environment variable. A plan may name a password file instead, which must be
  readable by its owner alone;
- with Remove Old Backups Automatically, keeps every snapshot of the last two days, then one a day
  for a month, one a week for six months, one a month for two years and one a year after that,
  counted from the newest snapshot. It removes only `kup`-tagged snapshots, so snapshots
  `kdos backup` saved into the same repository are never removed by Kup;
- is checked before each backup when Verify integrity of backups is on, and a failed check's
  notification offers Repair (the index repaired, then the repository checked again). The check
  is `restic check` without `--read-data`: it proves the index and the packs' structure, not the
  bytes inside them, so damage to a pack's contents that keeps its size passes it. `restic check
  --read-data` on the repository reads every byte;
- is saved, pruned by that policy, browsed and its log read from the Backup Status applet in the
  system tray (Save Backup, Prune Old Backups, Show Files, View Log); the applet has no check
  action;
- starts with `~/.restic` as its destination when restic is chosen for a new plan, where Kup's own
  default is bup's `~/.bup`. The repository is left out of its own snapshots wherever it is.

You can also look inside a backup from the file manager. Dolphin browses a restic repository
through the `restic:` KIO worker, one folder per snapshot. It reads with `restic --no-lock`, so it
works on read-only media and while a backup runs. `kdos backup` is the same engine from the command
line ([Administration](../02-user-guide/administration.md)).

## kdos-settingsd

`kdos-settingsd` is the root daemon that lets KDE's own pages change the machine's name, clock,
time zone, language and keyboard. This section says what it does when one of those pages saves.

KDE saves those settings through three D-Bus interfaces that systemd defined, never by writing
files. KDOS has no systemd, so `kdos-settingsd` serves `org.freedesktop.hostname1`,
`org.freedesktop.timedate1` and `org.freedesktop.locale1` on the system bus, and these KDE pages
and programs work through it unchanged:

| Page or program | Uses |
|---|---|
| System Settings → Date & Time | timedate1, and nothing else: the zone, the clock and network time |
| The login screen's KWin, run with `--locale1` | locale1's keyboard layout, followed when it changes |
| plasma-setup, on an OEM first boot | all three |
| System Monitor's system sensors | hostname1 |

**Where each setting is written.** Each setting goes to the file the rest of the machine already
reads, so a value set on a page, in the installer or with an editor is the same value everywhere:

| Setting | File |
|---|---|
| Hostname | `/etc/hostname` and `/etc/hosts` |
| Time zone | `/etc/localtime` and `/etc/profile.d/20-timezone.sh`, with the zone's Wi-Fi country in `/etc/modprobe.d/kdos-regdom.conf` |
| Network time | the `/etc/service.disabled/chrony` marker |
| Locale | `/etc/locale.conf` |
| Console keymap | `/etc/keymap` |
| Graphical keyboard layout | `/etc/kdos/xkb.conf` and `/etc/xdg/kxkbrc`, never anything under `/etc/X11` |

**How the keyboard layout reaches a session.** The layout flows from locale1 to each account:

- `startplasma` copies locale1's layout into a session whose account's `kxkbrc` names no layout;
  an account that has its own keeps it.
- The system `/etc/xdg/kxkbrc`, which a session and its lock screen read before that copy, is
  written by the installer and rewritten by `kdos-settingsd` on every locale1 layout change, so
  plasma-setup's choice on an OEM first boot replaces the installer's.
- System Settings → Keyboard reads the same `kxkbrc` cascade. It shows an empty layout list only
  when neither `~/.config/kxkbrc` nor `/etc/xdg/kxkbrc` names a layout. Turning that list on starts
  it from the layouts the session runs, so a layout added there joins the session's rather than
  replacing them.
- A new account's first session also writes the layout of `/etc/kdos/xkb.conf` into the
  `~/.config/fcitx5/profile` it creates. fcitx5 writes that profile's layout into `kxkbrc` when
  *Allow Overriding System XKB Settings* is on; `/etc/xdg/fcitx5/conf/wayland.conf` turns it off,
  and the Input Method page can turn it back on. See
  [Input methods](../03-architecture/session.md#input-methods).

**Who may change what.** polkit decides, under systemd's own action ids:

- the active session may set the time zone and switch network time without a password;
- setting the clock, the hostname, the locale or the keyboard asks for an administrator's password.

The Date & Time page is KDE's, and it authorises setting the clock before it saves anything. So
every Apply there asks for an administrator's password, even a zone-only change, and that one prompt
covers its three calls. `kdos timezone` changes the zone with no password.

A value is checked before polkit is asked (a zone against the zone tree, a keymap against kbd's, a
layout against xkeyboard-config's), so a bad value is refused without a prompt.

Every file, every polkit action, the hardware-clock rule, how the daemon is started and how it is
tested are in [The daemons](daemons.md#kdos-settingsd).

## Help

Each KDOS page's Help button opens that page's section of this chapter: in the Help Center when it
is installed, and otherwise in your web browser.

How it finds the section:

1. Each page's metadata names its section in `X-DocPath`, as
   `kdos/04-programs/kdos-settings.html#<section>`. The Help button opens `help:/` followed by that
   text.
2. **With the Help Center installed**, the desktop hands the address to it. KIO's `help:` worker
   looks the path up among KDE's handbooks under `/usr/share/doc/HTML/en`, where `kdos-doc`
   installs `kdos` as a link to the book in `/usr/share/doc/kdos`. The worker serves the chapter's
   own page, and the Help Center scrolls to the section.
3. **Without it**, which is the case on the installation medium and on a default install, the
   `kguiaddons` port's `help-local-page.patch` finds the page as HTML under
   `doc/HTML/<language>/` in the XDG data directories. It tries each interface language (`de_DE`),
   its bare language (`de`) and then `en`, and opens the page in the default browser as
   `file:///usr/share/doc/HTML/en/kdos/04-programs/kdos-settings.html#<section>`, scrolled to the
   section.

Three more details:

- Qt hands that `file:` URL to `xdg-open` (`kde-open` in Plasma), never to the desktop portal's
  `OpenURI`, which refuses `file:` URIs and would drop the section. The `qt6-qtbase` port's
  `openurl-local-file.patch` makes it do so.
- A path holding `..` is never opened that way, and KDE's own handbooks, which have no HTML file,
  still go to docs.kde.org.
- Every page of the book carries its stylesheet inside it, because the Help Center hands each part
  of a `help:` page over as HTML and would refuse a linked stylesheet.

You can open the same help from a terminal. `khelpcenter help:/kdos/04-programs/kdos-settings.html`
opens the same address, and `kdos-doc 04-programs/kdos-settings` opens the page by its file.

The Help Center is not on the installation medium, because it pulls in Qt WebEngine;
`sudo kdos update install khelpcenter` adds it. `testing/anchorcheck.py` fails when an
`X-DocPath` names a section this chapter does not have.

## See also

- [Administration](../02-user-guide/administration.md): users, networks, the firewall, updates and
  backups from the user's side
- [kdos-appbox](kdos-appbox.md): box profiles, and every key the Boxes page edits
- [KWin](kwin.md): the grants, the box colour and Phosphor mode the pages switch
- [The Plasma shell](plasma-shell.md): kded-kdos and the notices that open these pages
- [Discover](discover.md): system updates, and the slot state System Versions shows
- [The daemons](daemons.md): `kdos-powerd` and the other root daemons
- [The security model](../03-architecture/security-model.md): polkit, the firewall and boxes
- [The kdos command](kdos-command.md): `kdos theme`, `kdos phosphor`, `kdos doctor` and
  `kdos backup`

<!-- book-nav -->
---

*Part IV — Programs, chapter 23.* Previous: [22. The Plasma shell](plasma-shell.md) · [Contents](../README.md) · Next: [24. Discover](discover.md)

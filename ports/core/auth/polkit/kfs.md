## About

polkit answers one question for the rest of the system: may this user perform this privileged
action? A daemon (a program that runs in the background) that is about to do something for a user
which needs administrator rights asks polkit first. polkit is itself a system service, `polkitd`.

On KDOS these programs ask it: elogind, NetworkManager, ModemManager, `udisksd`,
`accounts-daemon`, `libvirtd`, `bolt`, `fwupd`, `upower`, `fprintd`, `pcscd`, brltty's braille
server and the KAuth helpers of Plasma and KDE applications. `pkexec`, the polkit command that
runs a program as root, starts GParted and other programs through polkit.
[networkmanager](#port-networkmanager) and the other ports that ask polkit depend on this one.

The answer depends on the caller's login session. `polkitd` learns from [elogind](#port-elogind),
the service that keeps track of logins, which session a caller belongs to. Each action carries
three answers, and the kind of session picks the one that applies:

- `allow_active` is for a caller in the active local session, the person at the machine.
- `allow_inactive` is for a local session that has been switched away from.
- `allow_any` is for anything else, such as an SSH login or a daemon.

Where the answer is a password, polkit-kde-agent-1 asks for it in a Plasma session.

Each action ships with default answers. What KDOS decides differently from those defaults is in
`/etc/polkit-1/rules.d/50-kdos.rules`. That file comes from the tree's `fs/` overlay rather than
from this port; see
[Security model](../../../../docs/kdos/03-architecture/security-model.md).

`polkitd` is started at boot by `/etc/init.d/41_polkitd.sh`, after D-Bus (the message bus that
programs use to call each other) and before ModemManager and NetworkManager. It is never started
by D-Bus activation, which is the bus starting a service itself the first time something calls
it; see
[How polkit and ModemManager are started](../../../../docs/kdos/03-architecture/security-model.md#how-polkit-and-modemmanager-are-started).

## Flags

- `--libexecdir=/usr/lib` — Names the directory for helper programs that other programs run and
  users do not. It changes nothing in polkit 128, whose build reads no `libexecdir`: it installs
  `polkitd` and `polkit-agent-helper-1` in `lib/polkit-1/` under the prefix whatever the option
  says. The daemon is therefore `/usr/lib/polkit-1/polkitd`, the path the boot script starts.
- `-Dauthfw=pam` — Authenticates through PAM, the system library that programs call to
  authenticate a user, from the [pam](#port-pam) port, rather than by reading the shadow file
  (the file of password hashes) itself. It is upstream's default.
- `-Dpam_prefix=/etc/pam.d` — Installs polkit's PAM service file, `polkit-1`, in `/etc/pam.d`
  instead of upstream's default `/usr/lib/pam.d`. A PAM service file lists the checks PAM runs
  for one program, and such a list is called a stack. In `/etc/pam.d` the file sits beside the
  `system-*` stacks the pam port writes. Linux-PAM looks a service up in `/etc/pam.d` first, then
  in `/usr/lib/pam.d` and `/usr/share/pam/pam.d`, so a file in `/etc/pam.d` is the one that is
  read even if another copy exists in either of the others.
- `-Dos_type=lfs` — Names the distribution family. The family picks the PAM stacks that the
  `polkit-1` file includes: `system-auth`, `system-account`, `system-password` and
  `system-session`, the four files the pam port writes. Left empty, polkit's configure guesses
  from marker files in the build root such as `/etc/lfs-release`, finds none, and falls back to
  including `system-auth` for all four.
- `-Dsession_tracking=elogind` — Builds the session monitor that asks logind, linked against
  `libelogind` from [elogind](#port-elogind), which is in `depends`. The session monitor is the
  part of polkit that finds out which login session a caller is in. Without one that finds
  sessions, polkit never sees an active session, and every check falls to an action's `allow_any`
  answer. For most actions that is a refusal or a request for the administrator's password, so
  nothing the person at the machine does is granted by the `allow_active` defaults, and
  `50-kdos.rules` would have to grant each action by name. The other two values do not fit:
  `logind` would link libsystemd, which is not a port, and `ConsoleKit` asks a daemon that is not
  installed.
- `-Dintrospection=false` — Generates no GObject introspection data for the polkit libraries, so
  the build does not need [gobject-introspection](#port-gobject-introspection).
- `-Dman=true` — Builds the manual pages (`polkit(8)`, `polkitd(8)`, `pkexec(1)` and the rest)
  from DocBook, an XML format for documentation, with `xsltproc`. [libxslt](#port-libxslt),
  [docbook-xsl](#port-docbook-xsl) and [docbook-xml](#port-docbook-xml) are in `depends` for
  this.
- `-Dgettext=false` — `polkitd` then translates an action's message only from the translations
  written into its `.policy` file, and never looks it up through `dgettext` in a message
  catalogue (a file of translated strings). It is upstream's default.
- `-Dgtk_doc=false`, `-Dexamples=false`, `-Dtests=false` — Build no API reference, no example
  programs and no test suite. All three are upstream's defaults.

## Notes

**A process the session bus started is answered for the desktop session.** The session bus is
the D-Bus instance that belongs to one logged-in user. Programs the bus starts, such as
`plasma-shutdown`, KRunner and `ksystemstats`, do not run in the user's desktop session. They run
in the session [turnstile](#port-turnstile) opens for each user's services, and that session has
no seat, which means it is not tied to a screen and keyboard. polkit would allow those programs
only what any remote session gets, and could not ask for a password. `turnstile-session.patch`,
described in the patch list above, answers them for the user's display session instead.

The recipe deletes `/usr/lib/systemd`, `/usr/lib/sysusers.d` and `/usr/lib/tmpfiles.d` after the
install. With no systemd to find, polkit's build still installs its unit, account and tmpfiles
fragments at fixed default paths, and none of them is read on KDOS. The account they describe is
made by the port's `postinstall.sh` instead, in the root being installed into. `41_polkitd.sh`
skips the daemon when the account is missing: `polkitd` drops to that account after starting, and
would exit at once without it.

The recipe also deletes `/usr/share/dbus-1/system-services/org.freedesktop.PolicyKit1.service`.
This is the D-Bus activation file, and the build installs it with no option to leave it out.
`41_polkitd.sh` supervises `polkitd`, which means it watches the daemon and starts it again if it
exits. With the activation file present, the following could happen:

- A caller asks for `org.freedesktop.PolicyKit1` before the supervised daemon holds that name.
  ModemManager does this as it starts.
- The bus then starts a second, unsupervised `polkitd`.
- Whichever of the two lost the name would exit, and a supervised one that lost would be
  restarted every five seconds without ever getting it.

Without the file the early call is refused, and `41_polkitd.sh` waits until `polkitd` holds the
name before the scripts after it run.

The rules files are JavaScript, which `polkitd` runs with [duktape](#port-duktape), the one
JavaScript engine polkit's build accepts.

polkit can depend on elogind without the two ports needing each other in a circle. elogind is
built before polkit and needs none of polkit's libraries to build: its `-Dpolkit=enabled` only
installs its policy and makes it ask `polkitd` over D-Bus at run time. At boot, `40_elogind.sh`
runs before `41_polkitd.sh`, so the first checks already find the sessions elogind records.

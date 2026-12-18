## About

`kdos-notice` tells the person at a Plasma session what the system knows and they do not. It shows
each piece of news as a desktop notification: an update that needs a restart, a known
vulnerability, a boot that is on trial, and the others in the table below.

It is KDOS's own program, written in C. It is a client of `org.freedesktop.Notifications`, the
D-Bus service a desktop offers for showing notifications. (D-Bus is the message bus that desktop
programs use to call each other.) It is linked to basu, the D-Bus library, and to nothing from Qt.
The session's autostart starts it at login (`/usr/share/kdos/xdg/autostart/kdos-notice.desktop`,
`OnlyShowIn=KDE`). Plasma draws each notice, keeps its history and honours Do Not Disturb.

| Notice | From | Stays until dismissed |
|---|---|---|
| "Firefox ESR and Konsole were updated", or "The desktop was updated" with Log Out | `kdos restarts --json` | yes |
| "3 known vulnerabilities in installed packages", on an installed system only | `kdos cve --json` | yes |
| "Running KDOS 0.3 on trial" | `kdos-bootctl status --json` | no |
| "Your last update didn't start" | `kdos-bootctl status --json` | no |
| "firefox-esr in the box www was closed to free memory" | `status` on `/run/kdos-oomd.sock` | no |
| "This computer's hardware needs firmware-nvidia", with Install | `kdos firmware sync --dry-run --json` | yes |
| "Software chosen during install is not installed yet", with Open Discover when a boxed selection waits | `/var/lib/kdos/apps-pending` and `/var/lib/kdos/groups-pending`, with `/ports/groups` for the groups' titles and to tell a group from a port | yes |
| "Put the holiday look away?", with Put Away (`kdos season off`), once a year from 7 January to the end of November while the look is on; a click on its text runs nothing | `kdos season status --json`, and the local date | yes |

The same binary has a second job. Run as `kdos-notice --bless`, from
`/etc/xdg/autostart/kdos-session-good.desktop`, it is the second mark of a confirmed boot. After
an update the new system is on trial until it is confirmed, and a working desktop is part of that
proof. Once `org.kde.plasmashell` has answered on the session bus for a minute without a gap or a
restart, `kdos-notice --bless` calls `io.kdos.Slots1.Bless()` on
[kdos-sysupdated](#port-kdos-sysupdated) once and exits.

## Notes

**A notice is posted once per change of what it is about.** Each kind of notice reduces its facts
to a key: the set of processes running replaced code, the set of findings (each port, its version
and its whole CVE list), the boot and its slot, or the failed slot. It posts only when the key differs from the one it last posted. The file
`$XDG_STATE_HOME/kdos/notice` keeps the last keys across logins. The results:

- The same CVE list is not announced at every login.
- A changed list replaces the old notification instead of stacking beside it.
- A notice whose state ends is withdrawn.
- A command that did not answer changes nothing, so a missing secdb never withdraws a CVE notice.
- The state file is read when kdos-notice starts, so deleting it announces everything once more at
  the next login.

**The live medium gets no vulnerability notice.** Its findings are the image's, an update installed
there lasts until the restart, and every live boot would open on the same notice. When `/` is an
overlay in `/proc/mounts`, the test `kdos-bootctl` and Discover make, kdos-notice does not run
`kdos cve` and treats the answer as no findings, which withdraws a notice still up. A mount table
it cannot read is an installed system's. `KDOS_MOUNTS` names another table for the tests, which
set an installed system's by default, because a container's own root is an overlay too.

**Nothing polls a command.** kdos-notice watches files with inotify, the kernel's way of telling a
program that a file or directory changed, and asks a command when a watch reports a change.

- One watch is on `/var/lib/kpkg/db` and on `/var/lib/kdos/update.json`. Ten seconds after the
  last change it asks `kdos restarts` and `kdos cve`, so an update of hundreds of packages is one
  look. It asks `kdos firmware sync --dry-run` then too, which withdraws the firmware notice once
  the ports it named are installed.
- One watch is on `/run/kdos/bootstate.json`, the copy of the boot state `kdos-bootctl` publishes
  for users. A change there asks `kdos-bootctl`.
- One watch is on `/var/lib/kdos/apps-pending` and `/var/lib/kdos/groups-pending`, the
  installer's records of software still to install. A second after either changes, is emptied or
  is removed, both are read again. `kdos app install --pending` empties `apps-pending` and touches
  neither the package database nor `update.json`, so without this watch the notice would stay up
  until the six-hour look.
- The one thing read on a timer is kdos-oomd's kill count, a single line over its socket every ten
  seconds. The count when the session first asks is the baseline, so a kill before the login is
  not this session's news.

Everything is looked at twenty seconds after login, every six hours, and two seconds after a new
owner takes `org.freedesktop.Notifications`.

**A notification's id is good only while the server that issued it runs.** The server gives each
notification a number. A client passes that number back to replace the notification, as
`replaces_id`, or to close it. Plasma takes a `replaces_id` it never issued as the new
notification's own number. Replacing or closing an id from an earlier login, or from a plasmashell
that has since restarted, would therefore replace or close another program's notification. To
avoid that, kdos-notice forgets every id when it starts and when the server changes owner. A
notice that was waiting for a person (restarts, CVEs, firmware, the software still to install, the
holiday look) is then posted again to the new server, since a restarted plasmashell lost it.

**The software notice covers both of the installer's records.**

- `apps-pending`'s boxed selections are counted and sent to Discover.
- `groups-pending`'s native groups are named by the titles their `group <id> <title>` lines give
  them in `/ports/groups` (the names the installer offered them by), or by id when the tree has no
  title for one. A name with no `group` line there is a port an answer file named alone, which
  `kdos update install --pending` installs as one: it is called a program, never a group, and
  named by its id. With no `/ports/groups` at all every name is read as a group. Each name goes on
  a line of its own, since a title may hold a comma or an "and" that a separator inside a line
  would read as another group. A list too long for its buffer falls back to the count alone.

`groups-pending` is read the way `kdos update install --pending` reads it: each line is cut at its
first space, tab or `#`. The notice therefore names exactly what that command would install.

**What the notice says.** Several groups take a one-line header: "3 KDOS application groups:"
beside boxed selections, and "3 KDOS application groups wait." alone, since the summary already
says the software was chosen during the install and is not installed yet. Programs alone are
counted as programs ("2 programs wait."), and groups and programs together as "3 application
groups and programs". One group's sentence
and the count alone say the groups chosen during the install "are not installed yet". That wording
is true in both cases: when a medium with no binary host only recorded them, and when the binary
host did not answer. (A binary host is a directory of prebuilt packages that a machine installs
from.) The way to install them follows, "once a binary host answers":

- `sudo kdos update install --pending` for an account in `wheel`, the group of accounts that may
  use sudo;
- `su -c 'kdos update install --pending'` for an account outside `wheel`, which sudo refuses.
  The installer leaves the account out of `wheel` when Administrator is unticked.

Membership is read from the group database with `getgrouplist` at every decision, as sudo reads
it. `KDOS_NOTICE_ADMIN_GROUP` names another group in place of `wheel` for the tests. With no
boxed selection waiting there is no Open Discover button, since Discover does not list a group,
and the icon is `system-software-install` rather than Discover's.

**How the body is laid out.** The body is plain text. Plasma's notification body is a small
subset of HTML, so Markdown backticks would be drawn as backticks, and a title's `&`, `<` and `>`
go as entities.

- Qt wraps a line after a hyphen, so the command stands on a line of its own, plain ASCII, after a
  newline that Plasma's notification server turns into a line break. The line before it, "Once a
  binary host answers, run:", is short enough not to wrap.
- With boxed selections waiting too, the groups' text and the command come first and "1 boxed app
  also waits in Discover." follows as the last line.
- Plasma's popup shows eight lines before it scrolls, each 38 to 41 characters wide at 1920x1080
  as its proportional font's glyphs fall. `KN_POPUP_LINES` and `KN_POPUP_COLS` take 8 and the
  narrow end, 38. The body is laid out to them, each line counted by its wrapped height. When
  the titles would pass the eighth line, as many as fit are listed and then "and N more", or the
  count alone when not even one fits, so the command and the boxed-app line stay above the scroll.
- Several groups alone go as a one-line count, "7 KDOS application groups wait.", then the
  command, then "They are:" and every title with no line budget. The popup shows the top of a body
  and scrolls the rest, so the command stands on the popup's third line and a scroll hides only
  titles. Discover does not list a group and that notice has no Details action, so it is the one
  place on the desktop that names them.
- An id named for want of a title goes in typographic quotes with each hyphen a non-breaking one
  (U+2011), which is display text and not the command.

**When it changes.** The notice is keyed on both files' ids, not on the titles, so a tree whose
title changed posts nothing new. It is withdrawn when neither file names anything. Both files are
read again a second after either changes, and once the package database has been quiet for ten
seconds, so the notice changes or goes within seconds of a `kdos app install --pending` or
`kdos update install --pending` run. `KDOS_APPS_PENDING`, `KDOS_GROUPS_PENDING` and
`KDOS_NOTICE_GROUPS` move the three files for the tests.

**The actions are fixed argument vectors.** An argument vector is a program's name and its
arguments as a list, run with no shell in between. Nothing a notification sends becomes an
argument:

| Action | Runs |
|---|---|
| Details | Konsole on `kdos cve`, or System Settings at System Versions for the trial and rollback notices |
| Show Programs | Konsole on `kdos restarts` |
| Install | Konsole on `sudo kdos firmware sync`, or on `su -c 'kdos firmware sync'`, which asks for root's password there, for an account outside `wheel`; the firmware notice's body names the same command |
| Open Discover | Discover at "Selected during install" |
| Log Out | Plasma's logout prompt, over D-Bus |

A signal that claims to be the notification server's is acted on only when its sender owns
`org.freedesktop.Notifications` at that moment. The activation token the server sends before
an action goes to the program it starts, so its window takes focus.

**Confirming the boot.** `--bless` follows the owner of `org.kde.plasmashell`, not only its
answers. A shell that crashed and was restarted between two looks is a new owner, and its minute
starts again. polkit, the service that decides whether a program may do a privileged thing, grants
`io.kdos.slots.bless` to the active local session alone and never with a prompt, so the call
carries no interactive flag. A shell that does not manage a minute within fifteen minutes is given
up on, and the slot's attempt counter then rolls a trial back. A machine without kdos-sysupdated is
not an error.

The firewall's "Allow on this network?" prompt is not this program's. It belongs to `kdos-fwask`,
beside the Firewall settings page in [kcm-kdos-firewall](#port-kcm-kdos-firewall).

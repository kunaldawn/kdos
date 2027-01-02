## About

`kdos-notice` shows what the system knows and you do not: an update that needs a restart, a
vulnerability, a boot on trial, missing firmware, software still to install. See
[kdos-notice](../../../docs/kdos/04-programs/plasma-shell.md#kdos-notice). Run as `kdos-notice --bless`, it
confirms a trial boot once the desktop has stayed up for a minute.

## Notes

- **Posting.** Each notice has a key made from its facts, and is posted only when the key changes. The
  last keys are in `$XDG_STATE_HOME/kdos/notice`; delete the file to see every notice again at the next
  login. A command that did not answer changes nothing.
- **Watching.** Files are watched with inotify, and a command runs only after one changed. Watch
  `/var/lib/kdos/apps-pending` and `groups-pending` too: `kdos app install --pending` touches nothing
  else, and the notice would stay for six hours.
- **Ids.** A notification's id is good only for the server that gave it. Plasma takes an unknown id as
  the new notification's own, so an old one would replace another program's. All ids are dropped when
  the server changes, and the notices still waiting are posted again.
- **Live medium.** When `/` is an overlay, `kdos cve` is not run, or every live boot would open on the
  same list.
- **Pending groups.** `groups-pending` is read as `kdos update install --pending` reads it: each line is
  cut at the first space, tab or `#`. A name that `/ports/groups` does not list is a program, not a
  group.
- **Accounts outside `wheel`** cannot use sudo, so their notices name `su -c`. Membership is read each
  time, with `getgrouplist`.
- **Text.** Plasma shows eight lines of about 38 characters before it scrolls (`KN_POPUP_LINES`,
  `KN_POPUP_COLS`). The command must stay above that, on a line of its own: Qt breaks a line after a
  hyphen. The body is a subset of HTML, so escape `&`, `<` and `>` in a title.
- **Actions** are fixed lists of arguments. Nothing that a notification sends becomes an argument, and a
  signal counts only if its sender owns `org.freedesktop.Notifications`.
- **Confirming.** `--bless` follows the owner of `org.kde.plasmashell`, because a shell that crashed and
  came back between two looks would seem never to have stopped. After fifteen minutes without a steady
  one it gives up, and the slot's counter rolls the trial back.
- **Tests** set `KDOS_MOUNTS`, `KDOS_APPS_PENDING`, `KDOS_GROUPS_PENDING`, `KDOS_NOTICE_GROUPS` and
  `KDOS_NOTICE_ADMIN_GROUP`. A container's own root is an overlay, so without the first one every test
  looks like a live medium.

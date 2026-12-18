## About

signon-ui is the window [signond](#port-signond) opens when a sign-in needs a person. It shows an
online-account provider's own login page in a Qt WebEngine view and lets the person sign in
there. When the sign-in reaches the page signond's OAuth 2 plugin is waiting for, signon-ui hands
that page back to it.

Adding a Google or Nextcloud account in System Settings → Online Accounts, from
[kaccounts-providers](#port-kaccounts-providers), goes through it. Without it the provider's page
never opens and the account cannot be added.

signon-ui is started on the session bus by D-Bus activation, which means the bus launches the
program when another program calls its name. That name is `com.nokia.singlesignonui`, the one
signond calls. signon-ui exits when idle.

## Flags

- `-after "SUBDIRS -= tests"` — An assignment that qmake, Qt's build generator, applies after
  reading each project file. It drops the unit tests, which nothing in the build runs.

## Notes

The source is a commit snapshot of upstream's `master`, not a release. Upstream's newest tags are
Ubuntu packaging snapshots of 0.17 from 2015. They predate the Qt 6 and Qt WebEngine port, which
`master` has and builds with no patch. The version is 0.17 and the commit's date.

The program links [libnotify](#port-libnotify) for the notification it raises when an account's
sign-in fails. It links [libproxy](#port-libproxy) so that the login page follows the desktop's
proxy settings.

Both D-Bus service files run `/bin/sh -c` with a fallback to Ubuntu's `online-accounts-service`,
taken when the program is not executable or the session is a Mir session. On KDOS the program is
always there, so the fallback never runs. The `.desktop` file it installs is `NoDisplay` and only
names the window.

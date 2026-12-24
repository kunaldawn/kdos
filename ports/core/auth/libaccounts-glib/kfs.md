## About

libaccounts-glib is the accounts database of the accounts-sso framework. It keeps a list of your
online accounts so that applications can share them. It has two parts: a per-user SQLite store of
the accounts, and the XML files under `/usr/share/accounts` that describe each provider, service,
service type and application.

The port also ships the `ag-tool` and `ag-backup` commands, the GObject introspection data and
the Vala bindings. [libaccounts-qt](#port-libaccounts-qt) wraps the library for Qt, and KDE's
kaccounts stack is built on both.

## Flags

- `-Dtests=false` — Builds no test suite. The suite requires the `check` unit-test library, which
  is not a port.
- `-Ddocs=false` — Builds no gtk-doc API reference.
- `-Dintrospection=true` — Builds the files that let other programming languages call the
  library. The `Accounts-1.0` GIR and typelib are made through
  [gobject-introspection](#port-gobject-introspection) and the GLib GIRs of
  [glib-introspection](#port-glib-introspection). The `libaccounts-glib` Vala API is made through
  `vapigen` from [vala](#port-vala). `true` is upstream's default, and the recipe names it.

## Notes

**The source is not a release.** It is a commit snapshot of upstream's `master`: the commit that
added the `introspection`, `docs` and `tests` options. No release carries them. 1.27 builds its
test suite unconditionally, so its configure step requires the `check` library. The version is
1.27 and the commit's date.

**What is installed, and what is not.** The database lives in
`$XDG_CONFIG_HOME/libaccounts-glib/accounts.db`, and nothing is installed for it. The
`com.google.code.AccountsSSO.Accounts.Manager` D-Bus interface file goes to
`/usr/share/dbus-1/interfaces`, for consumers that generate code from it. D-Bus is the message
bus programs on one machine use to call each other, and the library does not own a name on it.

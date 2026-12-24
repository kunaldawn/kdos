## About

KNewStuff lets a KDE application download and install add-on content, such as themes, templates,
wallpapers or scripts. The content comes from the providers listed at `autoconfig.kde.org`; the
KDE Store is one of them. The library talks to a provider over the Open Collaboration Services
API, a web protocol that [attica](#port-attica) implements.

It has a Qt Widgets dialog and a Qt Quick one built on [kirigami](#port-kirigami). The
`knewstuff-dialog6` command opens the dialog for a given `.knsrc` file.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Syndication=ON` — Make KSyndication a requirement, so that
  the configure step stops with an error when it is missing. KSyndication is the RSS and Atom feed
  parser of [syndication](#port-syndication). Upstream looks for it as optional and, when it finds
  it, builds the OPDS provider. Through that provider a program offers the books of an OPDS e-book
  catalogue in the same way as it offers store content. Without KSyndication the provider is left
  out, and the only sign is a line in the configure summary.
- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no plugin for Qt Designer, Qt's graphical editor for
  laying out windows. Upstream builds the plugin by default.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages in one other language, and `ki18n_install()` would compile each
  into a `.mo` file. The strings in the source are English, and the package-wide English-only
  rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The Qt Quick dialog imports `org.kde.kirigami` when it runs, and upstream's configure step reports
it as a run-time package. [kirigami](#port-kirigami) is in `depends` for that reason.

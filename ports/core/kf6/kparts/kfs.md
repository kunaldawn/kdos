## About

KParts is KDE's component framework. It lets one application show another's viewer or editor
inside its own window. The embedded piece is called a part: a plugin that views or edits one kind
of document, and whose own actions are merged into the host application's menus through
[kxmlgui](#port-kxmlgui). Okular's viewer inside other programs and Konsole's terminal inside
Dolphin and Kate are parts.

An application finds a part among the plugins in the `kf6/parts` namespace. It chooses by the
MIME types, the standard labels for file formats, that each plugin's metadata declares;
[kcoreaddons](#port-kcoreaddons) reads that metadata. A read-only part opens a remote URL by
copying it to a local file through [kio](#port-kio).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages in one other language, and `ki18n_install()` would compile each
  into a `.mo` file. The strings in the source are English, and the package-wide English-only
  rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

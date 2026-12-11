## About

KNotifyConfig is the settings widget for a program's notifications. It lists each event in the
program's `.notifyrc` file and lets you choose what the event does: show a popup, play a sound,
mark the taskbar entry, log to a file or run a command. A button previews the sound.

The notification pages of System Settings are built on it. So are the "Configure Notifications"
dialogs of [konsole](#port-konsole), [konversation](#port-konversation),
[kdevelop](#port-kdevelop) and the PIM applications.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Canberra=ON` — Tell the configure step not to look for
  libcanberra, so that sounds are previewed through Qt Multimedia, from
  [qt6-qtmultimedia](#port-qt6-qtmultimedia). Upstream uses libcanberra whenever it finds it. It
  always would here, because [knotifications](#port-knotifications) depends on
  [libcanberra](#port-libcanberra). With libcanberra refused, the configure step requires
  Qt6Multimedia instead. The switch fixes the preview backend in the recipe, so it does not follow
  whichever of the two libraries the build root holds. Only the preview button is affected: the
  notification itself is played by knotifications.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`. A catalogue
  holds the program's messages in one other language, and `ki18n_install()` would compile each
  into a `.mo` file. The strings in the source are English, and the package-wide English-only
  rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

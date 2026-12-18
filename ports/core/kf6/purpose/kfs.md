## About

Purpose is KDE's share framework. It provides the Share menu of [dolphin](#port-dolphin),
[gwenview](#port-gwenview), [okular](#port-okular) and other KDE applications, and the share
dialog that Qt Quick applications open. The port also installs the Share entry of Dolphin's
context menu.

Sharing works in three steps:

1. A program asks for the targets that take a given MIME type, the label that says what kind of
   data a file holds.
2. Purpose lists every share plugin whose metadata accepts that type.
3. Purpose shows the configuration page of the plugin the user picked (a device, a recipient, a
   file name) and then runs that plugin.

The targets this port ships act on this machine or on a device the user owns: save as, copy to
the clipboard, a mail draft in the default mail program, a Telegram chat, a QR code, a phone or
SMS through [kdeconnect](#port-kdeconnect), and Bluetooth.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_KAccounts6=ON` — Tell CMake not to look for KAccounts, so the
  build has no online-accounts integration. With KAccounts found, the YouTube and Nextcloud
  targets take their account from it, and the `org.kde.purpose.accountshelper` QML module lists
  the accounts KAccounts holds whenever no KOnlineAccounts service is on the session bus (the
  D-Bus message bus of the user's login). Without KAccounts, the module lists accounts only from
  that service. [kaccounts-integration](#port-kaccounts-integration) is not in this port's
  `depends`, so the switch keeps the result from depending on what the build root, the tree the
  port is built in, holds. Both targets are removed from this package in any case.
- `-D KF_SKIP_PO_PROCESSING=ON` — Make `ki18n_install(po)` return at once, so none of the message
  catalogues in `po/` (the translations of the program's text) is compiled or installed. kpkg
  removes every non-English catalogue from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so the switch only saves build time.

## Notes

Upstream builds every target it has and offers no switch for any one of them. The five that
upload the file to an online service (imgur, YouTube, Nextcloud, Review Board and Phabricator) are
therefore deleted after the install. For each target, the recipe deletes its plugin, its
configuration page, its icon and its QML directory.

A target whose plugin is not found stops the build. If upstream renamed a plugin, the delete
would otherwise miss it, and the target would stay in the menu without anyone noticing. The
loop's list is the one place to change when a target is added or dropped.

The Bluetooth target stays. Its device list imports `org.kde.bluezqt` from
[bluez-qt](#port-bluez-qt), which is in `depends`, and sending runs `bluedevil-sendfile` from
[bluedevil](#port-bluedevil). bluedevil is part of the Plasma session, which a 43_toolkits port
cannot name in `depends`: the session is built in a later phase, 50_desktop, and the phase check
refuses a phase that installs a port only a later phase's list names. The image installs bluedevil
with the rest of the session. Where it is missing, the target is listed and the send fails.

The two KDE Connect targets reach [kdeconnect](#port-kdeconnect) at run time in the same way:

- The device target lists devices from the KDE Connect daemon, `org.kde.kdeconnect` on the
  session bus, and sends through it.
- The SMS target starts `kdeconnect-sms`.

The Telegram target starts Telegram Desktop through its desktop entry. Where none is installed,
it fails with "Could not find telegram".

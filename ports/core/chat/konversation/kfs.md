## About
Konversation is KDE's IRC client, with tabs, TLS, SASL, file transfers and encrypted channels.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qca-qt6=ON` — Stop when [qca](#port-qca) is missing. Without it the
  channel encryption is left out.

## Notes
`build.sh` writes the desktop entry. `StartupWMClass` must stay `org.kde.konversation`, the window's
app_id, or the task manager does not match the window to its launcher.

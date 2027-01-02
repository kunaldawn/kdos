## About

KDE CLI Tools are small programs the desktop and its scripts call by name: `kde-open`, `kioclient`,
`kstart`, `kdesu`, `plasma-open-settings` and others.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Su=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6WidgetsAddons=ON` —
  stop when either is missing; upstream then leaves out `kdesu` and says nothing.

## Notes

`kdesu` asks for the caller's own password, because the [kdesu](#port-kdesu) port uses
[sudo](#port-sudo).

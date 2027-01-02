## About

FrameworkIntegration holds `KStyle`, the base of KDE widget styles such as [breeze](#port-breeze)'s,
and the plugin through which KDE libraries read desktop-wide settings.

## Flags

- `-D BUILD_KPACKAGE_INSTALL_HANDLERS=OFF` — One handler installs KDE Store items from `kns://`
  links and ignores `ghns=false`, which turns the store off in KDOS. The other needs PackageKit.

## About

Discover is Plasma's software centre. This port builds it with three of upstream's backends: system
updates, firmware through [fwupd](#port-fwupd), and [Flatpak](#port-flatpak).
[kdos-discover](#port-kdos-discover) adds KDOS's own, for ports, packs and boxes. What the window shows is
in [Discover](../../../../docs/kdos/04-programs/discover.md).

## Flags

- `-D BUILD_SystemdSysupdateBackend=ON` — Off upstream. It reads `org.freedesktop.sysupdate1`, which
  [kdos-sysupdated](#port-kdos-sysupdated) serves. Without it Discover offers no system update.
- `-D BUILD_FwupdBackend=ON`, `-D BUILD_FlatpakBackend=ON` — Upstream's defaults, but each is left out
  without an error when its library is not found. The last line of `build.sh` checks.
- `-D BUILD_SnapBackend=OFF`, `-D BUILD_PackageKitBackend=OFF`, `-D BUILD_RpmOstreeBackend=OFF`,
  `-D BUILD_HoloBackend=OFF`, `-D BUILD_AlpineApkBackend=OFF` — KDOS has none of these systems.
- `-D BUILD_DummyBackend=OFF`, `-D BUILD_AppStreamPreviewBackend=OFF` — One shows invented applications.
  The other offers any loose AppStream file as if it could be installed.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6NewStuff=ON` — The only switch for the backend that downloads
  add-ons from store.kde.org.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — No telemetry, even if the library turns up in the
  build.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Qt6WebView=ON` — It would link Qt WebEngine, for the web sign-in some
  Flatpak remotes ask for. Flathub asks for none.
- `-D WITH_KCM=ON`, `-D WITH_NOTIFIER=ON` — Upstream's defaults, named so that the Software Update page and
  the tray notifier cannot go missing unseen.

## Notes

- **The patches apply in the order of `build.sh`.** Several change the same lines.
- **Two settings of `/usr/share/kdos/xdg/discoverrc` exist only through patches.** `FetchOdrsRatings`
  comes from `odrs-offline.patch` and `flatpak-reviews-offline.patch`, and `PreferUserInstallation` from
  `flatpak-user-installation.patch`. A bump that drops one makes the setting do nothing: Discover then asks
  odrs.gnome.org, or adds remotes where only root can write.
- **Three of Discover's paths reach the network with no remote added.** Look at each after a bump:
  - ratings, which the patches turn off;
  - the featured list, whose address is in `/usr/share/discover/featuredurlrc`. kdos-discover points it
    at a local file;
  - firmware. Each start refreshes every enabled remote that is not local, so
    [fwupd](#port-fwupd) installs its LVFS remote switched off.
- **Every bump, a point release too, rebuilds [kdos-discover](#port-kdos-discover)** and changes its
  `KDOS_DISCOVER_VERSION`. The plugin interfaces carry Discover's full version, and a plugin of another
  one is skipped without an error.
- **`build.sh` installs libdiscover's headers** in `/usr/include/discover`, with three the build
  generates, because kdos-discover is built against them. Upstream keeps them private on purpose.
- **Two desktop entries are deleted**, for `snap:` links and for loose AppStream files. With no backend
  behind them, each opens an empty window.
- **kdos-sysupdated writes the update's AppStream file at each check**, so the backend must read it after
  `CheckNew`. `sysupdate-appstream-after-check.patch` and `sysupdate-size.patch` go together: without the
  first, the size is "Unknown" until a refresh.
- **[kirigami](#port-kirigami), [kirigami-addons](#port-kirigami-addons),
  [kitemmodels](#port-kitemmodels) and [purpose](#port-purpose) are loaded at run time.** The configure
  looks for kitemmodels alone.

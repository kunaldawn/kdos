## About

plasma-nm is Plasma's network applet, connection editor and settings pages, over
[NetworkManager](#port-networkmanager).

## Flags

- `-D BUILD_OPENCONNECT=ON` — stop when [openconnect](#port-openconnect) is missing; upstream builds
  that VPN editor only when it finds the library.

## Notes

Without [mobile-broadband-provider-info](#port-mobile-broadband-provider-info) the configure goes on
and the mobile broadband wizard lists no provider. The `grep` after the configure stops the build.

The configure does not check for [kirigami](#port-kirigami), [kquickcharts](#port-kquickcharts) or
[kdeclarative](#port-kdeclarative), which the applet and the pages load at run time. Keep them in
`depends`.

Only the OpenVPN, OpenConnect and vpnc editors have their NetworkManager plugin in the tree.
WireGuard needs none.

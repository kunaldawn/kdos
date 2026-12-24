## About

plasma-nm is the part of Plasma you use to get online. It is the front end to
[NetworkManager](#port-networkmanager), the system service that sets up and keeps track of network
connections. plasma-nm provides:

- the network applet in the panel;
- the connection editor;
- the Wi-Fi, Ethernet, mobile broadband and VPN pages of System Settings;
- the [kded](../../../../docs/kdos/06-reference/glossary.md#kded) module that asks for secrets and
  reports connection changes.

It talks to NetworkManager through [networkmanager-qt](#port-networkmanager-qt), and to
ModemManager, the service that controls mobile broadband modems, through
[modemmanager-qt](#port-modemmanager-qt). The passwords you ask it to remember are kept in the
Secret Service, the desktop's shared password store, which it reaches through
[qtkeychain](#port-qtkeychain).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_OPENCONNECT=ON` — Builds the OpenConnect VPN editor and its login window, for
  AnyConnect, GlobalProtect, Fortinet, Pulse, F5 and Array. The plugin links
  [openconnect](#port-openconnect) to read the gateway's login form. It also links
  [qt6-qtwebengine](#port-qt6-qtwebengine), which the configure then requires, to show a single
  sign-on page. The connection it saves is run by
  [networkmanager-openconnect](#port-networkmanager-openconnect). Upstream turns the editor on
  whenever `openconnect` is found, so the recipe names the switch.

## Notes

The mobile broadband wizard reads the provider database of
[mobile-broadband-provider-info](#port-mobile-broadband-provider-info). The configure takes the
database's path from that package's pkg-config file, a small file that tells a build where a
package is installed. Upstream treats the lookup as optional and gives it no switch. When the file
is missing, the path is compiled in empty and the wizard lists no providers. To catch that, the
`grep` after the configure stops the build unless CMake's cache, the file that holds the configure's
results, records the module as found.

The other VPN editors (OpenVPN, L2TP, PPTP, SSTP, strongSwan, Libreswan, vpnc, Fortinet SSL,
iodine, SSH) are always built. Each editor only writes a connection for its NetworkManager plugin.
Of those plugins, [networkmanager-openvpn](#port-networkmanager-openvpn),
[networkmanager-openconnect](#port-networkmanager-openconnect) and
[networkmanager-vpnc](#port-networkmanager-vpnc) are ports, and all three are on the base image
beside this one. WireGuard is part of NetworkManager itself, and its editor is part of the
connection editor rather than a plugin.

[kirigami](#port-kirigami), [kirigami-addons](#port-kirigami-addons),
[kquickcharts](#port-kquickcharts), [kdeclarative](#port-kdeclarative) and
[prison](#port-prison) are QML modules, interface components written in Qt's QML language. The
applet and the settings pages load them at run time, and the configure checks only for
`org.kde.prison` and `org.kde.kirigamiaddons.formcard`.

Changing a system-wide connection is authorised by polkit, the service that decides whether a
program may take an administrator's action (see
[Why `settings.modify.system` is granted](../../../../docs/kdos/03-architecture/security-model.md#why-settingsmodifysystem-is-granted)).

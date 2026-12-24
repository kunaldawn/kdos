## About

Plasma 5 Support keeps the data engines and services of Plasma 5's libplasma available in
Plasma 6, for the widgets that still read them. A data engine is a plugin that hands a widget one
kind of live information. The engines here cover:

- time and time zones;
- battery and power management;
- devices and hotplug;
- places;
- the keyboard's lock keys and the mouse position;
- running applications, activities and executables;
- geolocation;
- favicons;
- the weather providers.

A widget reads an engine through the `org.kde.plasma.plasma5support` QML module.

In KDOS, [plasma-workspace](#port-plasma-workspace), [plasma-desktop](#port-plasma-desktop) and
[kdeplasma-addons](#port-kdeplasma-addons) use it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations of the engines' messages. The
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_QCH=OFF` — Builds no API documentation in Qt Help format (QCH). No port builds QCH.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KSysGuard=ON` — Makes the configure step stop if
  [libksysguard](#port-libksysguard) is not found. The device-notifications engine names the
  programs that keep a device busy when it cannot be unmounted, and it takes their names from that
  library. Upstream builds the engine only when the library is found, so KDOS requires it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6NetworkManagerQt=ON` — Makes the configure step stop if
  [networkmanager-qt](#port-networkmanager-qt) is not found. The geolocation engine and its
  network-address provider use that library. Upstream builds them only when it is found, so KDOS
  requires it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON` — Makes the configure step stop if
  [plasma-activities](#port-plasma-activities) is not found. The activities engine uses that
  library. Upstream builds the engine only when it is found, so KDOS requires it.

## Notes

The device-notifications engine finds the processes that hold a device by running `lsof -t` on
it. That is why [lsof](#port-lsof) is in `depends`: the engine needs it at run time. Without it
the notification names no program.

The geolocation engine also builds a GPS provider whenever `pkg-config` finds `libgps`. No build
option controls that check. [gpsd](#port-gpsd) is therefore in `depends`, so the provider is
always built. It reads positions from a running `gpsd`.

Two engines reach the network, and only when a widget asks them to:

- The geolocation provider that locates the machine from the networks it can see asks a web
  service.
- The weather engine fetches forecasts from the providers it ships: the BBC, Environment Canada,
  NOAA, DWD and wetter.com.

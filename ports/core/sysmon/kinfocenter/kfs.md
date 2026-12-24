## About

Info Center shows information about the machine and changes nothing: it is the read-only half of
System Settings. It has About this System, and pages for the CPU, memory, block devices, PCI and
USB devices, graphics (OpenGL ES through EGL, Vulkan, VA-API, OpenCL, Wayland, EDID), audio,
network interfaces, firmware security, energy, sensors, interrupts and Samba shares.

`kinfocenter` is a link to [systemsettings](#port-systemsettings), which opens with only these
pages. The pages themselves are QML KCMs in `/usr/lib/qt6/plugins/plasma/kcms/kinfocenter`. A KCM
is a KDE settings page built as a plugin, and QML is Qt's language for describing a user
interface.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D BUILD_DOC=ON` — Build the handbook, which requires [kdoctools](#port-kdoctools). This is
  upstream's default. The recipe names it so that the handbook cannot be dropped unnoticed.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_USB1=ON` — Make libusb a requirement, so that the configure step
  stops without it. Upstream builds the USB devices page only when [libusb](#port-libusb) is
  found. Otherwise it drops the page, and the only sign is a line in the feature summary.

## Notes

Most pages show the output of a command-line tool. Each page's metadata names its tool in
`TryExec`, but System Settings does not read that key in a KCM's metadata. A page whose tool is
missing is therefore still listed, and opens on an error. For that reason every tool a shipped
page runs is a run-time dependency in `depends`:

- `aha` from [aha](#port-aha), which turns `fwupdmgr` and `ip` output into HTML
- `clinfo` from [clinfo](#port-clinfo)
- `dmidecode` from [dmidecode](#port-dmidecode), which only the KAuth helper runs
- `lspci` from [pciutils](#port-pciutils)
- `sensors` from [lm-sensors](#port-lm-sensors)
- `lscpu` and `lsblk` from [util-linux](#port-util-linux)
- `ip` from [iproute2](#port-iproute2)
- `vulkaninfo` from [vulkan-tools](#port-vulkan-tools)
- `wayland-info` from [wayland-utils](#port-wayland-utils)
- `eglinfo` from [mesa-demos](#port-mesa-demos)
- `vainfo` from [libva-utils](#port-libva-utils)
- `di-edid-decode` from [libdisplay-info](#port-libdisplay-info)
- `fwupdmgr` from [fwupd](#port-fwupd)
- `pactl` from [libpulse](#port-libpulse)
- `qdbus` from [qt6-qttools](#port-qt6-qttools). The KWin support information page runs it from
  Qt's own binary directory, `/usr/lib/qt6/bin`, to ask KWin for its report.

The X Server and GLX pages need `xdpyinfo` and `glxinfo`. The image ships neither:
[mesa-demos](#port-mesa-demos) is built without X11, and there is no X server outside Xwayland.
Upstream builds both pages and has no option to leave them out, so `build.sh` deletes
`kcm_xserver.so` and `kcm_glx.so` after the install. If they were kept, they would be listed
under Graphics and each would open on a message asking for the missing program.

The memory page and About this System read the firmware tables through a KAuth helper,
`kinfocenter-dmidecode-helper`. A KAuth helper is a small program that does one privileged job
for a desktop application; this one runs `dmidecode` as root. It finds `dmidecode` in
`/usr/sbin`, on the path D-Bus activation gives it. Its two actions are granted by upstream's own
policy through [polkit](#port-polkit), the service that decides who may do a privileged action:
`org.kde.kinfocenter.dmidecode.memoryinformation` to the active local session and
`org.kde.kinfocenter.dmidecode.systeminformation` to active and inactive ones. Neither therefore
asks for a password in a session elogind tracks (see
[The security model](../../../../docs/kdos/03-architecture/security-model.md)).

Chimera's `fix-output.patch` is not carried. It works around a `wcout` locale fault in libc++,
and this tree builds C++ with GCC and libstdc++, a different C++ standard library.

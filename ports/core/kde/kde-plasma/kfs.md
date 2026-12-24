## About

`kde-plasma` is the one name that stands for the whole Plasma session, the desktop you log in
to. It is a meta port, a port that exists only for its list of dependencies. It has no source, a
`build.sh` that installs nothing, and a `depends` line that is the Plasma session. On the build
tree every port it names is already built by its phase.

The installation medium carries the session without this meta. `ports/base` names its list port
by port, and leaves out `plasma-workspace-wallpapers`, `oxygen`, the Chinese, Japanese and Korean
input engines and `fcitx5-gtk`. `ports/groups` offers those as the `kde-artwork`, `lang-zh`,
`lang-ja` and `lang-ko` groups (see
[The base image](../../../../docs/kdos/03-architecture/packaging.md#the-base-image)).

On an installed machine, `kdos update install kde-plasma` adds those from the release's binhost,
its store of prebuilt packages (see
[Installing more software](../../../../docs/kdos/03-architecture/packaging.md#installing-more-software)).

## Notes

The `depends` line names three kinds of port:

- Every Plasma module that is not a library.
- Every port `50_desktop` builds that is not a meta or an input-method engine's library.
- The session's data and runtime pieces that live in earlier phases because their closure puts
  them there: `breeze-gtk`, `breeze-icons`, `ocean-sound-theme`, `oxygen-sounds`,
  `plasma-workspace-wallpapers`, `kdos-icons`, `kdos-wallpapers`, `kdos-sounds`,
  `iio-sensor-proxy` and `fwupd-snapshot`. A port's closure is everything it depends on,
  directly or through other ports.

A library is not named. It arrives through the closure of what links it.

Two Plasma ports built in `43_toolkits` are named although that phase is the libraries':

- `oxygen`, the opt-in widget style and decoration. Nothing links it, and System Settings can
  offer it only when it is installed.
- `krdp`, whose `krdpserver` and Remote Desktop page nothing else pulls in.

`spectacle` and `plasma-sdk` are Plasma modules but are named by
[kde-gear-core](#port-kde-gear-core) and [kde-gear-devtools](#port-kde-gear-devtools) instead. A
machine with the session and no applications therefore has no screenshot tool and no Plasma
SDK.

The ports named here are in `50_desktop` or earlier, and no `41`-`44` port names a session port.
A library such as [plasma-activities](#port-plasma-activities) that needs a session daemon at
run time leaves it to this meta.

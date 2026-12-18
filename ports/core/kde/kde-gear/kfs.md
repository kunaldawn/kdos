## About

`kde-gear` is the one name to install when you want every KDE Gear application. Gear is KDE's
collection of applications, released together.

It is a meta port, a port that exists only for its list of dependencies. It has no source, a
`build.sh` that installs nothing, and a `depends` line naming the eight Gear metas:

- [kde-gear-core](#port-kde-gear-core)
- [kde-gear-games](#port-kde-gear-games)
- [kde-gear-education](#port-kde-gear-education)
- [kde-gear-pim](#port-kde-gear-pim)
- [kde-gear-multimedia](#port-kde-gear-multimedia)
- [kde-gear-graphics](#port-kde-gear-graphics)
- [kde-gear-utilities](#port-kde-gear-utilities)
- [kde-gear-devtools](#port-kde-gear-devtools)

On an installed machine, `kdos update install kde-gear` brings in every Gear application from the
release's binhost, its store of prebuilt packages (see
[Installing more software](../../../../docs/kdos/03-architecture/packaging.md#installing-more-software)).
[kde-all](#port-kde-all) is this and [kde-plasma](#port-kde-plasma) together.

## Notes

One meta cannot name all of Gear. Gear is about 250 ports, and kpkg refuses a recipe whose
`depends` names more than 128. The applications are therefore split by kind into the eight metas
this one names.

The rules for which meta names what are:

- Each Gear port that no other port depends on is named by exactly one of the metas.
- A Gear library is named by none. It arrives through the applications that link it.
- A Gear application another port depends on, such as `dolphin`, `konsole` or `kaddressbook`,
  may still be named, and is, where it belongs to the set a person would expect.

Preflight, the check of the tree's wiring, has a Gear-meta check for this. It fails on a Gear
application that none names, which installing `kde-gear` would leave out, and on one that two
name.

Every meta is in `50_desktop`, which is built after every phase the phase table checks. Naming a
`44_apps` application here therefore leaves it a leaf of `44_apps`: a port that no port of
`44_apps` or an earlier phase depends on.

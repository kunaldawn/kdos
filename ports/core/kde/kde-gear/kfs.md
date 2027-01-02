## About

`kde-gear` installs every KDE Gear application. It has no source, only a `depends` line naming eight
metas by kind: kpkg refuses a recipe with more than 128 dependencies, and Gear has about 250 ports.

## Notes

Name each Gear application that no other port depends on in exactly one of the eight; preflight fails
on one that none names or two name. Do not name a library: it arrives with the applications that link
it.

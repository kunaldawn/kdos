## About

Info Center shows facts about the machine. Its command is a link to
[systemsettings](#port-systemsettings), which opens only these pages.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_USB1=ON` — Without libusb the USB page would be dropped with only a
  line in the summary.

## Notes

- **Most pages show the output of a program,** and one whose program is missing opens on an error.
  Each of those programs is in `depends`; check the list when upstream adds a page.
- **The X Server and GLX pages** are deleted, because their programs are not on the image.

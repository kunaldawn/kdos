## About

KDNSSD is the KDE Frameworks library for finding services on the local network. It uses DNS-SD
service discovery over multicast DNS (Zeroconf), a way for machines on one network to announce
and find services with no central server. The library browses for services such as printers, file
shares and game servers, and publishes a program's own.

It speaks to `avahi-daemon` over the system bus, the D-Bus message bus of the whole machine. The
network games built on [libkdegames](#port-libkdegames) find their opponents through it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Avahi=ON` — Make Avahi a requirement, so the configure stops when
  it is missing. Upstream looks for it as optional and falls back to a plain `dns_sd.h`
  implementation when it is missing. With neither, it builds a library whose every lookup finds
  nothing, and says so only in a line of the configure summary. The configure reads only a header
  of [avahi](#port-avahi), `avahi-common/defs.h`; the library talks to the daemon over D-Bus and
  links no Avahi library.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the program's messages in one other language, and
  `ecm_install_po_files_as_qm()` would compile each into a `.qm` file, the form Qt loads. The
  strings in the source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

[avahi](#port-avahi) is also a run-time dependency: without `avahi-daemon` running, browsing finds
no service.

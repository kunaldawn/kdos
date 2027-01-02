## About

These programs connect [akonadi](#port-akonadi) to where the data is: IMAP, POP3, local files,
CalDAV, CardDAV, Google and Exchange. Without them KMail, KOrganizer and KAddressBook have no data.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6WebEngineWidgets=ON` — otherwise the Exchange resource is
  dropped silently.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonAkonadi=ON` — stop at configure; upstream links it
  even when missing.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6TextToSpeech=ON`, and the two for activities — optional
  upstream.
- `-D CMAKE_DISABLE_FIND_PACKAGE_Etebase=ON` — libetebase is not a port.

## Notes

[pimcommon](#port-pimcommon) must be built with its activities library, or configure stops.

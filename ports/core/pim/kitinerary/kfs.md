## About

KItinerary reads travel bookings from mails, PDF tickets, Wallet passes and ticket barcodes. KMail
and [itinerary](#port-itinerary) use it.

## Flags

- `-D BUILD_TOOLS=OFF` — no development tools.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_libphonenumber=ON` — otherwise phone numbers silently stay plain
  text.
- `-D CMAKE_DISABLE_FIND_PACKAGE_OsmTools=ON` — it only regenerates data that the tarball has.

## Notes

It uses [poppler](#port-poppler)'s private headers. Configure stops unless poppler is built with
`ENABLE_UNSTABLE_API_ABI_HEADERS`, and every poppler bump must rebuild this port.

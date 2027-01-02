## About
Google's library for phone numbers. [kitinerary](#port-kitinerary) reads them in booking mails with it.

## Flags
- `-D BUILD_GEOCODER=OFF` — nothing here uses the place names.
- `-D REGENERATE_METADATA=OFF` — the default runs a Java tool.
- `-D USE_BOOST=OFF` — with `-D USE_STDMUTEX=ON`, uses C++'s own locks.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_absl=ON` — without [abseil-cpp](#port-abseil-cpp) it would download one.

## Notes
The installed headers include protobuf's and Abseil's, so a port that uses the library needs both.

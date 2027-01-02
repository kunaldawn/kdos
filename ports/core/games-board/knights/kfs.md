## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6TextToSpeech=ON` — without it, spoken moves drop out with no error.

## Notes
Knights has no engine of its own. Keep [stockfish](#port-stockfish) in `depends`, and keep
`/usr/share/kdos/xdg/knightsrc`, which names it: upstream's default is GNU Chess, which is not a port.

configure needs [libplasma](#port-libplasma), whose theme draws the clocks.

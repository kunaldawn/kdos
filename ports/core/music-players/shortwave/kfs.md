## About
[Shortwave]{.idx} plays internet radio. It searches the radio-browser.info directory, keeps the
stations you like, saves the songs it hears, and can play to a Chromecast.

## Notes
- **`openssl` and `openssl-sys` are newer than upstream's**, whose versions refuse OpenSSL 4. When
  Shortwave locks `openssl-sys` 0.9.117 or later, drop the two sources, the loop in `build.sh` and the
  patch.
- **`build.sh` stops unless the program loads the system's SQLite, glycin and OpenSSL.** A crate that
  falls back to its own copy would ship it unseen.
- **`runtime` names what no link shows**: the GStreamer plugins that fetch and decode a stream, and
  [glycin](#port-glycin)'s loaders for the station pictures.

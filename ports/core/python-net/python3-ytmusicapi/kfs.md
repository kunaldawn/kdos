## About

ytmusicapi is an unofficial Python client for YouTube Music's web API, the interface a
program uses to talk to the service over the web. It covers search, artist, album and playlist
pages, the user's library and uploads.

In KDOS, [audiotube](#port-audiotube) embeds a Python interpreter and calls ytmusicapi for
everything it shows. ytmusicapi sends its requests through
[python3-requests](#port-python3-requests), which is in `depends`, the recipe's list of ports
that must be installed before this one builds.

## Notes

ytmusicapi takes its version through [python3-setuptools-scm](#port-python3-setuptools-scm),
which reads the `PKG-INFO` in the release archive. The package installs the `ytmusicapi`
command. That command writes the browser or OAuth credentials file a script then hands to the
library.

YouTube Music changes its web API without notice, and ytmusicapi follows with frequent releases.
A version a few months old may fail on pages audiotube opens.

audiotube names one ytmusicapi version as tested, `TESTED_YTMUSICAPI_VERSION` in its
`src/ytmusic.h`. At every start, audiotube loads ytmusicapi and compares the installed version
with that string, in two places. For any other version, newer ones included, each place reports
it:

- `src/ytmusic.cpp` writes two lines to standard error: `Running with untested version of
  ytmusicapi` with the installed version, and the version it supports.
- `src/asyncytmusic.cpp` raises audiotube's error signal with the same message and a request to
  report errors to the distribution. The text goes to standard error, and the main window shows
  it as a passive notification, the short message at the bottom of a Kirigami window.

audiotube then carries on with the installed version. audiotube 26.08.3 names 1.12.2, and this
port is held at that version so that neither report appears. A bump of this port alone brings
them back, so its version moves with the one audiotube names.

The package carries the translated result-parsing tables under `ytmusicapi/locales/` as `.mo`
files, the compiled form of a translation catalogue, inside its Python package. They are data
the parser matches YouTube Music's localised responses against, not interface translations, and
they are not under `/usr/share/locale`.

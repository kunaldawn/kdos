## About

ytmusicapi is an unofficial Python client for YouTube Music. [audiotube](#port-audiotube) calls it
for everything it shows.

## Notes

- **Bump it only with audiotube.** audiotube names one tested version, `TESTED_YTMUSICAPI_VERSION`
  in its `src/ytmusic.h`. With any other it shows a warning at every start.
- YouTube Music changes its API without notice, so an old release may fail on some pages.
- Keep the `.mo` files under `ytmusicapi/locales/`. They are data for the parser, not translations.

## About

PlasmaTube watches YouTube through an Invidious or Piped server, and PeerTube directly. It plays
through [mpvqt](#port-mpvqt).

## Notes

- **Run-time needs** that configure does not check: [yt-dlp](#port-yt-dlp), without which nothing
  plays, and the QML modules of [kdeclarative](#port-kdeclarative), [kitemmodels](#port-kitemmodels)
  and [knotifications](#port-knotifications).
- **Empty pages** usually mean that the chosen public server has stopped. Pick another in the
  settings.

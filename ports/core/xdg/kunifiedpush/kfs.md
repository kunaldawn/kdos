## About
Push notifications without Google's servers: the library [Tokodon](#port-tokodon) and
[Itinerary](#port-itinerary) use, the service that keeps the connection, and its page in System Settings.

## Flags
- `-D KUNIFIEDPUSH_CLIENT_ONLY=OFF` — Build the service and the settings page too, not only the library.

## Notes
- `build.sh` removes the systemd unit, which the package lint refuses. The entry in `/etc/xdg/autostart` starts the
  service, so keep it.
- The build does not check for [kirigami](#port-kirigami), which the settings page loads at run time.

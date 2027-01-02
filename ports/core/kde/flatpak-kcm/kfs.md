## About

The Application Permissions page of System Settings. It changes what a [Flatpak](#port-flatpak)'s
sandbox may reach, and shows the answers the portals stored for each application.

## Notes

Overrides go to `~/.local/share/flatpak/overrides/<id>` and take effect at the application's next
start.

An answer stored under the empty application id belongs to no row, so the page cannot show it (see
[Host applications and boxes reach the portals unidentified](../../../../docs/kdos/06-reference/known-gaps.md#host-applications-and-boxes-reach-the-portals-unidentified)).

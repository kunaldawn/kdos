## About

`kde-plasma` names the whole Plasma session and installs nothing itself. The installation medium names
its ports one by one in `ports/base`, without this meta.

## Notes

- **Name every session port that nothing else pulls in.** `oxygen` and `krdp` are built in
  `43_toolkits` and linked by nothing, so they are missing unless named here.
- **Do not name a library.** It comes with what links it. One that needs a session daemon, as
  [plasma-activities](#port-plasma-activities) does, leaves the daemon to this list.
- **`spectacle` and `plasma-sdk` belong to [kde-gear-core](#port-kde-gear-core) and
  [kde-gear-devtools](#port-kde-gear-devtools).**

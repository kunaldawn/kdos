## About
JS8Call sends typed messages over short-wave radio when signals are weak. Stations relay and store
messages for each other. It controls the radio through [hamlib](#port-hamlib).

## Flags
- `-DGIT_EXECUTABLE=GIT_EXECUTABLE-NOTFOUND` — Meant to hide git. CMake searches again for such a value, so the
  program's revision is `nogit` or empty.

## Patches
- `no-update-check.patch` — Turns off the question to GitHub at each start. The settings page can turn it on.

## Notes
Upstream's CMake installs nothing. `build.sh` installs the program, as lower-case `js8call`, and its icons
and entry. A bump that adds a file needs a line there.

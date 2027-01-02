## About
execline is skarnet's scripting language: each program does one job, then runs the rest of the line.
[s6](#port-s6) links its library, and the `06_utmps` boot script uses its `cd`.

## Notes
Keep the link `execline-cd`. The package now calls that program `cd`, but `06_utmps` of KDOS 0.2
runs the old name, and a one-slot machine keeps its old scripts after an update. Without the link it
records no logins; [updatecompat.sh](../../../../docs/kdos/05-developer/testing.md#updatecompatsh)
fails the release.

## About
`rpmatch()`, which reads the answer to a yes/no question. glibc has it and musl does not. Only
[elfutils](#port-elfutils) names this port.

## Notes
The source is a tag archive with no `configure`, so `build.sh` runs `autoreconf` first.

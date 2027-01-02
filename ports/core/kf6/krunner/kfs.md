## About

KRunner is the library behind Plasma's search: it hands what you type to small plugins, the runners,
and ranks their answers. It ships no runner itself. Most come from
[plasma-workspace](#port-plasma-workspace), and KDOS's own from [kdos-runner](#port-kdos-runner),
over D-Bus.

## Notes

[kitemmodels](#port-kitemmodels) is required, although the configure does not say so: without it
CMake stops on a target that does not exist.

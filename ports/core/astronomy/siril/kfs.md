## About

Siril processes pictures of the night sky. It calibrates raw frames, aligns and stacks them, then
corrects colour and contrast. [kstars](#port-kstars) captures the frames. `siril-cli` does the same
from a script.

## Notes

The source has its own `build` directory, hence `_build`.

Python scripts run in a virtual environment made at the first start with the wheel of
[python3-pip](#port-python3-pip).

The libraries under `subprojects/` that are not ports are linked into the program. An archive made
from the git tag has some of them empty, so `source` names the release tarball.

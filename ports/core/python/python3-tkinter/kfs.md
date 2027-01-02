## About

Python's Tk module, with `turtle` and the editor IDLE. [python3](#port-python3) is built before
[tk](#port-tk), so this port configures the same source again. Its windows open under Xwayland.

## Notes

- Move it with python3, which deletes these files from its own package. Both have `group = python3`.
- `build.sh` copies the modules by name. Compare the list with the `rm` lines of python3 when a new
  version adds a Tk part.

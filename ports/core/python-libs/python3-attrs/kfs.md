## About
[attrs]{.idx} writes the repetitive parts of a Python class: you declare the attributes, and it
generates the constructor, comparison and hashing. [python3-jsonschema](#port-python3-jsonschema),
[deluge](#port-deluge) and [spyder](#port-spyder) are among the ports that import it.

## Notes
Its build needs a hatchling plugin that is not a port. `build.sh` installs the plugin from the vendor
bundle into a directory of its own on `PYTHONPATH`, so that it does not land in the package.

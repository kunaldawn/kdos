## About
JSON-GLib reads and writes JSON for GLib programs. [gimp](#port-gimp), [darktable](#port-darktable),
[geoclue](#port-geoclue) and [libblockdev](#port-libblockdev) link it.

## Notes
Keep [glib-introspection](#port-glib-introspection) in `depends`: the library's introspection data
includes GLib's. The manual pages need `rst2man`, from [python3-docutils](#port-python3-docutils).

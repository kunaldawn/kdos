## Notes

`--default-library=shared` stays: pipewire's bluez5 plugin links liblc3 through pkg-config, and a
static-only build satisfies the probe with a plugin that cannot link.

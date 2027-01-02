## Notes

`-Wno-error` goes in `CMAKE_C_FLAGS_RELEASE`, because upstream appends `-Werror` to `CMAKE_C_FLAGS`
after the environment's flags. Upstream's udev rules (`MODE:="0666"`) are deleted;
`fs/etc/udev/rules.d/70-kdos-debug.rules` grants vendor 0483 to `dialout`.

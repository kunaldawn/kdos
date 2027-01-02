## Notes

Every windowing library (libwayland-*, libxkbcommon, libdecor, the X11 libraries, EGL, GL and
Vulkan) is dlopened by soname, so each is in `depends` although no link line names it.

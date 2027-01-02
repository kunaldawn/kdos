## About
kamera gives KDE programs the pictures on a digital camera, as `camera:/`, through gPhoto2. It adds
a System Settings page and an action when a camera is plugged in.

## Notes
The action runs `kioclient5`, a link that [kde-cli-tools](#port-kde-cli-tools) installs. Without it
the action does nothing.

`FindGphoto2.cmake` uses the deprecated `exec_program()`, so CMake prints a warning.

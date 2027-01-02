## About

Candle2 sends G-code to a CNC machine or laser with GRBL firmware, and shows the toolpath in 3D.

## Notes

The desktop entry sets `QT_QPA_PLATFORM=xcb`, so that the program runs under Xwayland. On Wayland
its 3D view, a `QGLWidget`, is transparent and shows what is behind the window. Started from a
prompt without the variable, it still has the empty view. See
[Xwayland and X11 applications](../../../../docs/kfs/16-wiki/xwayland-and-x11-apps.md).

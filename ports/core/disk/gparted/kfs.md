## Notes

`gpartedbin` runs as root through pkexec, which drops `WAYLAND_DISPLAY`, so the window is on X11
under Xwayland and the entry's `StartupWMClass` is `Gpartedbin`. Xwayland admits no other account,
so the launcher (`--enable-xhost-root`) runs [xhost](#port-xhost) to admit root before pkexec and
withdraws the grant when GParted exits; without `xhost` root cannot open the display and no window
appears.

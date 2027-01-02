## Notes

`setup.py` lists its data files before its build step renders `xdg/hicolor`. So `build.sh` copies
the icons after the install; without that, the menu entry has no picture.

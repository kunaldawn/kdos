## Notes
`--with-inotify` is never passed, in either spelling. configure turns inotify off whenever the
option is given, and inotify is how the library sees usbmuxd's socket appear.

## About
KDE's WebDriver lets a test read and operate a Qt program through its accessibility tree. KDOS's test
rig serves it with `testing/atspi/guest.sh --webdriver`; see
[testing](../../../../docs/kdos/05-developer/testing.md).

## Notes
- **The source is a commit**, because upstream tags no release.
- **Configure does not check for numpy or GTK 3's introspection data.** Without them the service fails
  when it starts.
- **A click does not toggle a Qt Quick check box**: the box answers `Press` and stays. Use `Toggle`, as
  `testing/atspi/atspi.py` does.

## About
The Python plugin of [kdevelop](#port-kdevelop): highlighting, completion, navigation and a debugger.

## Notes
- It requires the KDevPlatform of its own major and minor version. Bump it together with kdevelop,
  which is in `43_toolkits` so that it is built first.
- It accepts [python3](#port-python3) from 3.4.3 up to, but not including, 3.16. A newer one stops
  configure until kdev-python follows.
- Style checking does nothing: it needs `pycodestyle`, which is not a port.

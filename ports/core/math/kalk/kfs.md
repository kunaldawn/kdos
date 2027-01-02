## About
Kalk is KDE's calculator for windows and phones, with a history, a hexadecimal pad and a unit converter. It
works through [libqalculate](#port-libqalculate). The desktop opens [kcalc](#port-kcalc) by default.

## Notes
- **`desktop-name.patch` renames the entry** from `Calculator` to `Kalk`. `testing/preflight.sh` refuses two
  entries with one name.
- **[kirigami-addons](#port-kirigami-addons) and [qqc2-desktop-style](#port-qqc2-desktop-style)** are needed when it
  runs, and the build does not check for them.

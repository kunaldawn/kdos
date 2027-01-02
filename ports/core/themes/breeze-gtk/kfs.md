## About

Breeze GTK makes GTK applications look like Plasma: the themes `Breeze` and `Breeze-Dark`, for GTK 3 and
GTK 4. [kde-gtk-config](#port-kde-gtk-config) selects one and writes the accent's colours over it, into
the account's GTK configuration.

## Notes

- **Keep the names of the theme's colours**, such as `theme_bg_color_breeze`. kde-gtk-config overrides
  them by name, and a renamed one would not follow the accent.
- **The build needs [breeze](#port-breeze)**, whose colour schemes it reads. That brings in Qt, so this
  port cannot move to a phase before `43_toolkits`.
- **The configure reports a missing GTK 2 engine.** That has no effect: GTK 2 is not a port.

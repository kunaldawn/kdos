## About

KWeather is a weather application. It shows forecasts for a list of places you save: current
conditions, an hourly and a daily forecast, and charts, with animated backgrounds.

It is a Kirigami application, which means its interface is built from KDE's set of QML
components. The forecasts themselves come from [kweathercore](#port-kweathercore), the library
underneath it. That library fetches the forecasts from the Norwegian Meteorological Institute's
api.met.no and looks places up in GeoNames.

The port also installs a Plasma widget and a KRunner plugin that answer the same forecasts.
KRunner is the search box of the Plasma desktop.

## Flags

- `-D BUILD_PLASMOID=ON` — Builds the Plasma widget, `org.kde.plasma.kweather_1x4`. The widget is
  linked against [libplasma](#port-libplasma), which is then a requirement of the build. Upstream
  turns this on by default; the recipe names it so the widget cannot drop out.
- `-D BUILD_KRUNNER=ON` — Builds the KRunner plugin, which answers "weather" queries in the
  launcher search. It is linked against [krunner](#port-krunner). Upstream turns this on by
  default too, and the recipe names it for the same reason.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations. The package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

The widget and the runner are plugins. The Plasma shell loads the first and KRunner loads the
second, and both of those programs come with the session. Neither program is named in `depends`,
because a port built before the session cannot depend on it (see
[Which phase lists a port](../../../../docs/kdos/05-developer/writing-ports.md#which-phase-lists-a-port)).

The holiday markers come from the `org.kde.kholidays` QML module of
[kholidays](#port-kholidays). The configure step only reports whether that module is present.

Every forecast and every place search is a network request.

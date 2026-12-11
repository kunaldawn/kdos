## About

KWeatherCore is a library that fetches the weather for a place, so that an application does not
have to talk to the weather services itself. It uses three sources:

- forecasts from the Norwegian Meteorological Institute's `api.met.no`;
- place search and time zones from `secure.geonames.org`;
- weather alerts from the national CAP feeds. CAP, the Common Alerting Protocol, is a standard
  format for public warnings.

The library caches forecasts and marks each hour as day or night from the sun's position. It
exposes all of it to QML, Qt's language for describing interfaces, as `org.kde.weathercore`.
[kweather](#port-kweather) is built on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. The
  package-wide English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Every forecast and place lookup is a request to a third-party service. Nothing is fetched until
an application asks for a place.

The current position comes through Qt Positioning, from
[qt6-qtpositioning](#port-qt6-qtpositioning). The day and night split uses KHolidays'
`SunEvents` from [kholidays](#port-kholidays).

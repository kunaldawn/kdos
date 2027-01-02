## About

Gramps records family trees: people, families, events, places and sources, with charts and reports.
It is a Python program on GTK 3.

## Notes

Two dependencies are loaded at run time, and the build does not miss them:
- Without [osm-gps-map](#port-osm-gps-map) the map views are off, and a dialog says so at every
  start.
- Without [python3-pyicu](#port-python3-pyicu) names sort in the wrong order.

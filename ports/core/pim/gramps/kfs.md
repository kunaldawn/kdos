## About

Gramps is a genealogy program, for recording and researching a family's history. It keeps people,
families, events, places and sources in a family tree database. It also produces charts and
reports, and imports and exports GEDCOM, a file format for exchanging genealogy data between
programs.

Gramps is written in Python and uses the GTK 3 toolkit through
[python3-gobject](#port-python3-gobject).

## Notes

The Geography views show places, events and people on a map. They load the OsmGpsMap widget from
[osm-gps-map](#port-osm-gps-map) through GObject introspection, which lets a Python program call a
C library by reading a description of it called a typelib. Without that typelib Gramps disables
the views and shows an "OsmGpsMap module not loaded" dialog at every start. The dialog is
addressed to the package names of other distributions. Map tiles are downloaded from OpenStreetMap
when a Geography view is opened.

Gramps sorts, groups and compares names through [python3-pyicu](#port-python3-pyicu), the
Python bindings for ICU, a library for language-aware text handling. With it, names sort in the
order of the locale's own alphabet, and accented letters sort beside their base letters. Without
the `icu` module Gramps falls back to Python's locale collation and prints
"ICU not loaded … Localization will be impaired" at every start.

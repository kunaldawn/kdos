## About
intltool extracts translatable strings from desktop entries and XML, and merges the translations
back. The builds of older GTK programs run it, geany, gnumeric and darktable among them.

## Patches
- `regex-brace.patch` — Escapes literal braces in the regular expressions of `intltool-update.in`,
  for which Perl otherwise prints a warning on every run.

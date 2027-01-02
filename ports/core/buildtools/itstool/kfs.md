## About
itstool extracts the translatable text of XML documents and writes translated copies back. GNOME
builds run it on their help pages and data files. It uses the Python bindings of
[libxml2](#port-libxml2).

## Patches
- `raw-strings.patch` — Makes the regular expressions in `itstool.in` raw strings. Python otherwise
  prints a `SyntaxWarning` for each on every run.

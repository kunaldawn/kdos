## About

itstool helps translate XML documents, such as a program's help pages. It works in two directions:

- it extracts the translatable text of an XML document into a `.po` template, the file format of
  gettext, the usual translation system. W3C ITS rules guide it; they mark which parts of a
  document are to be translated;
- it writes translated copies of the document back from `.po` files.

GNOME projects run it at build time over their help pages and other XML data. So it is a build
dependency of ports such as `appstream`, `zenity`, `orca`, `rhythmbox` and the GNOME games, and of
nothing on the desktop itself.

It is a Python script that uses the libxml2 Python bindings, which the [libxml2](#port-libxml2)
port builds.

## Patches

- `raw-strings.patch` — Turns the regular-expression literals in `itstool.in` (`'\s+'`, the translator-credits pattern and the locale pattern) into raw strings, `r'\s+'`, in which Python leaves a backslash as it is. In an ordinary Python string `\s`, `\<` and `\.` are invalid escapes, and the tree's Python prints a `SyntaxWarning` for each when it compiles the script, which it does on every run. As raw strings they compile to the same patterns with no warning.

## About

intltool helps a program get translated into other languages. It is a set of Perl scripts with two
jobs:

- they extract the translatable strings from desktop entries, XML, Glade files and other non-C
  sources into a `.pot` template, the file gettext (the usual translation system) gives to
  translators;
- they merge the finished translations back into the files a package installs.

The scripts are run at build time by the configure and make rules of the GNOME and GTK programs
whose build uses intltool, such as geany, gnumeric, brasero and darktable, and by data packages
such as `sound-theme-freedesktop`. It is a dependency of those ports and of nothing on the desktop
itself.

It needs Perl's `XML::Parser`, the [perl-xml-parser](#port-perl-xml-parser) port.

## Patches

- `regex-brace.patch` — Escapes the literal `{` and `}` in the regular expressions of `intltool-update.in` that match `${VAR}` and `$VAR` in `configure.ac` (`\${?` becomes `\$\{?`, and `}?` becomes `\}?`). The reason is a warning: `intltool-update` runs under `perl -w`, which turns Perl's warnings on, and the tree's Perl prints "Unescaped left brace in regex is passed through" for each of these patterns every time it runs. Escaped, the patterns match the same text and print nothing.

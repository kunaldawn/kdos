## About
Qt 5 Compat holds the classes Qt 6 dropped, such as `QTextCodec` and `QRegExp`, and Qt 5's graphical
effects for QML. Many KDE programs import the effects.

## Notes
Text conversion goes through [icu](#port-icu), because [qt6-qtbase](#port-qt6-qtbase) is built with it.
The module's own tables for Chinese, Japanese and Korean are left out, whatever
`-DFEATURE_big_codecs` says.

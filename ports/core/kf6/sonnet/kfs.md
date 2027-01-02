## About

Sonnet is KDE's spell checker, over hunspell and aspell. It also detects a text's language.
[ktextwidgets](#port-ktextwidgets), [ktexteditor](#port-ktexteditor),
[qqc2-desktop-style](#port-qqc2-desktop-style) and [kmail](#port-kmail) check spelling through it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_HUNSPELL=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_ASPELL=ON` — Requires
  both engines. Upstream builds the ones it finds and stops only when it finds none.

## Notes

Keep `/usr/share/kdos/xdg/KDE/Sonnet.conf`, which sets `defaultLanguage=en_US`. Sonnet otherwise
takes the language from the locale, and the C locale names no dictionary: every program would use
whichever dictionary sorts first.

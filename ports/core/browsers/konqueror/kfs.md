## About

Konqueror is KDE's original browser and file manager in one program. You can use the same window
to read a web page, look through a folder or open an archive.

- Web pages render in its WebEnginePart. That is a KPart, a KDE component that a program embeds
  in its own window to show a document, built over [qt6-qtwebengine](#port-qt6-qtwebengine).
- Folders, archives and remote locations open through [kio](#port-kio) and any KPart viewer
  installed.
- The window has tabs, split views and a sidebar of bookmarks, history and places.
- Plugins add web archives, user-agent switching, translation and search.

`kfmclient` opens a URL in a running Konqueror. Passwords that pages ask it to keep go to
[kwallet](#port-kwallet).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Makes the build stop unless it finds
  [kdoctools](#port-kdoctools), which builds the handbook. Upstream looks for it as optional.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON` — Makes the build stop unless it finds
  [plasma-activities](#port-plasma-activities). That library gives Konqueror activity awareness:
  windows and tabs are linked to the Plasma activity they were opened in. Upstream looks for the
  library as optional and drops the feature without it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Hunspell=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_WebEngineDictConverter=ON` and `-D USE_SYSTEM_DICTIONARIES=OFF`:
  spell checking in web forms. QtWebEngine reads only its own binary `.bdic` dictionaries. The
  build therefore asks the `hunspell` program from [hunspell](#port-hunspell) which dictionaries
  are installed, converts each with QtWebEngine's `qwebengine_convert_dict`, and installs the
  results under `/usr/share/konqueror/webengine_dictionaries`. Upstream looks for both tools as optional
  and skips the conversion without them, so the recipe requires both. The dictionaries converted
  are [hunspell-en](#port-hunspell-en)'s, which `depends` names so the set is fixed.
- `-D CMAKE_DISABLE_FIND_PACKAGE_QtTextToSpeech=ON` — Tells the build not to look for the
  package, so there is no text-to-speech plugin. Upstream looks for a package named
  `QtTextToSpeech`, which Qt 6 does not install (its module is `Qt6TextToSpeech`), and links a
  target spelled `Qt6::::TextToSpeech`, so the plugin cannot be built either way. With the search
  refused, the result does not depend on a stray package of that name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the interface translations, which the
  package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**Desktop entries.** The window's app_id, the name a Wayland window identifies itself by, is
`konqbrowser`, set by the program, and its menu entry is `konqbrowser.desktop`.
`org.kde.konqueror.desktop` and the four `kfmclient` entries are `NoDisplay=true` handlers: they
can open things but have no menu row. `kfmclient_dir.desktop` claims `inode/directory` and
`kfmclient_html.desktop` the web types, beside Dolphin and Firefox ESR. KDOS's shipped
`kde-mimeapps.list` makes Dolphin open a folder and Firefox ESR a link. `konqy_preload.desktop`
is an autostart entry that preloads a Konqueror at a Plasma login only when its setting is turned
on; the default is off.

**The deleted update script.** `build.sh` deletes `webenginepart.upd`, the one `kconf_update`
script the port installs. The script moves the sites a KDE 4 or 5 Konqueror kept in
`khtml/formcompletions` into `konquerorrc`, a file no KDOS account has. It also declares
`Version=5`, which KDE Frameworks 6's `kconf_update` refuses with an error at every login.

**A probe that fails harmlessly.** The configure step probes for `mallinfo`, which musl, the C
library KDOS uses, does not have. The probe fails, and nothing in the sources reads its result.

**libkonq.** libkonq, the library the plugins link, is installed with a CMake package
(`KF6Konq`). It uses [zlib](#port-zlib)'s `crc32` for the history, which upstream requires.

## About

Enchant is a spell-checking library. An application calls Enchant instead of one particular
spelling checker. Enchant loads a provider module for each spelling engine and picks a dictionary
by language.

The ports that link it include:

- [gspell](#port-gspell), [libspelling](#port-libspelling) and [qtspell](#port-qtspell), the
  spell-checking layers GTK and Qt applications use;
- the WebKitGTK engines;
- fcitx5, AbiWord, gImageReader, WeeChat and Profanity.

This build has two providers, Hunspell and Aspell. The English dictionaries of both are in
`depends`, the recipe's list of the ports this one needs, so a check in English works on a fresh
system.

## Flags

- `--with-aspell` — Build the Aspell provider, which reads [aspell-en](#port-aspell-en)'s
  dictionaries. Upstream's default is to build a provider when configure, the script that inspects
  the system before the build, finds its library. Naming the provider with `--with` makes
  configure fail when the library is missing, instead of building a smaller provider set.
- `--with-hunspell` — Build the Hunspell provider, which reads [hunspell-en](#port-hunspell-en)'s
  dictionaries from `/usr/share/hunspell`. It is named for the same reason.
- `--without-nuspell`, `--without-hspell`, `--without-voikko` — Leave out the Nuspell, Hebrew
  (Hspell) and Finnish (Voikko) engines, whose libraries are not ports. Turning them off by name
  keeps the provider set from following what the build root, the system tree the build runs
  inside, holds.
- `--without-winspell`, `--without-applespell` — Leave out the Windows and macOS system
  spell-checkers. configure tries WinSpell only on a native Windows build and AppleSpell only with
  an Objective-C++ compiler, and each needs that system's headers.
- `--without-zemberek` — Leave out the Turkish Zemberek provider, which upstream marks
  experimental and deprecated and leaves off by default.
- `nodist_doc_DATA=` — Empty the make variable that lists the HTML renderings of the three manual
  pages (`enchant-2.1`, `enchant-lsmod-2.1`, `enchant.5`). Upstream makes them with
  `groff -Thtml` and installs them under `/usr/share/doc`. The variable is set on the command line
  of both make runs, so it reaches every subdirectory's make, and the HTML is neither built nor
  installed. The manual pages themselves install as pages.

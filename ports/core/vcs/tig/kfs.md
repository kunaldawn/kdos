## Notes

- configure builds a reduced tig without PCRE2 or readline and only warns. `build.sh` reads
  `config.h` and stops instead.
- `make install` leaves out the manual pages, which the release archive carries already built.
- Keep `NoDisplay=true` in the desktop entry. Started from the menu, tig opens in the home
  directory, finds no repository and exits.

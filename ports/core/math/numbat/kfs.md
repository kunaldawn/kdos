## About
[numbat]{.idx} is a calculator that knows physical units: it adds metres to feet, and refuses to add volts
to ohms. It runs as a shell, or once with `numbat -e '...'`.

## Notes
- **Do not name the entry Calculator.** It would come before KCalc for anyone who types "calc".
- **Install the `modules` of the same release.** numbat prefers the files in `/usr/share/numbat/modules` to
  the copy inside the program.
- **It downloads exchange rates** from the European Central Bank. `fetching-policy = "never"` under
  `[exchange-rates]` in `~/.config/numbat/config.toml` turns that off.

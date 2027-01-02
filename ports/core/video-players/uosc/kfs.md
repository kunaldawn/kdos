## About

[uosc]{.idx} replaces the on-screen controls of [mpv](#port-mpv) for every user.

## Notes

- **`ziggy` is built here,** from `src/ziggy`; upstream's archive has it prebuilt. It copies through
  `wl-copy`, so [wl-clipboard](#port-wl-clipboard) is in `depends`.
- **The link `bin/ziggy-linux`** in the script directory must stay. `main.lua` looks for the program
  there.
- **The two fonts** are found by name through fontconfig, so they are in `/usr/share/fonts/uosc`.

## About
tealdeer shows the tldr pages, short help made of examples: `tldr tar`. The English pages come with
the package, so it works with no network.

## Notes
tealdeer reads no system-wide configuration. Only `/etc/skel/.config/tealdeer/config.toml`, copied
into each new account, points it at `/usr/share/tldr`; an account without that file is told to run
`tldr --update`.

`warn_cache_age = "never"` stays: the files of a package carry a fixed date, so the warning about old
pages would print every time.

The pages must be under `<cache_dir>/tldr-pages/`. `build.sh` names the directory of the pages
archive, `tldr-<pages version>`, so a new pages release changes `build.sh` as well as the `source`
line.

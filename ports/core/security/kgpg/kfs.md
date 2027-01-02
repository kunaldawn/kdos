## About
A graphical front end to [gnupg](#port-gnupg). [kleopatra](#port-kleopatra) covers the same ground and
S/MIME as well; both are installed.

## Notes
The install puts an entry in `/etc/xdg/autostart`. It may stay: its condition starts KGpg at login only
after the user has asked for that.

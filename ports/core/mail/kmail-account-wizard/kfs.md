## About
The wizard that sets up a mail account for [kmail](#port-kmail). It looks up the provider's settings at
the domain you typed and in Mozilla's database, then creates the account.

## Notes
configure does not check what the wizard needs at run time. Keep these in `depends`:

- [kirigami](#port-kirigami) and [kirigami-addons](#port-kirigami-addons), or the window does not load;
- [qqc2-desktop-style](#port-qqc2-desktop-style), for its look;
- [kdepim-runtime](#port-kdepim-runtime), which has the accounts it creates.

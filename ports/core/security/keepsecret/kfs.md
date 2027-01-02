## About
A window onto the passwords that applications saved in the Secret Service. It has no store of its own: on
KDOS it shows what [kwallet](#port-kwallet)'s `ksecretd` holds.

## Notes
[kwallet](#port-kwallet) and [qqc2-desktop-style](#port-qqc2-desktop-style) are needed only at run time;
only `depends` brings them. Without a provider, the window opens on an empty list.

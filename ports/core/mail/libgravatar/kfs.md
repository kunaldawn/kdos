## About

libgravatar is a library that finds the picture that belongs to a mail address. It hashes the
address, that is, turns it into a fixed-length string of characters that stands in for it. It then
asks `secure.gravatar.com` or `seccdn.libravatar.org` for an avatar and caches what comes back.
It also offers the configuration widget KMail shows for it.

In KDOS, [messagelib](#port-messagelib) requires it, so it is on the path to KMail.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. A
  catalogue is a file that holds the interface text in one language, and the package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Every lookup is a request to a third-party server that names the hashed address. The library
installs two settings, `GravatarSupportEnabled` and `LibravatarSupportEnabled`, and both default
to off. Nothing is sent until the user turns the feature on in KMail.

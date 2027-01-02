## About

signon-ui is the window with a provider's login page. Without it a Google or Nextcloud account
cannot be added in System Settings. [signond](#port-signond) starts it over D-Bus.

## Flags

- `-after "SUBDIRS -= tests"` — Build no unit tests.

## Notes

The source is a commit of upstream's `master`. The newest tags are from 2015 and have no Qt 6 port,
so do not "update" to one.
